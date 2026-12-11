//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

// UNSUPPORTED: c++03, c++11, c++14, c++17

// Check that user-specializations are diagnosed
// See [cmp.result]/1

#include <compare>
#include <coroutine>

#if !__has_warning("-Winvalid-specialization")
// expected-no-diagnostics
#else
struct S {};

template <>
struct std::compare_three_way_result<S>; // expected-error {{cannot be specialized}}

void frame_cb_resume(std::frame_cb*) {}
void frame_cb_destroy(std::frame_cb*) noexcept {}

template <>
struct std::frame_cb_target<&frame_cb_resume, &frame_cb_destroy> {}; // expected-error {{cannot be specialized}}

template <void (*Resume)(std::frame_cb*)>
struct std::frame_cb_target<Resume, &frame_cb_destroy> {}; // expected-error {{cannot be specialized}}
#endif
