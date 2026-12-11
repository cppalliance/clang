//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

// REQUIRES: linux
// UNSUPPORTED: c++03, c++11, c++14, c++17
// UNSUPPORTED: no-threads
// UNSUPPORTED: LLVM-LIBC-FIXME
// UNSUPPORTED: availability-pmr-missing
// UNSUPPORTED: availability-frame-allocator-missing

// Validate P4506R0 Section 3.1 cross-DSO sharing: out-of-line accessors in libc++.so keep a
// single per-thread frame-allocator slot shared across an executable and dlopen(..., RTLD_LOCAL)
// plugins compiled with -fvisibility=hidden, -fvisibility-inlines-hidden, -Wl,-Bsymbolic, and a
// restrictive linker version script hiding all unexported symbols.

// RUN: %{python} -c 'print("{ global: plugin_*; local: *; };")' > %t.ver
// RUN: %{cxx} %s -DBUILD_PLUGIN_A %{flags} %{compile_flags} -O2 -fPIC -shared -fvisibility=hidden -fvisibility-inlines-hidden -Wl,-Bsymbolic -Wl,--version-script=%t.ver %{link_flags} -o %{temp}/libplugin_a.so
// RUN: %{cxx} %s -DBUILD_PLUGIN_B %{flags} %{compile_flags} -O2 -fPIC -shared -fvisibility=hidden -fvisibility-inlines-hidden -Wl,-Bsymbolic -Wl,--version-script=%t.ver %{link_flags} -o %{temp}/libplugin_b.so
// RUN: %{cxx} %s -DBUILD_MAIN %{flags} %{compile_flags} -O2 -fvisibility=hidden -fvisibility-inlines-hidden %{link_flags} -ldl -o %t.exe
// RUN: %{exec} %t.exe ./libplugin_a.so ./libplugin_b.so

#include <coroutine>
#include <cstddef>
#include <cstring>
#include <exception>
#include <memory_resource>

constexpr std::size_t kPluginFrameAlign =
    alignof(std::max_align_t) > __STDCPP_DEFAULT_NEW_ALIGNMENT__
        ? alignof(std::max_align_t)
        : __STDCPP_DEFAULT_NEW_ALIGNMENT__;

struct PluginCoro {
  struct promise_type {
    int result = 0;

    static void* operator new(std::size_t size) {
      auto* mr = std::pmr::get_current_frame_allocator();
      if (!mr)
        mr = std::pmr::get_default_resource();
      std::size_t total = size + sizeof(std::pmr::memory_resource*);
      void* raw         = mr->allocate(total, kPluginFrameAlign);
      std::memcpy(static_cast<char*>(raw) + size, &mr, sizeof(mr));
      return raw;
    }

    static void operator delete(void* ptr, std::size_t size) noexcept {
      std::pmr::memory_resource* mr = nullptr;
      std::memcpy(&mr, static_cast<char*>(ptr) + size, sizeof(mr));
      mr->deallocate(ptr, size + sizeof(std::pmr::memory_resource*), kPluginFrameAlign);
    }

    PluginCoro get_return_object() noexcept {
      return PluginCoro{std::coroutine_handle<promise_type>::from_promise(*this).address()};
    }
    std::suspend_always initial_suspend() noexcept { return {}; }
    std::suspend_always final_suspend() noexcept { return {}; }
    void return_value(int v) noexcept { result = v; }
    void unhandled_exception() { std::terminate(); }
  };

  void* raw_frame = nullptr;
};

#if defined(BUILD_PLUGIN_A)

namespace {
PluginCoro make_coro(int x) { co_return x * 3; }
} // namespace

extern "C" __attribute__((visibility("default"))) std::pmr::memory_resource* plugin_a_new_delete() noexcept {
  return std::pmr::new_delete_resource();
}

extern "C" __attribute__((visibility("default"))) std::pmr::memory_resource* plugin_a_get_slot() noexcept {
  return std::pmr::get_current_frame_allocator();
}

extern "C" __attribute__((visibility("default"))) void plugin_a_set_slot(std::pmr::memory_resource* mr) noexcept {
  std::pmr::set_current_frame_allocator(mr);
}

extern "C" __attribute__((visibility("default"))) void* plugin_a_create_coro(int x) { return make_coro(x).raw_frame; }

#elif defined(BUILD_PLUGIN_B)

extern "C" __attribute__((visibility("default"))) std::pmr::memory_resource* plugin_b_get_slot() noexcept {
  return std::pmr::get_current_frame_allocator();
}

