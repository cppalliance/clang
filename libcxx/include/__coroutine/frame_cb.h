//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

#ifndef _LIBCPP___COROUTINE_FRAME_CB_H
#define _LIBCPP___COROUTINE_FRAME_CB_H

#include <__config>
#include <__coroutine/coroutine_handle.h>

#if !defined(_LIBCPP_HAS_NO_PRAGMA_SYSTEM_HEADER)
#  pragma GCC system_header
#endif

#if _LIBCPP_STD_VER >= 20

_LIBCPP_BEGIN_NAMESPACE_STD

// [coroutine.frame.cb]
class frame_cb;

template <void (*_Fn)(frame_cb*)>
inline constexpr bool __is_nonnull_frame_cb_resume_v = true;

template <>
inline constexpr bool __is_nonnull_frame_cb_resume_v<nullptr> = false;

template <void (*_Fn)(frame_cb*) noexcept>
inline constexpr bool __is_nonnull_frame_cb_destroy_v = true;

template <>
inline constexpr bool __is_nonnull_frame_cb_destroy_v<nullptr> = false;

template <void (*_Resume)(frame_cb*), void (*_Destroy)(frame_cb*) noexcept>
  requires(__is_nonnull_frame_cb_resume_v<_Resume> && __is_nonnull_frame_cb_destroy_v<_Destroy>)
struct _LIBCPP_NO_SPECIALIZATIONS frame_cb_target {};

class frame_cb {
#  if __has_builtin(__builtin_coro_fn_ptr)
  _LIBCPP_DISABLE_POINTER_FIELD_PROTECTION void* __resume_;
  _LIBCPP_DISABLE_POINTER_FIELD_PROTECTION void* __destroy_;

#    if defined(__i386__) || defined(_M_IX86) || defined(__x86_64__) || defined(_M_X64)
#      if defined(_MSC_VER)
  template <void (*_Fn)(frame_cb*)>
  _LIBCPP_HIDE_FROM_ABI static void __cdecl __cdecl_resume_thunk(frame_cb* __p) {
    _Fn(__p);
  }
  template <void (*_Fn)(frame_cb*) noexcept>
  _LIBCPP_HIDE_FROM_ABI static void __cdecl __cdecl_destroy_thunk(frame_cb* __p) noexcept {
    _Fn(__p);
  }
#      elif defined(__i386__)
  template <void (*_Fn)(frame_cb*)>
  _LIBCPP_HIDE_FROM_ABI static void __attribute__((__cdecl__, __regparm__(0))) __cdecl_resume_thunk(frame_cb* __p) {
    _Fn(__p);
  }
  template <void (*_Fn)(frame_cb*) noexcept>
  _LIBCPP_HIDE_FROM_ABI static void __attribute__((__cdecl__, __regparm__(0)))
  __cdecl_destroy_thunk(frame_cb* __p) noexcept {
    _Fn(__p);
  }
#      else
  template <void (*_Fn)(frame_cb*)>
  _LIBCPP_HIDE_FROM_ABI static void __attribute__((__cdecl__)) __cdecl_resume_thunk(frame_cb* __p) {
    _Fn(__p);
  }
  template <void (*_Fn)(frame_cb*) noexcept>
  _LIBCPP_HIDE_FROM_ABI static void __attribute__((__cdecl__)) __cdecl_destroy_thunk(frame_cb* __p) noexcept {
    _Fn(__p);
  }
#      endif

  template <void (*_Fn)(frame_cb*)>
  _LIBCPP_HIDE_FROM_ABI static constexpr void* __to_resume_slot() noexcept {
#      if defined(__i386__) && !defined(_MSC_VER)
    return __builtin_coro_fn_ptr(&__cdecl_resume_thunk<_Fn>);
#      else
    if constexpr (requires { __builtin_coro_fn_ptr(_Fn); })
      return __builtin_coro_fn_ptr(_Fn);
    else
      return __builtin_coro_fn_ptr(&__cdecl_resume_thunk<_Fn>);
#      endif
  }

