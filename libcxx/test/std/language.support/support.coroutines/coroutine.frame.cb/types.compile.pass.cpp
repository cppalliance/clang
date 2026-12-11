//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

// UNSUPPORTED: c++03, c++11, c++14, c++17

// <coroutine>
// class frame_cb;
// template <void (*Resume)(frame_cb*), void (*Destroy)(frame_cb*) noexcept>
//   requires ...
// struct frame_cb_target {};

#include <coroutine>
#include <type_traits>
#include <utility>

#include "test_macros.h"

void sample_resume(std::frame_cb*) {}
void sample_destroy(std::frame_cb*) noexcept {}

using SampleTarget = std::frame_cb_target<&sample_resume, &sample_destroy>;

// frame_cb_target properties
static_assert(std::is_empty_v<SampleTarget>);
static_assert(std::is_trivially_default_constructible_v<SampleTarget>);
static_assert(std::is_standard_layout_v<SampleTarget>);
static_assert(std::is_nothrow_default_constructible_v<SampleTarget>);
static_assert(std::is_trivially_copyable_v<SampleTarget>);

// frame_cb layout and special member invariants (P4126R2 §2.3)
LIBCPP_STATIC_ASSERT(sizeof(std::frame_cb) == 2 * sizeof(void*));
LIBCPP_STATIC_ASSERT(alignof(std::frame_cb) == alignof(void*));
LIBCPP_STATIC_ASSERT(std::is_standard_layout_v<std::frame_cb>);
static_assert(!std::is_polymorphic_v<std::frame_cb>);

static_assert(!std::is_default_constructible_v<std::frame_cb>);
static_assert(!std::is_copy_constructible_v<std::frame_cb>);
static_assert(!std::is_copy_assignable_v<std::frame_cb>);
static_assert(!std::is_move_constructible_v<std::frame_cb>);
static_assert(!std::is_move_assignable_v<std::frame_cb>);

// Protected destructor: standalone frame_cb cannot be directly instantiated or destroyed
static_assert(!std::is_destructible_v<std::frame_cb>);
static_assert(!std::is_constructible_v<std::frame_cb, SampleTarget>);
static_assert(!std::is_convertible_v<SampleTarget, std::frame_cb>);

// Inheriting the constructor into a concrete derived class preserves explicit + noexcept
struct InheritedCtorDerived : std::frame_cb {
  using std::frame_cb::frame_cb;
};
static_assert(std::is_constructible_v<InheritedCtorDerived, SampleTarget>);
static_assert(std::is_nothrow_constructible_v<InheritedCtorDerived, SampleTarget>);
static_assert(!std::is_convertible_v<SampleTarget, InheritedCtorDerived>);

// Derived type properties
struct DerivedTrivial : std::frame_cb {
  int payload = 0;
  constexpr DerivedTrivial() noexcept : std::frame_cb(SampleTarget{}) {}
};

static_assert(std::is_destructible_v<DerivedTrivial>);
static_assert(std::is_nothrow_destructible_v<DerivedTrivial>);
static_assert(std::is_trivially_destructible_v<DerivedTrivial>);
static_assert(!std::is_copy_constructible_v<DerivedTrivial>);
static_assert(!std::is_copy_assignable_v<DerivedTrivial>);
static_assert(!std::is_move_constructible_v<DerivedTrivial>);
static_assert(!std::is_move_assignable_v<DerivedTrivial>);

// handle() signature and const-qualification
template <class T>
concept HasHandle = requires(T& x) { x.handle(); };

static_assert(HasHandle<std::frame_cb>);
static_assert(!HasHandle<const std::frame_cb>);
static_assert(HasHandle<DerivedTrivial>);
static_assert(!HasHandle<const DerivedTrivial>);

ASSERT_SAME_TYPE(decltype(std::declval<std::frame_cb&>().handle()), std::coroutine_handle<>);
ASSERT_NOEXCEPT(std::declval<std::frame_cb&>().handle());

// noop_coroutine_handle does not provide from_address (P4126R2 §2.3)
template <class H>
concept HasFromAddress = requires(void* p) { H::from_address(p); };

static_assert(HasFromAddress<std::coroutine_handle<>>);
static_assert(!HasFromAddress<std::noop_coroutine_handle>);
