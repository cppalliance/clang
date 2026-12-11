//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

// UNSUPPORTED: c++03, c++11, c++14, c++17
// UNSUPPORTED: availability-pmr-missing
// UNSUPPORTED: availability-frame-allocator-missing

// Exercise -O2 optimization so any invalid TLS-address hoisting across co_await
// suspension points or frame-footer miscompilation surfaces immediately.
// ADDITIONAL_COMPILE_FLAGS(gcc-style-warnings): -O2

// <memory_resource>

// End-to-end C++20 coroutine validation of P4506R0:
//  1. Call-time operator new lookup with nullptr fallback to get_default_resource()
//     and trailing memory_resource* frame footer for thread-independent operator delete.
//  2. Scoped parent/child allocator customization with explicit guard.restore() before co_await.
//  3. Coexistence with explicit std::allocator_arg_t operator new overloads (P4506R0 Section 4.1).
//  4. Multi-hop cross-suspension allocator propagation via context awaiter + default-constructed
//     frame_allocator_guard around raw coroutine_handle::resume() (P4506R0 Section 5 Rule 2).
//  5. Cross-thread suspension/resumption under -O2 (no TLS hoisting) and cross-thread destruction.
//  6. Inlinable coroutine eligible for [dcl.fct.def.coroutine] HALO elision.

#include <atomic>
#include <cassert>
#include <coroutine>
#include <cstddef>
#include <cstring>
#include <exception>
#include <memory>
#include <memory_resource>
#include <utility>

#include "test_macros.h"

#ifndef TEST_HAS_NO_THREADS
#  include <thread>
#  include "make_test_thread.h"
#endif

namespace {

constexpr std::size_t kFrameAlign =
    alignof(std::max_align_t) > __STDCPP_DEFAULT_NEW_ALIGNMENT__
        ? alignof(std::max_align_t)
        : __STDCPP_DEFAULT_NEW_ALIGNMENT__;

struct CountingResource final : std::pmr::memory_resource {
  std::atomic<int> allocs{0};
  std::atomic<int> deallocs{0};
  std::atomic<std::size_t> live_bytes{0};

  void* do_allocate(std::size_t bytes, std::size_t align) override {
    allocs.fetch_add(1, std::memory_order_relaxed);
    live_bytes.fetch_add(bytes, std::memory_order_relaxed);
    return std::pmr::new_delete_resource()->allocate(bytes, align);
  }

  void do_deallocate(void* p, std::size_t bytes, std::size_t align) override {
    deallocs.fetch_add(1, std::memory_order_relaxed);
    live_bytes.fetch_sub(bytes, std::memory_order_relaxed);
    std::pmr::new_delete_resource()->deallocate(p, bytes, align);
  }

  bool do_is_equal(const std::pmr::memory_resource& other) const noexcept override { return this == &other; }
};

// Base promise mixin implementing P4506R0 Section 2 footer allocation and hybrid allocator_arg_t
struct FrameAllocPromiseBase {
  static void* allocate_with_footer(std::size_t size, std::pmr::memory_resource* mr) {
    if (!mr)
      mr = std::pmr::get_default_resource();
    std::size_t total = size + sizeof(std::pmr::memory_resource*);
    void* raw         = mr->allocate(total, kFrameAlign);
    std::memcpy(static_cast<char*>(raw) + size, &mr, sizeof(mr));
    return raw;
  }

  static void* operator new(std::size_t size) {
    return allocate_with_footer(size, std::pmr::get_current_frame_allocator());
  }

  template <class... Args>
  static void*
  operator new(std::size_t size, std::allocator_arg_t, std::pmr::polymorphic_allocator<std::byte> alloc, Args&&...) {
    return allocate_with_footer(size, alloc.resource());
  }

  static void operator delete(void* ptr, std::size_t size) noexcept {
    std::pmr::memory_resource* mr = nullptr;
    std::memcpy(&mr, static_cast<char*>(ptr) + size, sizeof(mr));
    mr->deallocate(ptr, size + sizeof(std::pmr::memory_resource*), kFrameAlign);
  }
};

template <class T>
struct Task {
  struct promise_type : FrameAllocPromiseBase {
    T value{};
    std::coroutine_handle<> continuation = std::noop_coroutine();

