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

// <memory_resource>

// [[nodiscard]] memory_resource* get_current_frame_allocator() noexcept;
// void set_current_frame_allocator(memory_resource* mr) noexcept;
// class [[nodiscard]] frame_allocator_guard;

#include <cstddef>
#include <memory_resource>
#include <type_traits>
#include <utility>
#include <version>

#include "test_macros.h"

#ifdef __cpp_lib_frame_allocator
#  error "__cpp_lib_frame_allocator must not be defined before standardization"
#endif

// Value-only accessor signatures and noexcept guarantees
static_assert(std::is_same_v<decltype(std::pmr::get_current_frame_allocator()), std::pmr::memory_resource*>);
static_assert(std::is_same_v<decltype(std::pmr::set_current_frame_allocator(nullptr)), void>);
static_assert(noexcept(std::pmr::get_current_frame_allocator()));
static_assert(noexcept(std::pmr::set_current_frame_allocator(nullptr)));

#ifdef _LIBCPP_VERSION
using GetFn                             = std::pmr::memory_resource* (*)() noexcept;
using SetFn                             = void (*)(std::pmr::memory_resource*) noexcept;
[[maybe_unused]] constexpr GetFn get_fn = &std::pmr::get_current_frame_allocator;
[[maybe_unused]] constexpr SetFn set_fn = &std::pmr::set_current_frame_allocator;
#endif

// frame_allocator_guard type traits, explicit constructor, and non-copyable/non-movable invariants
using Guard = std::pmr::frame_allocator_guard;

LIBCPP_STATIC_ASSERT(std::is_standard_layout_v<Guard>);
LIBCPP_STATIC_ASSERT(sizeof(Guard) == sizeof(void*) + alignof(void*));
LIBCPP_STATIC_ASSERT(alignof(Guard) == alignof(void*));

static_assert(std::is_nothrow_default_constructible_v<Guard>);
static_assert(std::is_nothrow_constructible_v<Guard, std::pmr::memory_resource*>);
static_assert(!std::is_convertible_v<std::pmr::memory_resource*, Guard>);
static_assert(std::is_nothrow_destructible_v<Guard>);
static_assert(!std::is_trivially_destructible_v<Guard>);

static_assert(!std::is_copy_constructible_v<Guard>);
static_assert(!std::is_copy_assignable_v<Guard>);
static_assert(!std::is_move_constructible_v<Guard>);
static_assert(!std::is_move_assignable_v<Guard>);

static_assert(std::is_same_v<decltype(std::declval<Guard&>().restore()), void>);
static_assert(noexcept(std::declval<Guard&>().restore()));

// restore() is non-const
template <class T, class = void>
struct has_restore : std::false_type {};

template <class T>
struct has_restore<T, std::void_t<decltype(std::declval<T>().restore())>> : std::true_type {};

static_assert(has_restore<Guard&>::value);
static_assert(has_restore<Guard&&>::value);
static_assert(!has_restore<const Guard&>::value);
static_assert(!has_restore<const Guard&&>::value);

// set_current_frame_allocator has no default argument
template <class = void, class... Args>
struct can_call_set_impl : std::false_type {};

template <class... Args>
struct can_call_set_impl<std::void_t<decltype(std::pmr::set_current_frame_allocator(std::declval<Args>()...))>, Args...>
    : std::true_type {};

static_assert(!can_call_set_impl<void>::value);
static_assert(can_call_set_impl<void, std::pmr::memory_resource*>::value);

// Implicit default construction is permitted (not explicit), whereas pointer construction is explicit
template <class T>
void accept_by_value(T);

template <class T, class = void>
struct is_implicitly_default_constructible : std::false_type {};

template <class T>
struct is_implicitly_default_constructible<T, std::void_t<decltype(accept_by_value<T>({}))>> : std::true_type {};

static_assert(is_implicitly_default_constructible<Guard>::value);

template <class T, class Arg, class = void>
struct is_implicitly_constructible_from : std::false_type {};

template <class T, class Arg>
struct is_implicitly_constructible_from<T, Arg, std::void_t<decltype(accept_by_value<T>(std::declval<Arg>()))>>
    : std::true_type {};

static_assert(!is_implicitly_constructible_from<Guard, std::pmr::memory_resource*>::value);

template <class T, class = void>
struct is_copy_list_initializable_from_nullptr : std::false_type {};

template <class T>
struct is_copy_list_initializable_from_nullptr<T, std::void_t<decltype(accept_by_value<T>({nullptr}))>>
    : std::true_type {};

static_assert(!is_copy_list_initializable_from_nullptr<Guard>::value);
