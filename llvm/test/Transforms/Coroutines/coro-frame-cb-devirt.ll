; RUN: split-file %s %t
; RUN: opt -passes=instcombine -S < %t/main.ll | FileCheck %t/main.ll
; RUN: opt -data-layout="e-m:e-p:32:32-i64:64-n32-S128" -passes=instcombine -S < %t/main.ll | FileCheck %t/main.ll --check-prefix=CHECK32
; RUN: opt -data-layout="e-m:e-p:32:64-i64:64-n32-S128" -passes=instcombine -S < %t/main.ll | FileCheck %t/main.ll --check-prefix=CHECK-P32A64
; RUN: opt -data-layout="e-m:e-p:64:64:64:3-i64:64-S128" -passes=instcombine -S < %t/narrow3.ll | FileCheck %t/narrow3.ll --check-prefix=CHECK-NARROW3
; RUN: opt -data-layout="e-m:e-p:64:64:64:4-i64:64-S128" -passes=instcombine -S < %t/narrow4.ll | FileCheck %t/narrow4.ll --check-prefix=CHECK-NARROW4

;--- main.ll

declare ptr @llvm.coro.subfn.addr(ptr nocapture readonly, i8)
declare token @llvm.coro.id(i32, ptr readnone, ptr nocapture readonly, ptr)
declare ptr @llvm.coro.begin(token, ptr writeonly)
declare ptr @llvm.coro.noop()
declare i32 @__gxx_personality_v0(...)

declare void @cb_resume(ptr)
declare void @cb_destroy(ptr) nounwind
declare void @cb_resume_may_throw(ptr)

@g_const_cb = constant { ptr, ptr, i32 } { ptr @cb_resume, ptr @cb_destroy, i32 7 }, align 8
@g_mut_cb = global { ptr, ptr, i32 } { ptr @cb_resume, ptr @cb_destroy, i32 9 }, align 8

