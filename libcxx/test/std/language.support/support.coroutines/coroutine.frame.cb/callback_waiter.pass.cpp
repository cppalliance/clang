//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

// UNSUPPORTED: c++03, c++11, c++14, c++17

// <coroutine>
// End-to-end callback_waiter tests (P4126R2 §2.1) across void-, bool-, and
// coroutine_handle-returning await_suspend overloads as well as two-argument
// context awaitables, verifying zero heap allocations.

#include <cassert>
#include <coroutine>
#include <type_traits>
#include <utility>

#include "count_new.h"
#include "test_macros.h"

template <class Aw, class Cb>
class callback_waiter : private std::frame_cb {
  Aw aw_;
  Cb cb_;
  bool destroyed_ = false;

  static void on_resume(std::frame_cb* p) {
    auto* self = static_cast<callback_waiter*>(p);
    if constexpr (std::is_void_v<decltype(self->aw_.await_resume())>) {
      self->aw_.await_resume();
      self->cb_();
    } else {
      self->cb_(self->aw_.await_resume());
    }
  }

  static void on_destroy(std::frame_cb* p) noexcept {
    auto* self       = static_cast<callback_waiter*>(p);
    self->destroyed_ = true;
  }

public:
  callback_waiter(Aw aw, Cb cb) noexcept
      : std::frame_cb(std::frame_cb_target<&on_resume, &on_destroy>{}), aw_(std::move(aw)), cb_(std::move(cb)) {}

  void start() {
    if (aw_.await_ready()) {
      on_resume(this);
      return;
    }
    using SuspendResult = decltype(aw_.await_suspend(this->handle()));
    if constexpr (std::is_void_v<SuspendResult>) {
      aw_.await_suspend(this->handle());
    } else if constexpr (std::is_same_v<SuspendResult, bool>) {
      if (!aw_.await_suspend(this->handle()))
        on_resume(this);
    } else {
      std::coroutine_handle<> next = aw_.await_suspend(this->handle());
      next.resume();
    }
  }

  template <class Ctx>
  void start_with_context(Ctx& ctx) {
    if (aw_.await_ready()) {
      on_resume(this);
      return;
    }
    aw_.await_suspend(this->handle(), ctx);
  }

  bool was_destroyed() const noexcept { return destroyed_; }
};

template <class Aw, class Cb>
callback_waiter(Aw, Cb) -> callback_waiter<Aw, Cb>;

struct ReadyValueAwaiter {
  int v;
  bool await_ready() const noexcept { return true; }
  void await_suspend(std::coroutine_handle<>) const noexcept {}
  int await_resume() const noexcept { return v; }
};

struct ReadyVoidAwaiter {
  int* side_effect;
  bool await_ready() const noexcept { return true; }
  void await_suspend(std::coroutine_handle<>) const noexcept {}
  void await_resume() const noexcept { ++*side_effect; }
};

struct DeferredVoidSuspendAwaiter {
  std::coroutine_handle<>* slot;
  int value;
  bool await_ready() const noexcept { return false; }
  void await_suspend(std::coroutine_handle<> h) noexcept { *slot = h; }
  int await_resume() const noexcept { return value; }
};

struct BoolSuspendAwaiter {
  bool should_suspend;
  std::coroutine_handle<>* slot;
  int value;
  bool await_ready() const noexcept { return false; }
  bool await_suspend(std::coroutine_handle<> h) noexcept {
    if (should_suspend) {
      *slot = h;
      return true;
    }
    return false;
  }
  int await_resume() const noexcept { return value; }
};

struct HandleReturningAwaiter {
  std::coroutine_handle<> bounce;
  std::coroutine_handle<>* saved_caller;
  int value;
  bool await_ready() const noexcept { return false; }
  std::coroutine_handle<> await_suspend(std::coroutine_handle<> h) noexcept {
    *saved_caller = h;
    return bounce;
  }
  int await_resume() const noexcept { return value; }
};

struct ExecutionContext {
  std::coroutine_handle<> queued{};
  int tag = 0;
};

struct ContextAwaiter {
  int base;
  int observed_tag = 0;
  bool await_ready() const noexcept { return false; }
  void await_suspend(std::coroutine_handle<> h, ExecutionContext& ctx) noexcept {
    observed_tag = ctx.tag;
    ctx.queued   = h;
  }
  int await_resume() const noexcept { return base + observed_tag; }
};

int main(int, char**) {
  DisableAllocationGuard no_alloc;

  // 1. await_ready() == true (value and void)
  {
    int got = 0;
    callback_waiter w1{ReadyValueAwaiter{19}, [&](int x) { got = x; }};
    w1.start();
    assert(got == 19);

    int side    = 0;
    bool called = false;
    callback_waiter w2{ReadyVoidAwaiter{&side}, [&]() { called = true; }};
    w2.start();
    assert(side == 1);
    assert(called);
  }

  // 2. void-returning await_suspend (deferred resumption and deferred destroy)
  {
    std::coroutine_handle<> pending{};
    int got = 0;
    callback_waiter w{DeferredVoidSuspendAwaiter{&pending, 55}, [&](int x) { got = x; }};
    w.start();
    assert(got == 0);
    assert(pending);
    pending.resume();
    assert(got == 55);

    std::coroutine_handle<> cancel_slot{};
    int never = 0;
    callback_waiter wc{DeferredVoidSuspendAwaiter{&cancel_slot, 99}, [&](int x) { never = x; }};
    wc.start();
    assert(cancel_slot);
    cancel_slot.destroy();
    assert(never == 0);
    assert(wc.was_destroyed());
  }

  // 3. bool-returning await_suspend (false = immediate, true = suspended)
  {
    std::coroutine_handle<> slot{};
    int got_false = 0;
    callback_waiter wf{BoolSuspendAwaiter{false, &slot, 31}, [&](int x) { got_false = x; }};
    wf.start();
    assert(!slot);
    assert(got_false == 31);

    int got_true = 0;
    callback_waiter wt{BoolSuspendAwaiter{true, &slot, 62}, [&](int x) { got_true = x; }};
    wt.start();
    assert(got_true == 0);
    assert(slot);
    slot.resume();
    assert(got_true == 62);
  }

  // 4. coroutine_handle-returning await_suspend (symmetric transfer into peer frame_cb)
  {
    struct PeerDriver : std::frame_cb {
      std::coroutine_handle<> caller{};
      int peer_runs = 0;
      static void on_resume(std::frame_cb* p) {
        auto* self = static_cast<PeerDriver*>(p);
        ++self->peer_runs;
        self->caller.resume();
      }
      static void on_destroy(std::frame_cb*) noexcept {}
      constexpr PeerDriver() noexcept : std::frame_cb(std::frame_cb_target<&on_resume, &on_destroy>{}) {}
    } peer;

    int got = 0;
    callback_waiter wh{HandleReturningAwaiter{peer.handle(), &peer.caller, 88}, [&](int x) { got = x; }};
    wh.start();
    assert(peer.peer_runs == 1);
    assert(got == 88);
  }

  // 5. Two-argument context awaitable (P4126R1/R2)
  {
    ExecutionContext ctx{{}, 7};
    int got = 0;
    callback_waiter wx{ContextAwaiter{100}, [&](int x) { got = x; }};
    wx.start_with_context(ctx);
    assert(got == 0);
    assert(ctx.queued);
    ctx.queued.resume();
    assert(got == 107);
  }

  return 0;
}
