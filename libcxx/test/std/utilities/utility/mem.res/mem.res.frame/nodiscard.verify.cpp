//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

// UNSUPPORTED: c++03, c++11, c++14
// UNSUPPORTED: availability-pmr-missing
// UNSUPPORTED: availability-frame-allocator-missing

// Check [[nodiscard]] diagnostics on P4506 coroutine frame allocator components.

// [[nodiscard]] memory_resource* get_current_frame_allocator() noexcept;
// class [[nodiscard]] frame_allocator_guard;
// [[nodiscard]] frame_allocator_guard::frame_allocator_guard() noexcept;
// [[nodiscard]] explicit frame_allocator_guard::frame_allocator_guard(memory_resource*) noexcept;

#include <memory_resource>

std::pmr::frame_allocator_guard make_frame_guard(std::pmr::memory_resource* r) noexcept {
  return std::pmr::frame_allocator_guard(r);
}

void test(std::pmr::memory_resource* res) {
  std::pmr::get_current_frame_allocator(); // expected-warning {{ignoring return value of function}}
  std::pmr::frame_allocator_guard{res};    // expected-warning {{ignoring temporary}}
  std::pmr::frame_allocator_guard{};       // expected-warning {{ignoring temporary}}
  make_frame_guard(res);                   // expected-warning {{ignoring return value of type 'frame_allocator_guard'}}
}