  template <void (*_Fn)(frame_cb*) noexcept>
  _LIBCPP_HIDE_FROM_ABI static constexpr void* __to_destroy_slot() noexcept {
#      if defined(__i386__) && !defined(_MSC_VER)
    return __builtin_coro_fn_ptr(&__cdecl_destroy_thunk<_Fn>);
#      else
    if constexpr (requires { __builtin_coro_fn_ptr(_Fn); })
      return __builtin_coro_fn_ptr(_Fn);
    else
      return __builtin_coro_fn_ptr(&__cdecl_destroy_thunk<_Fn>);
#      endif
  }
#    endif
#  elif defined(__PTRAUTH__) || __has_feature(ptrauth_calls)
#    error "std::frame_cb requires __builtin_coro_fn_ptr when pointer authentication is enabled"
#  elif defined(_LIBCPP_COMPILER_CLANG_BASED) &&                                                                       \
      ((defined(_LIBCPP_CLANG_VER) && _LIBCPP_CLANG_VER < 2300) || defined(_LIBCPP_APPLE_CLANG_VER)) &&                \
      (defined(__i386__) || defined(_M_IX86))
  using _CoroFn _LIBCPP_NODEBUG = void(__attribute__((__fastcall__)) *)(frame_cb*);
  template <void (*_Fn)(frame_cb*)>
  _LIBCPP_HIDE_FROM_ABI static void __attribute__((__fastcall__)) __resume_thunk(frame_cb* __p) {
    _Fn(__p);
  }
  template <void (*_Fn)(frame_cb*) noexcept>
  _LIBCPP_HIDE_FROM_ABI static void __attribute__((__fastcall__)) __destroy_thunk(frame_cb* __p) noexcept {
    _Fn(__p);
  }
  _LIBCPP_DISABLE_POINTER_FIELD_PROTECTION _CoroFn __resume_;
  _LIBCPP_DISABLE_POINTER_FIELD_PROTECTION _CoroFn __destroy_;
#  elif defined(__i386__) || defined(_M_IX86) || defined(__x86_64__) || defined(_M_X64)
#    if defined(_MSC_VER)
  using _ResumeFn _LIBCPP_NODEBUG  = void(__cdecl*)(frame_cb*);
  using _DestroyFn _LIBCPP_NODEBUG = void(__cdecl*)(frame_cb*) noexcept;
  template <void (*_Fn)(frame_cb*)>
  _LIBCPP_HIDE_FROM_ABI static void __cdecl __cdecl_resume_thunk(frame_cb* __p) {
    _Fn(__p);
  }
  template <void (*_Fn)(frame_cb*) noexcept>
  _LIBCPP_HIDE_FROM_ABI static void __cdecl __cdecl_destroy_thunk(frame_cb* __p) noexcept {
    _Fn(__p);
  }
#    elif defined(__i386__)
  using _ResumeFn _LIBCPP_NODEBUG  = void(__attribute__((__cdecl__, __regparm__(0))) *)(frame_cb*);
  using _DestroyFn _LIBCPP_NODEBUG = void(__attribute__((__cdecl__, __regparm__(0))) *)(frame_cb*) noexcept;
  template <void (*_Fn)(frame_cb*)>
  _LIBCPP_HIDE_FROM_ABI static void __attribute__((__cdecl__, __regparm__(0))) __cdecl_resume_thunk(frame_cb* __p) {
    _Fn(__p);
  }
  template <void (*_Fn)(frame_cb*) noexcept>
  _LIBCPP_HIDE_FROM_ABI static void __attribute__((__cdecl__, __regparm__(0)))
  __cdecl_destroy_thunk(frame_cb* __p) noexcept {
    _Fn(__p);
  }
#    else
  using _ResumeFn _LIBCPP_NODEBUG  = void(__attribute__((__cdecl__)) *)(frame_cb*);
  using _DestroyFn _LIBCPP_NODEBUG = void(__attribute__((__cdecl__)) *)(frame_cb*) noexcept;
  template <void (*_Fn)(frame_cb*)>
  _LIBCPP_HIDE_FROM_ABI static void __attribute__((__cdecl__)) __cdecl_resume_thunk(frame_cb* __p) {
    _Fn(__p);
  }
  template <void (*_Fn)(frame_cb*) noexcept>
  _LIBCPP_HIDE_FROM_ABI static void __attribute__((__cdecl__)) __cdecl_destroy_thunk(frame_cb* __p) noexcept {
    _Fn(__p);
  }
#    endif
  template <void (*_Fn)(frame_cb*)>
  _LIBCPP_HIDE_FROM_ABI static constexpr _ResumeFn __to_fallback_resume() noexcept {
#    if defined(__i386__) && !defined(_MSC_VER)
    return &__cdecl_resume_thunk<_Fn>;
#    else
    if constexpr (__is_same(decltype(_Fn), _ResumeFn))
      return _Fn;
    else
      return &__cdecl_resume_thunk<_Fn>;
#    endif
  }
  template <void (*_Fn)(frame_cb*) noexcept>
  _LIBCPP_HIDE_FROM_ABI static constexpr _DestroyFn __to_fallback_destroy() noexcept {
#    if defined(__i386__) && !defined(_MSC_VER)
    return &__cdecl_destroy_thunk<_Fn>;
#    else
    if constexpr (__is_same(decltype(_Fn), _DestroyFn))
      return _Fn;
    else
      return &__cdecl_destroy_thunk<_Fn>;
#    endif
  }
  _LIBCPP_DISABLE_POINTER_FIELD_PROTECTION _ResumeFn __resume_;
  _LIBCPP_DISABLE_POINTER_FIELD_PROTECTION _DestroyFn __destroy_;
#  else
  using _ResumeFn _LIBCPP_NODEBUG  = void (*)(frame_cb*);
  using _DestroyFn _LIBCPP_NODEBUG = void (*)(frame_cb*) noexcept;
  _LIBCPP_DISABLE_POINTER_FIELD_PROTECTION _ResumeFn __resume_;
  _LIBCPP_DISABLE_POINTER_FIELD_PROTECTION _DestroyFn __destroy_;
#  endif

protected:
  _LIBCPP_HIDE_FROM_ABI ~frame_cb() = default;

public:
  template <void (*_Resume)(frame_cb*), void (*_Destroy)(frame_cb*) noexcept>
  _LIBCPP_HIDE_FROM_ABI explicit constexpr frame_cb(frame_cb_target<_Resume, _Destroy>) noexcept
#  if __has_builtin(__builtin_coro_fn_ptr)
#    if defined(__i386__) || defined(_M_IX86) || defined(__x86_64__) || defined(_M_X64)
      : __resume_(__to_resume_slot<_Resume>()),
        __destroy_(__to_destroy_slot<_Destroy>())
#    else
      : __resume_(__builtin_coro_fn_ptr(_Resume)),
        __destroy_(__builtin_coro_fn_ptr(_Destroy))
#    endif
#  elif defined(_LIBCPP_COMPILER_CLANG_BASED) &&                                                                       \
      ((defined(_LIBCPP_CLANG_VER) && _LIBCPP_CLANG_VER < 2300) || defined(_LIBCPP_APPLE_CLANG_VER)) &&                \
      (defined(__i386__) || defined(_M_IX86))
      : __resume_(&__resume_thunk<_Resume>),
        __destroy_(&__destroy_thunk<_Destroy>)
#  elif defined(__i386__) || defined(_M_IX86) || defined(__x86_64__) || defined(_M_X64)
      : __resume_(__to_fallback_resume<_Resume>()),
        __destroy_(__to_fallback_destroy<_Destroy>())
#  else
      : __resume_(_Resume),
        __destroy_(_Destroy)
#  endif
  {
    (void)__resume_;
    (void)__destroy_;
  }

  frame_cb(const frame_cb&)            = delete;
  frame_cb& operator=(const frame_cb&) = delete;

  [[nodiscard]] _LIBCPP_HIDE_FROM_ABI coroutine_handle<> handle() noexcept {
#  if __has_builtin(__builtin_coro_fn_ptr)
    return coroutine_handle<>::from_address(this);
#  elif defined(_LIBCPP_COMPILER_CLANG_BASED)
    void* __p = this;
    __asm__("" : "+r"(__p));
    return coroutine_handle<>::from_address(__p);
#  else
    return coroutine_handle<>::from_address(this);
#  endif
  }
};

_LIBCPP_END_NAMESPACE_STD

#endif // _LIBCPP_STD_VER >= 20

#endif // _LIBCPP___COROUTINE_FRAME_CB_H
