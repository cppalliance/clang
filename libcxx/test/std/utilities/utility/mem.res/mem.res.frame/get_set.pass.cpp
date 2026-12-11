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

#include <cassert>
#include <cstddef>
#include <memory_resource>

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

} // namespace

int main(int, char**) {
  DummyResource r1, r2, default_sub;

  // Initial slot value is nullptr ("not specified"), distinct from get_default_resource()
  assert(std::pmr::get_current_frame_allocator() == nullptr);
  assert(std::pmr::get_default_resource() == std::pmr::new_delete_resource());

  // Setting and overwriting custom resources
  std::pmr::set_current_frame_allocator(&r1);
  assert(std::pmr::get_current_frame_allocator() == &r1);

  std::pmr::set_current_frame_allocator(&r2);
  assert(std::pmr::get_current_frame_allocator() == &r2);

  // Standard memory_resource singletons and pools work identically
  std::pmr::set_current_frame_allocator(std::pmr::null_memory_resource());
  assert(std::pmr::get_current_frame_allocator() == std::pmr::null_memory_resource());

  std::pmr::monotonic_buffer_resource mono;
  std::pmr::set_current_frame_allocator(&mono);
  assert(std::pmr::get_current_frame_allocator() == &mono);

  // Independence from get_default_resource() / set_default_resource()
  std::pmr::memory_resource* old_default = std::pmr::set_default_resource(&default_sub);
  assert(std::pmr::get_default_resource() == &default_sub);
  assert(std::pmr::get_current_frame_allocator() == &mono);

  std::pmr::set_current_frame_allocator(nullptr);
  assert(std::pmr::get_current_frame_allocator() == nullptr);
  assert(std::pmr::get_default_resource() == &default_sub);

  std::pmr::set_default_resource(old_default);
  assert(std::pmr::get_current_frame_allocator() == nullptr);

  return 0;
}