    Task get_return_object() noexcept { return Task{std::coroutine_handle<promise_type>::from_promise(*this)}; }
    std::suspend_always initial_suspend() noexcept { return {}; }

    struct FinalAwaiter {
      bool await_ready() noexcept { return false; }
      std::coroutine_handle<> await_suspend(std::coroutine_handle<promise_type> ch) noexcept {
        return ch.promise().continuation;
      }
      void await_resume() noexcept {}
    };

    FinalAwaiter final_suspend() noexcept { return {}; }
    void return_value(T v) noexcept { value = std::move(v); }
    void unhandled_exception() { std::terminate(); }
  };

  std::coroutine_handle<promise_type> h;

  explicit Task(std::coroutine_handle<promise_type> handle) noexcept : h(handle) {}
  Task(Task&& other) noexcept : h(std::exchange(other.h, {})) {}
  Task& operator=(Task&&) = delete;
  ~Task() {
    if (h)
      h.destroy();
  }

  bool await_ready() const noexcept { return false; }
  std::coroutine_handle<> await_suspend(std::coroutine_handle<> caller) noexcept {
    h.promise().continuation = caller;
    return h;
  }
  T await_resume() noexcept { return std::move(h.promise().value); }
};

TEST_NOINLINE Task<int> leaf(int x) { co_return x * 2; }

Task<int> inline_elidable_leaf(int x) { co_return x * 3; }

TEST_NOINLINE Task<int> hybrid_leaf(std::allocator_arg_t, std::pmr::polymorphic_allocator<std::byte>, int x) {
  co_return x + 100;
}

TEST_NOINLINE Task<int> parent_with_child_guard(std::pmr::memory_resource* child_mr, int x) {
  std::pmr::frame_allocator_guard guard(child_mr);
  auto child = leaf(x);
  guard.restore();
  co_return co_await child;
}

#ifndef TEST_HAS_NO_THREADS

// Context-propagating task that captures its frame allocator at construction and
// re-establishes it in TLS upon initial entry and after every co_await resumption.
template <class T>
struct ContextTask {
  struct promise_type : FrameAllocPromiseBase {
    T value{};
    std::pmr::memory_resource* env_alloc = std::pmr::get_current_frame_allocator();
    std::coroutine_handle<> continuation = std::noop_coroutine();

    ContextTask get_return_object() noexcept {
      return ContextTask{std::coroutine_handle<promise_type>::from_promise(*this)};
    }

    struct InitialAwaiter {
      std::pmr::memory_resource* alloc;
      bool await_ready() noexcept { return false; }
      void await_suspend(std::coroutine_handle<>) noexcept {}
      void await_resume() noexcept { std::pmr::set_current_frame_allocator(alloc); }
    };

    InitialAwaiter initial_suspend() noexcept { return {env_alloc}; }

    struct FinalAwaiter {
      bool await_ready() noexcept { return false; }
      std::coroutine_handle<> await_suspend(std::coroutine_handle<promise_type> ch) noexcept {
        return ch.promise().continuation;
      }
      void await_resume() noexcept {}
    };

    FinalAwaiter final_suspend() noexcept { return {}; }
    void return_value(T v) noexcept { value = std::move(v); }
    void unhandled_exception() { std::terminate(); }

    template <class Awaitable>
    auto await_transform(Awaitable&& aw) noexcept {
      struct RestoreAllocAwaiter {
        Awaitable aw_;
        std::pmr::memory_resource* alloc_;
        bool await_ready() { return aw_.await_ready(); }
        decltype(auto) await_suspend(std::coroutine_handle<> ch) { return aw_.await_suspend(ch); }
        decltype(auto) await_resume() {
          std::pmr::set_current_frame_allocator(alloc_);
          return aw_.await_resume();
        }
      };
      return RestoreAllocAwaiter{std::forward<Awaitable>(aw), env_alloc};
    }
  };

  std::coroutine_handle<promise_type> h;

