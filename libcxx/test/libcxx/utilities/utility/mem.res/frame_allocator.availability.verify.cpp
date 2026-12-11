//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

// UNSUPPORTED: c++03, c++11, c++14
// REQUIRES: availability-frame-allocator-missing

// Test the availability markup on P4506 std::pmr coroutine frame allocator components.

#include <memory_resource>

void f(std::pmr::memory_resource* mr) {
  (void)std::pmr::get_current_frame_allocator();           // expected-error {{is unavailable}}
  std::pmr::set_current_frame_allocator(mr);               // expected-error {{is unavailable}}
  [[maybe_unused]] std::pmr::frame_allocator_guard g1;     // expected-error {{is unavailable}}
  [[maybe_unused]] std::pmr::frame_allocator_guard g2(mr); // expected-error {{is unavailable}}
}
