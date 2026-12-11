// RUN: %clang_cc1 -triple x86_64-unknown-linux-gnu -std=c++20 -I%S/Inputs -disable-llvm-passes -emit-llvm -o - %s | FileCheck %s --check-prefixes=CHECK,RAW
// RUN: %clang_cc1 -triple x86_64-unknown-linux-gnu -std=c++20 -fexperimental-new-constant-interpreter -I%S/Inputs -disable-llvm-passes -emit-llvm -o - %s | FileCheck %s --check-prefixes=CHECK,RAW
// RUN: %clang_cc1 -triple x86_64-pc-windows-msvc -std=c++20 -I%S/Inputs -disable-llvm-passes -emit-llvm -o - %s | FileCheck %s --check-prefixes=CHECK,RAW
// RUN: %clang_cc1 -triple i386-unknown-linux-gnu -std=c++20 -I%S/Inputs -disable-llvm-passes -emit-llvm -o - %s | FileCheck %s --check-prefixes=CHECK,RAW
// RUN: %clang_cc1 -triple i686-pc-windows-msvc -std=c++20 -I%S/Inputs -disable-llvm-passes -emit-llvm -o - %s | FileCheck %s --check-prefixes=CHECK,RAW
// RUN: %clang_cc1 -triple aarch64-unknown-linux-gnu -std=c++20 -I%S/Inputs -disable-llvm-passes -emit-llvm -o - %s | FileCheck %s --check-prefixes=CHECK,RAW
// RUN: %clang_cc1 -triple arm64e-apple-darwin -fptrauth-calls -fptrauth-intrinsics -std=c++20 -I%S/Inputs -disable-llvm-passes -emit-llvm -o - %s | FileCheck %s --check-prefixes=CHECK,PTRAUTH-NODISC
// RUN: %clang_cc1 -triple arm64e-apple-darwin -fptrauth-calls -fptrauth-intrinsics -fptrauth-function-pointer-type-discrimination -std=c++20 -I%S/Inputs -disable-llvm-passes -emit-llvm -o - %s | FileCheck %s --check-prefixes=CHECK,PTRAUTH-DISC
// RUN: %clang_cc1 -triple wasm32-unknown-unknown -std=c++20 -I%S/Inputs -disable-llvm-passes -emit-llvm -o - %s | FileCheck %s --check-prefixes=CHECK,RAW
// RUN: %clang_cc1 -triple arm64e-apple-darwin -fptrauth-calls -fptrauth-intrinsics -fptrauth-function-pointer-type-discrimination -std=c++20 -I%S/Inputs -O1 -emit-llvm -o - %s | FileCheck %s --check-prefix=ARM64E-OPT

#include "coroutine.h"

extern "C" {

void on_resume_cb(std::frame_cb *p);
void on_destroy_cb(std::frame_cb *p) noexcept;

// Ordinary C++ function pointer global is signed under -fptrauth-calls on arm64e.
// RAW: @g_signed_fn_ptr = {{.*}}global ptr @on_resume_cb
// PTRAUTH-NODISC: @g_signed_fn_ptr = {{.*}}global ptr ptrauth (ptr @on_resume_cb, i32 0)
// PTRAUTH-DISC: @g_signed_fn_ptr = {{.*}}global ptr ptrauth (ptr @on_resume_cb, i32 0, i64 {{[0-9]+}})
void (*g_signed_fn_ptr)(std::frame_cb *) = &on_resume_cb;

struct StaticCallbackOp : std::frame_cb {
  int state = 42;
  constexpr StaticCallbackOp() noexcept
      : std::frame_cb(std::frame_cb_target<&on_resume_cb, &on_destroy_cb>{}) {}
};

// frame_cb slots always emit unsigned raw Function* pointers matching Switch-ABI coroutine frames.
// CHECK: @g_cb_op = {{.*}}global {{.*}}ptr @on_resume_cb, ptr @on_destroy_cb{{.*}}i32 42
// ARM64E-OPT: @g_cb_op = {{.*}}local_unnamed_addr global {{.*}}ptr @on_resume_cb, ptr @on_destroy_cb{{.*}}i32 42
constinit StaticCallbackOp g_cb_op;

void sink_state(int);

void on_resume_cb(std::frame_cb *p) {
  auto *self = static_cast<StaticCallbackOp *>(p);
  sink_state(self->state);
}

void on_destroy_cb(std::frame_cb *p) noexcept {
  auto *self = static_cast<StaticCallbackOp *>(p);
  sink_state(-self->state);
}

// CHECK-LABEL: define {{.*}}void @drive_dynamic_cb(
// CHECK-NOT: ptrauth
// CHECK: ret void
void drive_dynamic_cb() {
  StaticCallbackOp local_op;
  std::coroutine_handle<> h = local_op.handle();
  if (!h.done())
    h.resume();
  h.destroy();
}

// Inline coroutine_handle methods emitted right after drive_dynamic_cb:
// CHECK-DAG: call void @llvm.coro.resume(ptr
// CHECK-DAG: call void @llvm.coro.destroy(ptr

struct PrefixData {
  void *pad1 = nullptr;
  void *pad2 = nullptr;
};

struct MultiInheritOp : PrefixData, std::frame_cb {
  int code = 7;
  static void on_resume(std::frame_cb *p) {
    sink_state(static_cast<MultiInheritOp *>(p)->code);
  }
  static void on_destroy(std::frame_cb *) noexcept {}
  constexpr MultiInheritOp() noexcept
      : PrefixData{},
        std::frame_cb(std::frame_cb_target<&on_resume, &on_destroy>{}) {}
};

// CHECK-LABEL: define {{.*}}void @drive_multi_inherit_cb(
// CHECK: getelementptr inbounds i8, ptr %{{.*}}, i{{32|64}} {{8|16}}
// CHECK: ret void
void drive_multi_inherit_cb() {
  MultiInheritOp m;
  m.handle().resume();
}

} // extern "C"

struct Task {
  struct promise_type {
    std::coroutine_handle<> continuation = std::noop_coroutine();
    Task get_return_object() noexcept {
      return Task{std::coroutine_handle<promise_type>::from_promise(*this)};
    }
    std::suspend_always initial_suspend() noexcept { return {}; }
    struct FinalAwaiter {
      bool await_ready() noexcept { return false; }
      std::coroutine_handle<>
      await_suspend(std::coroutine_handle<promise_type> h) noexcept {
        return h.promise().continuation;
      }
      void await_resume() noexcept {}
    };
    FinalAwaiter final_suspend() noexcept { return {}; }
    void return_void() noexcept {}
    void unhandled_exception() noexcept {}
  };
  std::coroutine_handle<promise_type> h;
};

// ARM64E-OPT-LABEL: define {{.*}}coro_symmetric_transfer_to_cb{{.*}}.resume(
// ARM64E-OPT-NOT: ptrauth
// ARM64E-OPT: call void %{{.*}}(ptr {{.*}})
Task coro_symmetric_transfer_to_cb(std::frame_cb *cb) {
  struct TransferToCb {
    std::frame_cb *target;
    bool await_ready() noexcept { return false; }
    std::coroutine_handle<> await_suspend(std::coroutine_handle<>) noexcept {
      return target->handle();
    }
    void await_resume() noexcept {}
  };
  co_await TransferToCb{cb};
}

// Deferred base-object constructors for frame_cb store raw Function* pointers without ptrauth:
// CHECK-DAG: store ptr @on_resume_cb, ptr
// CHECK-DAG: store ptr @on_destroy_cb, ptr