  explicit ContextTask(std::coroutine_handle<promise_type> handle) noexcept : h(handle) {}
  ContextTask(ContextTask&& other) noexcept : h(std::exchange(other.h, {})) {}
  ContextTask& operator=(ContextTask&&) = delete;
  ~ContextTask() {
    if (h)
      h.destroy();
  }
};

// Enqueues the suspended handle for out-of-band resumption on a worker thread once
// await_suspend has completely returned on the suspending thread.
struct EnqueueForWorker {
  std::coroutine_handle<>* slot;
  bool await_ready() noexcept { return false; }
  void await_suspend(std::coroutine_handle<> h) noexcept { *slot = h; }
  void await_resume() noexcept {}
};

void resume_on_worker_thread(std::coroutine_handle<> h, std::pmr::memory_resource** worker_slot_after_resume) {
  std::thread worker = support::make_test_thread([h, worker_slot_after_resume] {
    {
      // P4506R0 Section 5 Rule 2: raw .resume() wrapped in default-constructed guard
      std::pmr::frame_allocator_guard resume_guard;
      h.resume();
    }
    if (worker_slot_after_resume)
      *worker_slot_after_resume = std::pmr::get_current_frame_allocator();
  });
  worker.join();
}

TEST_NOINLINE ContextTask<int> multi_hop_chain(std::coroutine_handle<>* out_suspended) {
  // Before suspension: env_alloc was installed by InitialAwaiter::await_resume
  auto first_child = leaf(10);
  int a            = co_await first_child;

  // Hop across OS threads; RestoreAllocAwaiter::await_resume re-establishes env_alloc on worker
  co_await EnqueueForWorker{out_suspended};

  // Second child created after suspension on worker thread still inherits env_alloc
  auto second_child = leaf(11);
  int b             = co_await second_child;
  co_return a + b;
}

TEST_NOINLINE Task<int> cross_thread_coro(
    std::coroutine_handle<>* out_suspended,
    std::pmr::memory_resource* expected_parent_mr,
    std::pmr::memory_resource* worker_child_mr,
    std::pmr::memory_resource** seen_on_worker) {
  std::pmr::memory_resource* before_suspend = std::pmr::get_current_frame_allocator();
  co_await EnqueueForWorker{out_suspended};
  std::pmr::memory_resource* after_suspend = std::pmr::get_current_frame_allocator();
  assert(before_suspend == expected_parent_mr);
  assert(after_suspend == nullptr);
  *seen_on_worker = after_suspend;

  std::pmr::frame_allocator_guard guard(worker_child_mr);
  auto child = leaf(21);
  guard.restore();
  int v = co_await child;
  // Mutate worker TLS inside coroutine to verify worker's default guard cleans it up
  std::pmr::set_current_frame_allocator(worker_child_mr);
  co_return v;
}

#endif // TEST_HAS_NO_THREADS

} // namespace

