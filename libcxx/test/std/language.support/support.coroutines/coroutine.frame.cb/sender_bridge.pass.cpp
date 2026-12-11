//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

// UNSUPPORTED: c++03, c++11, c++14, c++17

// <coroutine>
// End-to-end sender/receiver operation state consuming C++20 awaitables
// without a coroutine frame (P4126R2 §2.2 / §4): set_value (value & void),
// set_error (exceptions from await_ready, await_suspend, await_resume), and
// set_stopped (destroy() cancellation).

#include <cassert>
#include <coroutine>
#include <exception>
#include <type_traits>
#include <utility>

#include "count_new.h"
#include "test_macros.h"

template <class Aw, class Rcvr>
class awaitable_op_state : private std::frame_cb {
  Aw aw_;
  Rcvr rcvr_;

  static void complete_resume(awaitable_op_state* self) noexcept {
#ifndef TEST_HAS_NO_EXCEPTIONS
    try {
#endif
      if constexpr (std::is_void_v<decltype(self->aw_.await_resume())>) {
        self->aw_.await_resume();
        std::move(self->rcvr_).set_value();
      } else {
        std::move(self->rcvr_).set_value(self->aw_.await_resume());
      }
#ifndef TEST_HAS_NO_EXCEPTIONS
    } catch (...) {
      std::move(self->rcvr_).set_error(std::current_exception());
    }
#endif
  }

  static void on_resume(std::frame_cb* p) { complete_resume(static_cast<awaitable_op_state*>(p)); }

  static void on_destroy(std::frame_cb* p) noexcept {
    auto* self = static_cast<awaitable_op_state*>(p);
    std::move(self->rcvr_).set_stopped();
  }

public:
  awaitable_op_state(Aw aw, Rcvr rcvr) noexcept
      : std::frame_cb(std::frame_cb_target<&on_resume, &on_destroy>{}), aw_(std::move(aw)), rcvr_(std::move(rcvr)) {}

  void start() noexcept {
#ifndef TEST_HAS_NO_EXCEPTIONS
    try {
#endif
      if (aw_.await_ready()) {
        complete_resume(this);
        return;
      }
      using SuspendResult = decltype(aw_.await_suspend(this->handle()));
      if constexpr (std::is_void_v<SuspendResult>) {
        aw_.await_suspend(this->handle());
      } else if constexpr (std::is_same_v<SuspendResult, bool>) {
        if (!aw_.await_suspend(this->handle()))
          complete_resume(this);
      } else {
        aw_.await_suspend(this->handle()).resume();
      }
#ifndef TEST_HAS_NO_EXCEPTIONS
    } catch (...) {
      std::move(rcvr_).set_error(std::current_exception());
    }
#endif
  }
};

template <class Aw, class Rcvr>
awaitable_op_state(Aw, Rcvr) -> awaitable_op_state<Aw, Rcvr>;

enum class CompletionKind { None, Value, VoidValue, Error, Stopped };

struct ReceiverOutcome {
  CompletionKind kind = CompletionKind::None;
  int value           = 0;
  std::exception_ptr err{};
};

struct TestReceiver {
  ReceiverOutcome* out;

  void set_value(int v) && noexcept {
    out->kind  = CompletionKind::Value;
    out->value = v;
  }

  void set_value() && noexcept { out->kind = CompletionKind::VoidValue; }

  void set_error(std::exception_ptr e) && noexcept {
    out->kind = CompletionKind::Error;
    out->err  = std::move(e);
  }

  void set_stopped() && noexcept { out->kind = CompletionKind::Stopped; }
};

struct AsyncValueAwaitable {
  std::coroutine_handle<>* pending;
  int result;
  bool await_ready() const noexcept { return false; }
  void await_suspend(std::coroutine_handle<> h) noexcept { *pending = h; }
  int await_resume() const noexcept { return result; }
};

struct AsyncVoidAwaitable {
  std::coroutine_handle<>* pending;
  int* counter;
  bool await_ready() const noexcept { return false; }
  void await_suspend(std::coroutine_handle<> h) noexcept { *pending = h; }
  void await_resume() const noexcept { ++*counter; }
};

#ifndef TEST_HAS_NO_EXCEPTIONS
enum class ThrowStage { Ready, Suspend, Resume };

struct ThrowingAwaitable {
  ThrowStage stage;
  std::coroutine_handle<>* pending;
  int error_id;

  bool await_ready() const {
    if (stage == ThrowStage::Ready)
      throw error_id;
    return false;
  }

  void await_suspend(std::coroutine_handle<> h) {
    if (stage == ThrowStage::Suspend)
      throw error_id;
    *pending = h;
  }

  int await_resume() const {
    if (stage == ThrowStage::Resume)
      throw error_id;
    return 0;
  }
};
#endif

int main(int, char**) {
  // Zero-allocation value, void, and cancellation completion channels
  {
    DisableAllocationGuard no_alloc;

    // 1. set_value(int)
    {
      std::coroutine_handle<> h{};
      ReceiverOutcome out;
      awaitable_op_state op{AsyncValueAwaitable{&h, 2026}, TestReceiver{&out}};
      op.start();
      assert(out.kind == CompletionKind::None);
      assert(h);
      h.resume();
      assert(out.kind == CompletionKind::Value);
      assert(out.value == 2026);
    }

    // 2. set_value() for void awaitable
    {
      std::coroutine_handle<> h{};
      int side = 0;
      ReceiverOutcome out;
      awaitable_op_state op{AsyncVoidAwaitable{&h, &side}, TestReceiver{&out}};
      op.start();
      assert(out.kind == CompletionKind::None);
      h.resume();
      assert(side == 1);
      assert(out.kind == CompletionKind::VoidValue);
    }

    // 3. set_stopped() when upstream destroys the suspended continuation handle
    {
      std::coroutine_handle<> h{};
      ReceiverOutcome out;
      awaitable_op_state op{AsyncValueAwaitable{&h, 999}, TestReceiver{&out}};
      op.start();
      assert(out.kind == CompletionKind::None);
      h.destroy();
      assert(out.kind == CompletionKind::Stopped);
    }
  }

#ifndef TEST_HAS_NO_EXCEPTIONS
  // 4. set_error(exception_ptr) from await_ready, await_suspend, and await_resume
  auto verify_error = [](ThrowStage stage, int expected_code) {
    std::coroutine_handle<> h{};
    ReceiverOutcome out;
    awaitable_op_state op{ThrowingAwaitable{stage, &h, expected_code}, TestReceiver{&out}};
    op.start();
    if (stage == ThrowStage::Resume) {
      assert(out.kind == CompletionKind::None);
      assert(h);
      h.resume();
    }
    assert(out.kind == CompletionKind::Error);
    assert(out.err != nullptr);
    int caught = 0;
    try {
      std::rethrow_exception(out.err);
    } catch (int code) {
      caught = code;
    }
    assert(caught == expected_code);
  };

  verify_error(ThrowStage::Ready, 101);
  verify_error(ThrowStage::Suspend, 202);
  verify_error(ThrowStage::Resume, 303);
#endif

  return 0;
}
