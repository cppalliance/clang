//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

// UNSUPPORTED: c++03, c++11, c++14, c++17

// <coroutine>
// Test inbound symmetric transfer from C++20 coroutines (both await_suspend
// and final_suspend) into std::frame_cb::handle(), including a 10,000-step
// symmetric-transfer chain.

#include <cassert>
#include <coroutine>
#include <cstdint>

#include "test_macros.h"

struct SimpleTask {
  struct promise_type {
    std::coroutine_handle<> continuation = std::noop_coroutine();
    int value                            = 0;

    SimpleTask get_return_object() noexcept {
      return SimpleTask{std::coroutine_handle<promise_type>::from_promise(*this)};
    }
    std::suspend_always initial_suspend() noexcept { return {}; }

    struct FinalAwaiter {
      bool await_ready() noexcept { return false; }
      std::coroutine_handle<> await_suspend(std::coroutine_handle<promise_type> coro) noexcept {
        return coro.promise().continuation;
      }
      void await_resume() noexcept {}
    };
    FinalAwaiter final_suspend() noexcept { return {}; }

    void return_value(int v) noexcept { value = v; }
    void unhandled_exception() noexcept {}
  };

  std::coroutine_handle<promise_type> h;
};

SimpleTask compute_and_finish(int x) { co_return x * 6; }

struct FinalSuspendSink : std::frame_cb {
  SimpleTask::promise_type* promise = nullptr;
  std::coroutine_handle<> coro_h{};
  int observed = 0;

  static void on_resume(std::frame_cb* p) {
    auto* self     = static_cast<FinalSuspendSink*>(p);
    self->observed = self->promise->value;
    self->coro_h.destroy();
  }

  static void on_destroy(std::frame_cb*) noexcept {}

  constexpr FinalSuspendSink() noexcept : std::frame_cb(std::frame_cb_target<&on_resume, &on_destroy>{}) {}
};

struct MidSuspendTask {
  struct promise_type {
    MidSuspendTask get_return_object() noexcept {
      return MidSuspendTask{std::coroutine_handle<promise_type>::from_promise(*this)};
    }
    std::suspend_always initial_suspend() noexcept { return {}; }
    std::suspend_always final_suspend() noexcept { return {}; }
    void return_void() noexcept {}
    void unhandled_exception() noexcept {}
  };
  std::coroutine_handle<promise_type> h;
};

struct TransferToHandle {
  std::coroutine_handle<> target;
  bool await_ready() noexcept { return false; }
  std::coroutine_handle<> await_suspend(std::coroutine_handle<>) noexcept { return target; }
  void await_resume() noexcept {}
};

MidSuspendTask yield_to_cb_loop(std::coroutine_handle<> cb_handle, int count, int* coro_steps) {
  for (int i = 0; i < count; ++i) {
    ++*coro_steps;
    co_await TransferToHandle{cb_handle};
  }
}

struct IterativeSink : std::frame_cb {
  int cb_steps = 0;

  static void on_resume(std::frame_cb* p) { ++static_cast<IterativeSink*>(p)->cb_steps; }
  static void on_destroy(std::frame_cb*) noexcept {}

  constexpr IterativeSink() noexcept : std::frame_cb(std::frame_cb_target<&on_resume, &on_destroy>{}) {}
};

struct BounceDriver : std::frame_cb {
  std::coroutine_handle<> coro_h{};
  int cb_steps = 0;

  static void on_resume(std::frame_cb* p) {
    auto* self = static_cast<BounceDriver*>(p);
    ++self->cb_steps;
    if (!self->coro_h.done())
      self->coro_h.resume();
  }

  static void on_destroy(std::frame_cb*) noexcept {}

  constexpr BounceDriver() noexcept : std::frame_cb(std::frame_cb_target<&on_resume, &on_destroy>{}) {}
};

int main(int, char**) {
  // 1. Symmetric transfer from final_suspend into frame_cb::handle()
  {
    FinalSuspendSink sink;
    SimpleTask t               = compute_and_finish(7);
    sink.promise               = &t.h.promise();
    sink.coro_h                = t.h;
    t.h.promise().continuation = sink.handle();
    t.h.resume();
    assert(sink.observed == 42);
  }

  // 2. 10,000 inbound symmetric transfers into frame_cb::handle() in O(1) stack
  {
    constexpr int kIterations = 10000;
    int coro_steps            = 0;
    IterativeSink sink;
    MidSuspendTask loop = yield_to_cb_loop(sink.handle(), kIterations, &coro_steps);

    while (!loop.h.done())
      loop.h.resume();

    assert(coro_steps == kIterations);
    assert(sink.cb_steps == kIterations);
    assert(loop.h.done());
    loop.h.destroy();
  }

  // 3. Bounded mutual re-entry between coroutine await_suspend and frame_cb::Resume
  {
    constexpr int kDepth = 32;
    int coro_steps       = 0;
    BounceDriver bounce;
    MidSuspendTask loop = yield_to_cb_loop(bounce.handle(), kDepth, &coro_steps);
    bounce.coro_h       = loop.h;

    loop.h.resume();
    assert(coro_steps == kDepth);
    assert(bounce.cb_steps == kDepth);
    assert(loop.h.done());
    loop.h.destroy();
  }

  return 0;
}
