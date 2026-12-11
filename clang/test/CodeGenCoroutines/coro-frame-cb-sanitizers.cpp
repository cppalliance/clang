// RUN: %clang_cc1 -triple x86_64-unknown-linux-gnu -std=c++20 -I%S/Inputs -fsanitize=function -O1 -emit-llvm -o - %s | FileCheck %s --check-prefixes=CHECK,FUNCSAN
// RUN: %clang_cc1 -triple aarch64-unknown-linux-gnu -std=c++20 -I%S/Inputs -fsanitize=function -O1 -emit-llvm -o - %s | FileCheck %s --check-prefixes=CHECK,FUNCSAN
// RUN: %clang_cc1 -triple x86_64-unknown-linux-gnu -std=c++20 -I%S/Inputs -fsanitize=kcfi -O1 -emit-llvm -o - %s | FileCheck %s --check-prefixes=CHECK,KCFI
// RUN: %clang_cc1 -triple aarch64-unknown-linux-gnu -std=c++20 -I%S/Inputs -fsanitize=kcfi -O1 -emit-llvm -o - %s | FileCheck %s --check-prefixes=CHECK,KCFI
// RUN: %clang_cc1 -triple x86_64-unknown-linux-gnu -std=c++20 -I%S/Inputs -fsanitize=cfi-icall -flto -fvisibility=hidden -O1 -emit-llvm -o - %s | FileCheck %s --check-prefixes=CHECK,CFI-ICALL
// RUN: %clang_cc1 -triple aarch64-unknown-linux-gnu -std=c++20 -I%S/Inputs -fexperimental-pointer-field-protection-abi -fexperimental-pointer-field-protection-tagged -disable-llvm-passes -emit-llvm -o - %s | FileCheck %s --check-prefix=PFP
// RUN: %clang_cc1 -triple aarch64-unknown-linux-gnu -std=c++20 -fexperimental-new-constant-interpreter -I%S/Inputs -fexperimental-pointer-field-protection-abi -fexperimental-pointer-field-protection-tagged -disable-llvm-passes -emit-llvm -o - %s | FileCheck %s --check-prefix=PFP
// RUN: %clang_cc1 -triple x86_64-unknown-linux-gnu -std=c++20 -I%S/Inputs -fsanitize=address -O1 -emit-llvm -o - %s | FileCheck %s --check-prefixes=CHECK,ASAN
// RUN: %clang_cc1 -triple aarch64-unknown-linux-gnu -std=c++20 -I%S/Inputs -fsanitize=hwaddress -O1 -emit-llvm -o - %s | FileCheck %s --check-prefixes=CHECK,HWASAN
// RUN: %clang_cc1 -triple x86_64-unknown-linux-gnu -std=c++20 -I%S/Inputs -fsanitize=memory -O1 -emit-llvm -o - %s | FileCheck %s --check-prefixes=CHECK,MSAN
// RUN: %clang_cc1 -triple x86_64-unknown-linux-gnu -std=c++20 -I%S/Inputs -fsanitize=thread -O1 -emit-llvm -o - %s | FileCheck %s --check-prefixes=CHECK,TSAN
// RUN: %clang_cc1 -triple x86_64-unknown-linux-gnu -std=c++20 -I%S/Inputs -fsanitize=alignment,null,object-size,vptr,return,unreachable -O1 -emit-llvm -o - %s | FileCheck %s --check-prefixes=CHECK,UBSAN

#include "coroutine.h"

extern "C" {

extern int g_san_int;
void san_sink(int);

void san_resume(std::frame_cb *p);
void san_destroy(std::frame_cb *p) noexcept;

struct SanOp : std::frame_cb {
  int *user_ptr;
  constexpr explicit SanOp(int *p) noexcept
      : std::frame_cb(std::frame_cb_target<&san_resume, &san_destroy>{}),
        user_ptr(p) {}
};

// Under PFP, frame_cb's __resume_ and __destroy_ slots stay raw while Derived's pointer field is protected:
// PFP: @g_san_op = {{.*}}global { ptr, ptr, ptr } { ptr @san_resume, ptr @san_destroy, ptr ptrauth (ptr @g_san_int, i32 2, i64 {{[0-9]+}}, ptr null, ptr @__pfp_ds__ZTS5SanOp.user_ptr) }
// CHECK: @g_san_op =
constinit SanOp g_san_op(&g_san_int);

// FUNCSAN: define {{.*}}void @san_resume(ptr {{.*}} !func_sanitize !{{[0-9]+}}
// KCFI: define {{.*}}void @san_resume(ptr {{.*}} !kcfi_type !{{[0-9]+}}
// CFI-ICALL: define hidden void @san_resume(ptr {{.*}} !type !{{[0-9]+}}
// ASAN: define {{.*}}void @san_resume(ptr {{.*}} #[[ATTR:[0-9]+]]
// HWASAN: define {{.*}}void @san_resume(ptr {{.*}} #[[ATTR:[0-9]+]]
// MSAN: define {{.*}}void @san_resume(ptr {{.*}} #[[ATTR:[0-9]+]]
// TSAN: define {{.*}}void @san_resume(ptr {{.*}} #[[ATTR:[0-9]+]]
// UBSAN: define {{.*}}void @san_resume(ptr {{.*}}
void san_resume(std::frame_cb *p) {
  auto *self = static_cast<SanOp *>(p);
  san_sink(*self->user_ptr);
}

void san_destroy(std::frame_cb *p) noexcept {
  auto *self = static_cast<SanOp *>(p);
  san_sink(-*self->user_ptr);
}

// PFP-LABEL: define {{.*}}ptr @read_san_user_ptr(
// PFP: call ptr @llvm.protected.field.ptr.p0(
int *read_san_user_ptr(SanOp *op) {
  return op->user_ptr;
}

// CHECK-LABEL: define {{.*}}void @drive_san_cb(
// FUNCSAN-NOT: __ubsan_handle_function_type_mismatch
// KCFI-NOT: "kcfi"
// CFI-ICALL-NOT: @llvm.type.test
// CHECK: ret void
void drive_san_cb(std::coroutine_handle<> external_h, int *ptr) {
  external_h.resume();
  SanOp local(ptr);
  std::coroutine_handle<> h = local.handle();
  h.resume();
  h.destroy();
}

// PFP-LABEL: define linkonce_odr void @_ZNSt8frame_cbC2IXadL_Z10san_resumeEEXadL_Z11san_destroyEEEESt15frame_cb_targetIXT_EXT0_EE(
// PFP-NOT: @llvm.protected.field.ptr
// PFP: store ptr @san_resume, ptr
// PFP-NOT: @llvm.protected.field.ptr
// PFP: store ptr @san_destroy, ptr
// PFP-NOT: @llvm.protected.field.ptr
// PFP: ret void

} // extern "C"

// ASAN: attributes #[[ATTR]] = {{.*}}sanitize_address
// HWASAN: attributes #[[ATTR]] = {{.*}}sanitize_hwaddress
// MSAN: attributes #[[ATTR]] = {{.*}}sanitize_memory
// TSAN: attributes #[[ATTR]] = {{.*}}sanitize_thread