extern "C" __attribute__((visibility("default"))) int
plugin_b_resume_and_mutate(void* raw_frame, std::pmr::memory_resource* temp_mr) {
  std::pmr::frame_allocator_guard guard(temp_mr);
  auto h = std::coroutine_handle<PluginCoro::promise_type>::from_address(raw_frame);
  h.resume();
  return h.promise().result;
}

#elif defined(BUILD_MAIN)

#  include <atomic>
#  include <cassert>
#  include <dlfcn.h>
#  include <thread>

#  include "make_test_thread.h"

namespace {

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

} // namespace

int main(int argc, char** argv) {
  assert(argc == 3);

  void* lib_a = ::dlopen(argv[1], RTLD_LOCAL | RTLD_NOW);
  assert(lib_a != nullptr);
  void* lib_b = ::dlopen(argv[2], RTLD_LOCAL | RTLD_NOW);
  assert(lib_b != nullptr);

  using NewDelFn = std::pmr::memory_resource* (*)() noexcept;
  using GetFn    = std::pmr::memory_resource* (*)() noexcept;
  using SetFn    = void (*)(std::pmr::memory_resource*) noexcept;
  using CreateFn = void* (*)(int);
  using ResumeFn = int (*)(void*, std::pmr::memory_resource*);

  auto a_newdel = reinterpret_cast<NewDelFn>(::dlsym(lib_a, "plugin_a_new_delete"));
  auto a_get    = reinterpret_cast<GetFn>(::dlsym(lib_a, "plugin_a_get_slot"));
  auto a_set    = reinterpret_cast<SetFn>(::dlsym(lib_a, "plugin_a_set_slot"));
  auto a_create = reinterpret_cast<CreateFn>(::dlsym(lib_a, "plugin_a_create_coro"));
  auto b_get    = reinterpret_cast<GetFn>(::dlsym(lib_b, "plugin_b_get_slot"));
  auto b_resume = reinterpret_cast<ResumeFn>(::dlsym(lib_b, "plugin_b_resume_and_mutate"));
  assert(a_newdel && a_get && a_set && a_create && b_get && b_resume);

  // When linked against shared libc++.so, main and both RTLD_LOCAL/-Bsymbolic plugins
  // must share the exact same per-thread frame-allocator slot.
  const bool shared_libcxx = (a_newdel() == std::pmr::new_delete_resource());
  if (shared_libcxx) {
    CountingResource r_main, r_temp, r_worker;

    assert(std::pmr::get_current_frame_allocator() == nullptr);
    assert(a_get() == nullptr);
    assert(b_get() == nullptr);

    {
      std::pmr::frame_allocator_guard g(&r_main);
      assert(a_get() == &r_main);
      assert(b_get() == &r_main);

      // Allocate coroutine frame inside RTLD_LOCAL plugin_a using main's guarded resource
      void* raw = a_create(14);
      assert(r_main.allocs == 1 && r_main.deallocs == 0 && r_main.live_bytes > 0);

      // Resume inside RTLD_LOCAL plugin_b under a nested guard, verifying restoration back to &r_main
      int out = b_resume(raw, &r_temp);
      assert(out == 42);
      assert(std::pmr::get_current_frame_allocator() == &r_main);
      assert(a_get() == &r_main);
      assert(b_get() == &r_main);

      // Mutate from plugin_a while main's same-allocator guard is tested
      {
        std::pmr::frame_allocator_guard same(&r_main);
        a_set(&r_temp);
        assert(std::pmr::get_current_frame_allocator() == &r_temp);
        assert(b_get() == &r_temp);
      }
      assert(std::pmr::get_current_frame_allocator() == &r_main);

      // Destroy plugin_a's coroutine frame on a worker thread (before dlclose!)
      std::thread worker = support::make_test_thread([&] {
        assert(std::pmr::get_current_frame_allocator() == nullptr);
        assert(a_get() == nullptr);
        assert(b_get() == nullptr);

        std::pmr::frame_allocator_guard wg(&r_worker);
        assert(a_get() == &r_worker);
        assert(b_get() == &r_worker);

        auto h = std::coroutine_handle<PluginCoro::promise_type>::from_address(raw);
        h.destroy();
      });
      worker.join();
      assert(r_main.allocs == 1 && r_main.deallocs == 1 && r_main.live_bytes == 0);
    }

    assert(std::pmr::get_current_frame_allocator() == nullptr);
    assert(a_get() == nullptr);
    assert(b_get() == nullptr);
  }

  int rc_b = ::dlclose(lib_b);
  assert(rc_b == 0);
  int rc_a = ::dlclose(lib_a);
  assert(rc_a == 0);
  return 0;
}

#endif