; CHECK-LABEL: define void @devirt_stack_alloca_resume(
; CHECK-NOT: @llvm.coro.subfn.addr
; CHECK: call void @cb_resume(ptr nonnull %cb)
; CHECK-NEXT: ret void
;
; CHECK32-LABEL: define void @devirt_stack_alloca_resume(
; CHECK32-NOT: @llvm.coro.subfn.addr
; CHECK32: call void @cb_resume(ptr nonnull %cb)
; CHECK32-NEXT: ret void
define void @devirt_stack_alloca_resume() {
entry:
  %cb = alloca { ptr, ptr, i32 }, align 8
  store ptr @cb_resume, ptr %cb, align 8
  %destroy_slot = getelementptr inbounds nuw { ptr, ptr, i32 }, ptr %cb, i32 0, i32 1
  store ptr @cb_destroy, ptr %destroy_slot, align 8
  %r = call ptr @llvm.coro.subfn.addr(ptr %cb, i8 0)
  call void %r(ptr %cb)
  ret void
}

; CHECK-LABEL: define void @devirt_stack_alloca_destroy(
; CHECK-NOT: @llvm.coro.subfn.addr
; CHECK: call void @cb_destroy(ptr nonnull %cb)
; CHECK-NEXT: ret void
;
; CHECK32-LABEL: define void @devirt_stack_alloca_destroy(
; CHECK32-NOT: @llvm.coro.subfn.addr
; CHECK32: call void @cb_destroy(ptr nonnull %cb)
; CHECK32-NEXT: ret void
define void @devirt_stack_alloca_destroy() {
entry:
  %cb = alloca { ptr, ptr, i32 }, align 8
  store ptr @cb_resume, ptr %cb, align 8
  %destroy_slot = getelementptr inbounds nuw { ptr, ptr, i32 }, ptr %cb, i32 0, i32 1
  store ptr @cb_destroy, ptr %destroy_slot, align 8
  %d = call ptr @llvm.coro.subfn.addr(ptr %cb, i8 1)
  call void %d(ptr %cb)
  ret void
}

; CHECK-LABEL: define void @devirt_multi_inherit_alloca(
; CHECK-NOT: @llvm.coro.subfn.addr
; CHECK: call void @cb_destroy(ptr nonnull %sub)
; CHECK-NEXT: ret void
define void @devirt_multi_inherit_alloca() {
entry:
  %derived = alloca { [2 x ptr], { ptr, ptr }, i32 }, align 8
  %sub = getelementptr inbounds nuw { [2 x ptr], { ptr, ptr }, i32 }, ptr %derived, i32 0, i32 1
  store ptr @cb_resume, ptr %sub, align 8
  %destroy_slot = getelementptr inbounds nuw { ptr, ptr }, ptr %sub, i32 0, i32 1
  store ptr @cb_destroy, ptr %destroy_slot, align 8
  %d = call ptr @llvm.coro.subfn.addr(ptr %sub, i8 1)
  call void %d(ptr %sub)
  ret void
}

; CHECK-LABEL: define void @devirt_constant_global(
; CHECK-NOT: @llvm.coro.subfn.addr
; CHECK: call void @cb_resume(ptr nonnull @g_const_cb)
; CHECK-NEXT: call void @cb_destroy(ptr nonnull @g_const_cb)
; CHECK-NEXT: ret void
;
; CHECK-P32A64-LABEL: define void @devirt_constant_global(
; CHECK-P32A64-NOT: @llvm.coro.subfn.addr
; CHECK-P32A64: call void @cb_resume(ptr nonnull @g_const_cb)
; CHECK-P32A64-NEXT: call void @cb_destroy(ptr nonnull @g_const_cb)
; CHECK-P32A64-NEXT: ret void
define void @devirt_constant_global() {
entry:
  %r = call ptr @llvm.coro.subfn.addr(ptr @g_const_cb, i8 0)
  call void %r(ptr @g_const_cb)
  %d = call ptr @llvm.coro.subfn.addr(ptr @g_const_cb, i8 1)
  call void %d(ptr @g_const_cb)
  ret void
}

; CHECK-LABEL: define void @lower_mutable_global(
; CHECK-NOT: @llvm.coro.subfn.addr
; CHECK: %r = load ptr, ptr @g_mut_cb, align 8
; CHECK-NEXT: call void %r(ptr nonnull @g_mut_cb)
; CHECK-NEXT: %d = load ptr, ptr getelementptr inbounds nuw (i8, ptr @g_mut_cb, i64 8), align 8
; CHECK-NEXT: call void %d(ptr nonnull @g_mut_cb)
;
; CHECK32-LABEL: define void @lower_mutable_global(
; CHECK32-NOT: @llvm.coro.subfn.addr
; CHECK32: %r = load ptr, ptr @g_mut_cb, align 4
; CHECK32-NEXT: call void %r(ptr nonnull @g_mut_cb)
; CHECK32-NEXT: %d = load ptr, ptr getelementptr inbounds nuw (i8, ptr @g_mut_cb, i32 4), align 4
; CHECK32-NEXT: call void %d(ptr nonnull @g_mut_cb)
define void @lower_mutable_global() {
entry:
  %r = call ptr @llvm.coro.subfn.addr(ptr @g_mut_cb, i8 0)
  call void %r(ptr @g_mut_cb)
  %d = call ptr @llvm.coro.subfn.addr(ptr @g_mut_cb, i8 1)
  call void %d(ptr @g_mut_cb)
  ret void
}

; CHECK-LABEL: define void @devirt_invoke_unwind(
; CHECK-NOT: @llvm.coro.subfn.addr
; CHECK: invoke void @cb_resume_may_throw(ptr nonnull %cb)
define void @devirt_invoke_unwind() personality ptr @__gxx_personality_v0 {
entry:
  %cb = alloca { ptr, ptr }, align 8
  store ptr @cb_resume_may_throw, ptr %cb, align 8
  %r = call ptr @llvm.coro.subfn.addr(ptr %cb, i8 0)
  invoke void %r(ptr %cb) to label %cont unwind label %lpad

cont:
  ret void

lpad:
  %lp = landingpad { ptr, i32 } cleanup
  resume { ptr, i32 } %lp
}

; Negative test: presplit coroutines must retain @llvm.coro.subfn.addr for CoroSplit.
; CHECK-LABEL: define void @preserve_in_presplit_coro(
; CHECK: call ptr @llvm.coro.subfn.addr(ptr nonnull %cb, i8 0)
define void @preserve_in_presplit_coro() presplitcoroutine {
entry:
  %cb = alloca { ptr, ptr }, align 8
  store ptr @cb_resume, ptr %cb, align 8
  %r = call ptr @llvm.coro.subfn.addr(ptr %cb, i8 0)
  call void %r(ptr %cb)
  ret void
}

; Negative test: @llvm.coro.begin must retain @llvm.coro.subfn.addr for CoroElide.
; CHECK-LABEL: define void @preserve_coro_begin(
; CHECK: call ptr @llvm.coro.subfn.addr(ptr %frame, i8 0)
; CHECK: call ptr @llvm.coro.subfn.addr(ptr %frame, i8 1)
define void @preserve_coro_begin(ptr %mem) {
entry:
  %id = call token @llvm.coro.id(i32 0, ptr null, ptr null, ptr null)
  %frame = call ptr @llvm.coro.begin(token %id, ptr %mem)
  %r = call ptr @llvm.coro.subfn.addr(ptr %frame, i8 0)
  call void %r(ptr %frame)
  %d = call ptr @llvm.coro.subfn.addr(ptr %frame, i8 1)
  call void %d(ptr %frame)
  ret void
}

; Negative test: @llvm.coro.noop must retain @llvm.coro.subfn.addr for NoopCoroElider.
; CHECK-LABEL: define void @preserve_coro_noop(
; CHECK: call ptr @llvm.coro.subfn.addr(ptr %noop, i8 0)
define void @preserve_coro_noop() {
entry:
  %noop = call ptr @llvm.coro.noop()
  %r = call ptr @llvm.coro.subfn.addr(ptr %noop, i8 0)
  call void %r(ptr %noop)
  ret void
}

; Negative test: CleanupIndex (2) and RestartTrigger (-1) and opaque handle arguments are untouched.
; CHECK-LABEL: define void @preserve_other_indices_and_args(
; CHECK: call ptr @llvm.coro.subfn.addr(ptr nonnull %cb, i8 2)
; CHECK: call ptr @llvm.coro.subfn.addr(ptr nonnull %cb, i8 -1)
; CHECK: call ptr @llvm.coro.subfn.addr(ptr %ext, i8 0)
define void @preserve_other_indices_and_args(ptr %ext) {
entry:
  %cb = alloca { ptr, ptr }, align 8
  store ptr @cb_destroy, ptr %cb, align 8
  %c = call ptr @llvm.coro.subfn.addr(ptr %cb, i8 2)
  call void %c(ptr %cb)
  %t = call ptr @llvm.coro.subfn.addr(ptr %cb, i8 -1)
  call void %t(ptr %cb)
  %e = call ptr @llvm.coro.subfn.addr(ptr %ext, i8 0)
  call void %e(ptr %ext)
  ret void
}

;--- narrow3.ll
declare ptr @llvm.coro.subfn.addr(ptr nocapture readonly, i8)

; CHECK-NARROW3-LABEL: define void @devirt_narrow3(
; CHECK-NARROW3: %r = load ptr, ptr %cb, align 8
; CHECK-NARROW3: call ptr @llvm.coro.subfn.addr(ptr nonnull %cb, i8 1)
define void @devirt_narrow3() {
entry:
  %cb = alloca i32, align 8
  %r = call ptr @llvm.coro.subfn.addr(ptr %cb, i8 0)
  call void %r(ptr %cb)
  %d = call ptr @llvm.coro.subfn.addr(ptr %cb, i8 1)
  call void %d(ptr %cb)
  ret void
}

;--- narrow4.ll
declare ptr @llvm.coro.subfn.addr(ptr nocapture readonly, i8)
declare void @cb_resume(ptr)

@g_narrow4 = constant ptr @cb_resume, align 8

; CHECK-NARROW4-LABEL: define void @devirt_narrow4(
; CHECK-NARROW4: call void @cb_resume(ptr nonnull @g_narrow4)
; CHECK-NARROW4-NEXT: call ptr @llvm.coro.subfn.addr(ptr nonnull @g_narrow4, i8 1)
define void @devirt_narrow4() {
entry:
  %r = call ptr @llvm.coro.subfn.addr(ptr @g_narrow4, i8 0)
  call void %r(ptr @g_narrow4)
  %d = call ptr @llvm.coro.subfn.addr(ptr @g_narrow4, i8 1)
  call void %d(ptr @g_narrow4)
  ret void
}
