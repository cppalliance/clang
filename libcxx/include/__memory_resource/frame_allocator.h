// -*- C++ -*-
//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

#ifndef _LIBCPP___MEMORY_RESOURCE_FRAME_ALLOCATOR_H
#define _LIBCPP___MEMORY_RESOURCE_FRAME_ALLOCATOR_H

#include <__config>
#include <__memory_resource/memory_resource.h>

#if !defined(_LIBCPP_HAS_NO_PRAGMA_SYSTEM_HEADER)
#  pragma GCC system_header
#endif

#if _LIBCPP_STD_VER >= 17

_LIBCPP_BEGIN_NAMESPACE_STD
_LIBCPP_BEGIN_EXPLICIT_ABI_ANNOTATIONS

namespace pmr {

// P4506R0 coroutine frame allocator customization

_LIBCPP_AVAILABILITY_FRAME_ALLOCATOR _LIBCPP_EXPORTED_FROM_ABI memory_resource*
__get_current_frame_allocator() noexcept;

_LIBCPP_AVAILABILITY_FRAME_ALLOCATOR _LIBCPP_EXPORTED_FROM_ABI void
__set_current_frame_allocator(memory_resource* __mr) noexcept;

[[nodiscard]] inline _LIBCPP_AVAILABILITY_FRAME_ALLOCATOR _LIBCPP_HIDE_FROM_ABI memory_resource*
get_current_frame_allocator() noexcept {
  return std::pmr::__get_current_frame_allocator();
}

inline _LIBCPP_AVAILABILITY_FRAME_ALLOCATOR _LIBCPP_HIDE_FROM_ABI void
set_current_frame_allocator(memory_resource* __mr) noexcept {
  std::pmr::__set_current_frame_allocator(__mr);
}

class [[nodiscard]] _LIBCPP_AVAILABILITY_FRAME_ALLOCATOR frame_allocator_guard {
  memory_resource* __prev_;
  bool __active_ = true;

public:
  [[nodiscard]] _LIBCPP_HIDE_FROM_ABI frame_allocator_guard() noexcept
      : __prev_(std::pmr::get_current_frame_allocator()) {}

  [[nodiscard]] _LIBCPP_HIDE_FROM_ABI explicit frame_allocator_guard(memory_resource* __mr) noexcept
      : __prev_(std::pmr::get_current_frame_allocator()) {
    if (__prev_ != __mr)
      std::pmr::set_current_frame_allocator(__mr);
  }

  _LIBCPP_HIDE_FROM_ABI void restore() noexcept {
    if (__active_) {
      __active_ = false;
      std::pmr::set_current_frame_allocator(__prev_);
    }
  }

  _LIBCPP_HIDE_FROM_ABI ~frame_allocator_guard() noexcept { restore(); }

  frame_allocator_guard(const frame_allocator_guard&)            = delete;
  frame_allocator_guard& operator=(const frame_allocator_guard&) = delete;
};

} // namespace pmr

_LIBCPP_END_EXPLICIT_ABI_ANNOTATIONS
_LIBCPP_END_NAMESPACE_STD

#endif // _LIBCPP_STD_VER >= 17

#endif // _LIBCPP___MEMORY_RESOURCE_FRAME_ALLOCATOR_H
