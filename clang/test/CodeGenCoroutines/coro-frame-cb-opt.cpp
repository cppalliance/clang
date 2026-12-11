// RUN: %clang_cc1 -triple x86_64-unknown-linux-gnu -std=c++20 -I%S/Inputs -O2 -emit-llvm -o - %s | FileCheck %s
// RUN: %clang_cc1 -triple i386-unknown-linux-gnu -std=c++20 -I%S/Inputs -O2 -emit-llvm -o - %s | FileCheck %s
// RUN: %clang_cc1 -triple arm64e-apple-darwin -fptrauth-calls -fptrauth-intrinsics -fptrauth-function-pointer-type-discrimination -std=c++20 -I%S/Inputs -O2 -emit-llvm -o - %s | FileCheck %s

#include "coroutine.h"

extern "C" {

struct SyncOp : std::frame_cb {
  int *acc;
  int delta;

  static void on_resume(std::frame_cb *p) {
    auto *self = static_cast<SyncOp *>(p);
    *self->acc += self->delta;
  }

  static void on_destroy(std::frame_cb *p) noexcept {
    auto *self = static_cast<SyncOp *>(p);
    *self->acc *= 7;
  }

  constexpr SyncOp(int *a, int d) noexcept
      : std::frame_cb(std::frame_cb_target<&on_resume, &on_destroy>{}),
        acc(a), delta(d) {}
};

// Full devirtualization, inlining, and SROA eliminate the frame_cb stack alloca completely:
// CHECK-LABEL: define {{.*}}i32 @fold_sync_frame_cb(
// CHECK-NEXT: {{.*}}:
// CHECK-NEXT: ret i32 49
int fold_sync_frame_cb() {
  int total = 3;
  SyncOp op(&total, 4);
  std::coroutine_handle<> h = op.handle();
  if (!h.done())
    h.resume();
  h.destroy();
  return total;
}

struct HeaderPad {
  long a = 1;
  long b = 2;
};

struct MultiSyncOp : HeaderPad, std::frame_cb {
  int *out;

  static void on_resume(std::frame_cb *p) {
    auto *self = static_cast<MultiSyncOp *>(p);
    *self->out = static_cast<int>(self->a + self->b + 74);
  }

  static void on_destroy(std::frame_cb *) noexcept {}

  constexpr explicit MultiSyncOp(int *o) noexcept
      : HeaderPad{},
        std::frame_cb(std::frame_cb_target<&on_resume, &on_destroy>{}),
        out(o) {}
};

// Non-zero base offset under multiple inheritance also devirtualizes and folds to a constant:
// CHECK-LABEL: define {{.*}}i32 @fold_multi_inherit_frame_cb(
// CHECK-NEXT: entry:
// CHECK-NEXT: ret i32 77
int fold_multi_inherit_frame_cb() {
  int result = 0;
  MultiSyncOp op(&result);
  op.handle().resume();
  op.handle().destroy();
  return result;
}

struct ImmediateResumeAwaiter {
  int val;
  bool await_ready() noexcept { return false; }
  void await_suspend(std::coroutine_handle<> h) noexcept { h.resume(); }
  int await_resume() noexcept { return val; }
};

struct AwaitConsumer : std::frame_cb {
  ImmediateResumeAwaiter aw;
  int *dest;

  static void on_resume(std::frame_cb *p) {
    auto *self = static_cast<AwaitConsumer *>(p);
    *self->dest = self->aw.await_resume();
  }

  static void on_destroy(std::frame_cb *) noexcept {}

  constexpr AwaitConsumer(int v, int *d) noexcept
      : std::frame_cb(std::frame_cb_target<&on_resume, &on_destroy>{}),
        aw{v}, dest(d) {}

  void start() noexcept {
    if (!aw.await_ready())
      aw.await_suspend(handle());
    else
      on_resume(this);
  }
};

// Consuming an awaitable via frame_cb folds completely to a constant with zero allocation:
// CHECK-LABEL: define {{.*}}i32 @fold_awaitable_consumer(
// CHECK-NEXT: {{.*}}:
// CHECK-NEXT: ret i32 123
int fold_awaitable_consumer() {
  int out = 0;
  AwaitConsumer c(123, &out);
  c.start();
  return out;
}

} // extern "C"
