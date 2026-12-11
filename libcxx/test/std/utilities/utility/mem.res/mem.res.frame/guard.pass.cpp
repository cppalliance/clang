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

// class [[nodiscard]] frame_allocator_guard;

#include <cassert>
#include <cstddef>
#include <memory_resource>

#include "operator_hijacker.h"
#include "test_macros.h"

namespace adl_trap {

struct HijackerResource final : std::pmr::memory_resource, operator_hijacker {
  void* do_allocate(std::size_t bytes, std::size_t align) override {
    return std::pmr::new_delete_resource()->allocate(bytes, align);
  }
  void do_deallocate(void* p, std::size_t bytes, std::size_t align) override {
    std::pmr::new_delete_resource()->deallocate(p, bytes, align);
  }
  bool do_is_equal(const std::pmr::memory_resource& other) const noexcept override { return this == &other; }
};

void set_current_frame_allocator(HijackerResource*) = delete;
void get_current_frame_allocator()                  = delete;

} // namespace adl_trap

namespace {

struct DummyResource final : std::pmr::memory_resource {
  void* do_allocate(std::size_t bytes, std::size_t align) override {
    return std::pmr::new_delete_resource()->allocate(bytes, align);
  }
  void do_deallocate(void* p, std::size_t bytes, std::size_t align) override {
    std::pmr::new_delete_resource()->deallocate(p, bytes, align);
  }
  bool do_is_equal(const std::pmr::memory_resource& other) const noexcept override { return this == &other; }
};

std::pmr::frame_allocator_guard make_guard_by_prvalue(std::pmr::memory_resource* mr) noexcept {
  return std::pmr::frame_allocator_guard(mr);
}

void test_nested_scoping_and_same_allocator_arming() {
  DummyResource r1, r2, r3;
  assert(std::pmr::get_current_frame_allocator() == nullptr);

  // Guard with nullptr when slot is already nullptr must still arm restoration for inner writes
  {
    std::pmr::frame_allocator_guard null_guard(nullptr);
    assert(std::pmr::get_current_frame_allocator() == nullptr);
    std::pmr::set_current_frame_allocator(&r1);
    assert(std::pmr::get_current_frame_allocator() == &r1);
  }
  assert(std::pmr::get_current_frame_allocator() == nullptr);

  // Nested guards and explicit nullptr clearing
  {
    std::pmr::frame_allocator_guard g1(&r1);
    assert(std::pmr::get_current_frame_allocator() == &r1);

    {
      std::pmr::frame_allocator_guard g2(&r2);
      assert(std::pmr::get_current_frame_allocator() == &r2);

      {
        std::pmr::frame_allocator_guard g3(nullptr);
        assert(std::pmr::get_current_frame_allocator() == nullptr);
      }
      assert(std::pmr::get_current_frame_allocator() == &r2);
    }
    assert(std::pmr::get_current_frame_allocator() == &r1);

    // Same-allocator guard (prev_ == mr) skips write on entry but still restores inner mutations
    {
      std::pmr::frame_allocator_guard same(&r1);
      assert(std::pmr::get_current_frame_allocator() == &r1);
      std::pmr::set_current_frame_allocator(&r3);
      assert(std::pmr::get_current_frame_allocator() == &r3);
    }
    assert(std::pmr::get_current_frame_allocator() == &r1);
  }
  assert(std::pmr::get_current_frame_allocator() == nullptr);
}

void test_default_guard_and_idempotent_restore() {
  DummyResource r1, r2, r3;

  // Default guard when slot is nullptr
  {
    std::pmr::frame_allocator_guard save;
    assert(std::pmr::get_current_frame_allocator() == nullptr);
    std::pmr::set_current_frame_allocator(&r1);
    assert(std::pmr::get_current_frame_allocator() == &r1);
  }
  assert(std::pmr::get_current_frame_allocator() == nullptr);

  // Default guard when slot is non-null, plus explicit restore() idempotence
  {
    std::pmr::frame_allocator_guard outer(&r1);
    assert(std::pmr::get_current_frame_allocator() == &r1);

    {
      std::pmr::frame_allocator_guard save{};
      assert(std::pmr::get_current_frame_allocator() == &r1);
      std::pmr::set_current_frame_allocator(&r2);
      assert(std::pmr::get_current_frame_allocator() == &r2);
    }
    assert(std::pmr::get_current_frame_allocator() == &r1);

    // Explicit restore() restores once and disarms both subsequent restore() and destructor
    {
      std::pmr::frame_allocator_guard inner(&r2);
      assert(std::pmr::get_current_frame_allocator() == &r2);
      inner.restore();
      assert(std::pmr::get_current_frame_allocator() == &r1);

      std::pmr::set_current_frame_allocator(&r3);
      inner.restore();
      assert(std::pmr::get_current_frame_allocator() == &r3);
    }
    assert(std::pmr::get_current_frame_allocator() == &r3);
  }
  assert(std::pmr::get_current_frame_allocator() == nullptr);

  // Guaranteed C++17 prvalue elision from factory function
  {
    auto g = make_guard_by_prvalue(&r2);
    assert(std::pmr::get_current_frame_allocator() == &r2);
    g.restore();
    assert(std::pmr::get_current_frame_allocator() == nullptr);
  }
  assert(std::pmr::get_current_frame_allocator() == nullptr);
}

void test_adl_and_operator_hijacker() {
  adl_trap::HijackerResource hr;
  std::pmr::memory_resource* mr = std::addressof(hr);
  {
    std::pmr::frame_allocator_guard g(mr);
    assert(std::pmr::get_current_frame_allocator() == mr);
    g.restore();
    assert(std::pmr::get_current_frame_allocator() == nullptr);
  }
  assert(std::pmr::get_current_frame_allocator() == nullptr);
}

void test_exception_unwinding() {
#ifndef TEST_HAS_NO_EXCEPTIONS
  DummyResource r1, r2;
  std::pmr::frame_allocator_guard outer(&r1);

  bool caught_inner = false;
  try {
    std::pmr::frame_allocator_guard inner(&r2);
    assert(std::pmr::get_current_frame_allocator() == &r2);
    throw 42;
  } catch (int v) {
    caught_inner = (v == 42);
    assert(std::pmr::get_current_frame_allocator() == &r1);
  }
  assert(caught_inner);

  bool caught_default = false;
  try {
    std::pmr::frame_allocator_guard save;
    std::pmr::set_current_frame_allocator(&r2);
    assert(std::pmr::get_current_frame_allocator() == &r2);
    throw 99;
  } catch (int v) {
    caught_default = (v == 99);
    assert(std::pmr::get_current_frame_allocator() == &r1);
  }
  assert(caught_default);
#endif
}

} // namespace

int main(int, char**) {
  test_nested_scoping_and_same_allocator_arming();
  test_default_guard_and_idempotent_restore();
  test_adl_and_operator_hijacker();
  test_exception_unwinding();
  assert(std::pmr::get_current_frame_allocator() == nullptr);
  return 0;
}
