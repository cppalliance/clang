// REQUIRES: aarch64-registered-target
// RUN: %clang_cc1 -triple arm64e-apple-darwin -fptrauth-calls -fptrauth-intrinsics -fptrauth-function-pointer-type-discrimination -std=c++20 -I%S/Inputs -O1 -S -o - %s | FileCheck %s

#include "coroutine.h"

extern "C" {

void arm64e_resume(std::frame_cb *) {}
void arm64e_destroy(std::frame_cb *) noexcept {}

// Dynamic stack initialization loads raw ADRP+ADD symbols without PAC signing:
// CHECK-LABEL: _init_dynamic_arm64e:
// CHECK-NOT: paciza
// CHECK-NOT: pacia
// CHECK-DAG: adrp {{x[0-9]+}}, _arm64e_resume@PAGE
// CHECK-DAG: adrp {{x[0-9]+}}, _arm64e_destroy@PAGE
// CHECK-NOT: paciza
// CHECK-NOT: pacia
// CHECK: bl _escape_handle

// Ordinary function pointer uses @AUTH(ia, ...) on arm64e:
// CHECK-LABEL: _g_signed_ptr:
// CHECK-NEXT: .quad _arm64e_resume@AUTH(ia,{{[0-9]+}})

// frame_cb emits unsigned raw code pointers matching Switch-ABI coroutine frames:
// CHECK-LABEL: _g_arm64e_op:
// CHECK-NEXT: .quad _arm64e_resume{{$}}
// CHECK-NEXT: .quad _arm64e_destroy{{$}}
// CHECK-NEXT: .quad 99

void (*g_signed_ptr)(std::frame_cb *) = &arm64e_resume;

struct Arm64eOp : std::frame_cb {
  long payload = 99;
  constexpr Arm64eOp() noexcept
      : std::frame_cb(
            std::frame_cb_target<&arm64e_resume, &arm64e_destroy>{}) {}
};

constinit Arm64eOp g_arm64e_op;

void escape_handle(void *);

void init_dynamic_arm64e() {
  Arm64eOp local;
  escape_handle(local.handle().address());
}

} // extern "C"
