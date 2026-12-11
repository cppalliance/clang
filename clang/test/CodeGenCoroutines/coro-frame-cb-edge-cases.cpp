// RUN: %clang_cc1 -triple x86_64-unknown-linux-gnu -std=c++23 -I%S/Inputs -disable-llvm-passes -emit-llvm -o - %s | FileCheck %s --check-prefixes=CHECK,ITANIUM
// RUN: %clang_cc1 -triple x86_64-unknown-linux-gnu -std=c++23 -fexperimental-new-constant-interpreter -I%S/Inputs -disable-llvm-passes -emit-llvm -o - %s | FileCheck %s --check-prefixes=CHECK,ITANIUM
// RUN: %clang_cc1 -triple x86_64-pc-windows-msvc -fms-extensions -std=c++23 -I%S/Inputs -disable-llvm-passes -emit-llvm -o - %s | FileCheck %s --check-prefixes=CHECK,MSVC
// RUN: %clang_cc1 -triple avr-unknown-unknown -std=c++20 -DTEST_HARVARD -emit-llvm -o - %s | FileCheck %s --check-prefix=HARVARD

#if defined(TEST_HARVARD)

extern "C" {
void harvard_cb(int *) {}

// HARVARD-LABEL: define {{.*}}ptr @harvard_select(
// HARVARD: addrspacecast {{[(]?}}ptr addrspace(1) @harvard_cb to ptr
void *harvard_select(bool cond) {
  return cond ? __builtin_coro_fn_ptr(&harvard_cb) : nullptr;
}
}

#else

#include "coroutine.h"

extern "C" {

void edge_cb1(std::frame_cb *);
void edge_cb2(std::frame_cb *);

constexpr void *pick_before_weak() {
  return __builtin_coro_fn_ptr((&edge_cb1 == &edge_cb2) ? &edge_cb1 : &edge_cb2);
}

inline void *pick_runtime_before_weak() {
  return __builtin_coro_fn_ptr((&edge_cb1 == &edge_cb2) ? &edge_cb1 : &edge_cb2);
}

#if !defined(_WIN32)
__attribute__((weak)) void edge_cb1(std::frame_cb *);
__attribute__((weak)) void undef_weak_cb(std::frame_cb *);

// ITANIUM: @g_after_late_weak = {{.*}}global ptr @edge_cb2
constinit void *g_after_late_weak = pick_before_weak();
#endif

void arith_cb(std::frame_cb *) {}

// Pointer arithmetic in non-constexpr folding must scale by 1 byte, not sizeof(void*):
// CHECK-NOT: i64 8
char *g_byte_offset = (char *)__builtin_coro_fn_ptr(&arith_cb) + 1;

} // extern "C"

// C++23 explicit object member functions ("deducing this") on both Itanium and MSVC ABIs:
struct ExplicitObjOp : std::frame_cb {
  int v = 11;
  void on_resume(this std::frame_cb *) {}
  void on_destroy(this std::frame_cb *) noexcept {}
  constexpr ExplicitObjOp() noexcept
      : std::frame_cb(
            std::frame_cb_target<&ExplicitObjOp::on_resume,
                                 &ExplicitObjOp::on_destroy>{}) {}
};

// CHECK: @g_explicit_obj_op =
extern "C" {
constinit ExplicitObjOp g_explicit_obj_op;

#if !defined(_WIN32)
// ITANIUM-LABEL: define {{.*}}ptr @call_after_late_weak(
// ITANIUM: ret ptr @edge_cb2
void *call_after_late_weak() { return pick_runtime_before_weak(); }

// Weak callbacks must emit a runtime null check rather than folding to true:
// ITANIUM-LABEL: define {{.*}}i1 @check_weak_cb(
// ITANIUM: icmp ne ptr @undef_weak_cb, null
bool check_weak_cb() {
  return __builtin_coro_fn_ptr(&undef_weak_cb) ? true : false;
}
#endif
} // extern "C"

#if defined(_WIN32)
__declspec(dllimport) void dll_resume(std::frame_cb *);
__declspec(dllimport) void dll_destroy(std::frame_cb *) noexcept;

struct DllImportOp : std::frame_cb {
  DllImportOp() noexcept
      : std::frame_cb(std::frame_cb_target<&dll_resume, &dll_destroy>{}) {}
};

// MSVC-LABEL: define {{.*}}void @drive_dllimport_op(
extern "C" void drive_dllimport_op() {
  DllImportOp local;
  local.handle().resume();
}
#endif

#endif
