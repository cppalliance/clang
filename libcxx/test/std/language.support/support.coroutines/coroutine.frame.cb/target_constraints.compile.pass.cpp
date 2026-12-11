//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

// UNSUPPORTED: c++03, c++11, c++14, c++17

// <coroutine>
// template <void (*Resume)(frame_cb*), void (*Destroy)(frame_cb*) noexcept>
//   requires /* Resume and Destroy are non-null */
// struct frame_cb_target {};

#include <coroutine>
#include <type_traits>

#include "test_macros.h"

void free_resume(std::frame_cb*) {}
void free_resume_noexcept(std::frame_cb*) noexcept {}
void free_destroy(std::frame_cb*) noexcept {}
void non_noexcept_destroy(std::frame_cb*) {}

namespace {
void internal_resume(std::frame_cb*) {}
void internal_destroy(std::frame_cb*) noexcept {}
} // namespace

struct MemberCallbacks {
  static void on_resume(std::frame_cb*) {}
  static void on_destroy(std::frame_cb*) noexcept {}
};

template <class Tag>
struct TemplateCallbacks {
  static void on_resume(std::frame_cb*) {}
  static void on_destroy(std::frame_cb*) noexcept {}
};

template <void (*Resume)(std::frame_cb*), void (*Destroy)(std::frame_cb*) noexcept>
concept ValidTarget = requires { typename std::frame_cb_target<Resume, Destroy>; };

template <auto Resume, auto Destroy>
concept ValidAutoTarget = requires { typename std::frame_cb_target<Resume, Destroy>; };

// Valid combinations
static_assert(ValidTarget<&free_resume, &free_destroy>);
static_assert(ValidTarget<&free_resume_noexcept, &free_destroy>);
static_assert(ValidTarget<&internal_resume, &internal_destroy>);
static_assert(ValidTarget<&MemberCallbacks::on_resume, &MemberCallbacks::on_destroy>);
static_assert(ValidTarget<&TemplateCallbacks<int>::on_resume, &TemplateCallbacks<int>::on_destroy>);
static_assert(ValidTarget<[](std::frame_cb*) {}, [](std::frame_cb*) noexcept {}>);

#if TEST_STD_VER >= 23
struct ExplicitObjCallbacks {
  void on_resume(this std::frame_cb*) {}
  void on_destroy(this std::frame_cb*) noexcept {}
};
static_assert(ValidTarget<&ExplicitObjCallbacks::on_resume, &ExplicitObjCallbacks::on_destroy>);
#endif

// Null function pointers are rejected by constraints
constexpr void (*kNullResume)(std::frame_cb*)                  = nullptr;
constexpr void (*kNullNoexceptResume)(std::frame_cb*) noexcept = nullptr;
constexpr void (*kNullDestroy)(std::frame_cb*) noexcept        = nullptr;

static_assert(!ValidTarget<nullptr, &free_destroy>);
static_assert(!ValidTarget<&free_resume, nullptr>);
static_assert(!ValidTarget<nullptr, nullptr>);
static_assert(!ValidTarget<kNullResume, &free_destroy>);
static_assert(!ValidTarget<kNullNoexceptResume, &free_destroy>);
static_assert(!ValidTarget<&free_resume, kNullDestroy>);
static_assert(!ValidTarget<kNullResume, kNullDestroy>);

// Non-noexcept Destroy and mismatched signatures are rejected
struct DerivedCb : std::frame_cb {
  using std::frame_cb::frame_cb;
};
int wrong_return(std::frame_cb*) { return 0; }
void wrong_param(int*) {}
void wrong_const_param(const std::frame_cb*) noexcept {}
void wrong_derived_param(DerivedCb*) noexcept {}
void wrong_arity() {}

static_assert(!ValidAutoTarget<&free_resume, &non_noexcept_destroy>);
static_assert(!ValidAutoTarget<&wrong_return, &free_destroy>);
static_assert(!ValidAutoTarget<&wrong_param, &free_destroy>);
static_assert(!ValidAutoTarget<&wrong_const_param, &free_destroy>);
static_assert(!ValidAutoTarget<&wrong_derived_param, &free_destroy>);
static_assert(!ValidAutoTarget<&wrong_arity, &free_destroy>);
static_assert(!ValidAutoTarget<&free_resume, &wrong_param>);
static_assert(!ValidAutoTarget<&free_resume, &wrong_const_param>);
static_assert(!ValidAutoTarget<&free_resume, &wrong_derived_param>);
static_assert(!ValidAutoTarget<&free_resume, &wrong_arity>);