int main(int, char**) {
  CountingResource r_default, r_parent, r_child, r_explicit;
  std::pmr::memory_resource* prev_default = std::pmr::set_default_resource(&r_default);

  // 1. Default fallback when current frame allocator is nullptr
  {
    assert(std::pmr::get_current_frame_allocator() == nullptr);
    auto t = leaf(5);
    t.h.resume();
    assert(t.h.promise().value == 10);
  }
  assert(r_default.allocs == 1 && r_default.deallocs == 1 && r_default.live_bytes == 0);

  // 2. Scoped parent & child customization with explicit guard.restore() before co_await
  {
    std::pmr::frame_allocator_guard g(&r_parent);
    auto t = parent_with_child_guard(&r_child, 7);
    g.restore();
    assert(std::pmr::get_current_frame_allocator() == nullptr);
    t.h.resume();
    assert(t.h.promise().value == 14);
  }
  assert(r_parent.allocs == 1 && r_parent.deallocs == 1 && r_parent.live_bytes == 0);
  assert(r_child.allocs == 1 && r_child.deallocs == 1 && r_child.live_bytes == 0);

  // 3. Hybrid std::allocator_arg_t overload overrides ambient slot while coexisting cleanly
  {
    std::pmr::frame_allocator_guard g(&r_parent);
    auto t_explicit = hybrid_leaf(std::allocator_arg, std::pmr::polymorphic_allocator<std::byte>(&r_explicit), 9);
    auto t_ambient  = leaf(9);
    g.restore();
    t_explicit.h.resume();
    t_ambient.h.resume();
    assert(t_explicit.h.promise().value == 109);
    assert(t_ambient.h.promise().value == 18);
  }
  assert(r_explicit.allocs == 1 && r_explicit.deallocs == 1 && r_explicit.live_bytes == 0);
  assert(r_parent.allocs == 2 && r_parent.deallocs == 2 && r_parent.live_bytes == 0);

#ifndef TEST_HAS_NO_THREADS
  CountingResource r_chain, r_worker_child;

  // 4. Multi-hop cross-suspension propagation + worker raw-resume guard protection
  {
    std::coroutine_handle<> suspended{};
    std::pmr::memory_resource* worker_slot_after_resume = &r_chain;
    std::pmr::frame_allocator_guard g(&r_chain);
    auto ct = multi_hop_chain(&suspended);
    g.restore();

    {
      std::pmr::frame_allocator_guard main_resume_guard;
      ct.h.resume();
    }
    assert(std::pmr::get_current_frame_allocator() == nullptr);
    assert(suspended != nullptr);

    resume_on_worker_thread(suspended, &worker_slot_after_resume);
    // Worker's default frame_allocator_guard restored nullptr despite inner RestoreAllocAwaiter writes
    assert(worker_slot_after_resume == nullptr);
    assert(ct.h.promise().value == 42);
  }
  // r_chain allocated: multi_hop_chain + first_child + second_child = 3 frames
  assert(r_chain.allocs == 3 && r_chain.deallocs == 3 && r_chain.live_bytes == 0);

  // 5. Cross-thread suspension/resumption under -O2 (no TLS hoisting) + destruction on third thread
  {
    std::coroutine_handle<> suspended{};
    std::pmr::memory_resource* seen_on_worker = &r_parent;
    std::pmr::frame_allocator_guard g(&r_parent);
    auto t = cross_thread_coro(&suspended, &r_parent, &r_worker_child, &seen_on_worker);
    // Keep &r_parent active during initial resume so before_suspend observes &r_parent on main thread
    t.h.resume();
    assert(suspended != nullptr);

    std::pmr::memory_resource* worker_after = &r_parent;
    resume_on_worker_thread(suspended, &worker_after);
    assert(seen_on_worker == nullptr);
    assert(worker_after == nullptr);
    assert(t.h.promise().value == 42);

    // Destroy frame on a third thread whose TLS is set to null_memory_resource(), proving
    // operator delete uses the trailing footer rather than TLS.
    auto handle             = std::exchange(t.h, {});
    std::thread destroy_thr = support::make_test_thread([handle] {
      std::pmr::frame_allocator_guard poison(std::pmr::null_memory_resource());
      handle.destroy();
    });
    destroy_thr.join();
    assert(std::pmr::get_current_frame_allocator() == &r_parent);
  }
  assert(r_parent.allocs == 3 && r_parent.deallocs == 3 && r_parent.live_bytes == 0);
  assert(r_worker_child.allocs == 1 && r_worker_child.deallocs == 1 && r_worker_child.live_bytes == 0);
#endif // TEST_HAS_NO_THREADS

  assert(r_default.allocs == 1 && r_default.deallocs == 1 && r_default.live_bytes == 0);

  // 6. Inlinable coroutine eligible for [dcl.fct.def.coroutine] HALO elision stays balanced
  {
    CountingResource r_halo;
    {
      std::pmr::frame_allocator_guard g(&r_halo);
      auto t = inline_elidable_leaf(14);
      g.restore();
      t.h.resume();
      assert(t.h.promise().value == 42);
    }
    assert(r_halo.allocs == r_halo.deallocs && r_halo.live_bytes == 0);
  }

  std::pmr::set_default_resource(prev_default);
  assert(std::pmr::get_current_frame_allocator() == nullptr);
  return 0;
}
