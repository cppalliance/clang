//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

// UNSUPPORTED: c++03, c++11, c++14
// UNSUPPORTED: no-threads
// UNSUPPORTED: availability-pmr-missing
// UNSUPPORTED: availability-frame-allocator-missing

// <memory_resource>

// Per-thread isolation and concurrent first-use initialization of
// get_current_frame_allocator, set_current_frame_allocator, and frame_allocator_guard.

#include <atomic>
#include <cassert>
#include <cstddef>
#include <memory_resource>
#include <thread>
#include <vector>

#ifdef _WIN32
#  ifndef NOMINMAX
#    define NOMINMAX
#  endif
#  ifndef WIN32_LEAN_AND_MEAN
#    define WIN32_LEAN_AND_MEAN
#  endif
#  include <windows.h>
#endif

#include "make_test_thread.h"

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
  constexpr int kNumThreads = 8;
  constexpr int kIterations = 2000;

  DummyResource main_res;
  DummyResource worker_res[kNumThreads];
  DummyResource scratch_res[kNumThreads];

#ifdef _WIN32
  // Verify uninitialized get() and set(nullptr) preserve Win32 GetLastError()
  ::SetLastError(0x13572468UL);
  assert(std::pmr::get_current_frame_allocator() == nullptr);
  assert(::GetLastError() == 0x13572468UL);
  std::pmr::set_current_frame_allocator(nullptr);
  assert(::GetLastError() == 0x13572468UL);
#endif

  // Spawn all worker threads BEFORE the first non-null set_current_frame_allocator call
  // in the process so concurrent threads genuinely race on lazy one-time slot initialization.
  std::atomic<int> ready{0};
  std::atomic<bool> go{false};

  std::vector<std::thread> threads;
  threads.reserve(kNumThreads);

  for (int i = 0; i < kNumThreads; ++i) {
    threads.push_back(support::make_test_thread([&, i] {
      assert(std::pmr::get_current_frame_allocator() == nullptr);

      ready.fetch_add(1, std::memory_order_release);
      while (!go.load(std::memory_order_acquire))
        std::this_thread::yield();

#ifdef _WIN32
      const DWORD expected_err = 0x1000UL + static_cast<DWORD>(i);
      ::SetLastError(expected_err);
#endif

      for (int iter = 0; iter < kIterations; ++iter) {
        assert(std::pmr::get_current_frame_allocator() == nullptr);
        {
          std::pmr::frame_allocator_guard g1(&worker_res[i]);
          assert(std::pmr::get_current_frame_allocator() == &worker_res[i]);
          {
            std::pmr::frame_allocator_guard g2(&scratch_res[i]);
            assert(std::pmr::get_current_frame_allocator() == &scratch_res[i]);
          }
          assert(std::pmr::get_current_frame_allocator() == &worker_res[i]);
        }
        assert(std::pmr::get_current_frame_allocator() == nullptr);
      }

#ifdef _WIN32
      assert(::GetLastError() == expected_err);
#endif
    }));
  }

  while (ready.load(std::memory_order_acquire) != kNumThreads)
    std::this_thread::yield();

  go.store(true, std::memory_order_release);

  {
    std::pmr::frame_allocator_guard main_guard(&main_res);
    for (int iter = 0; iter < kIterations; ++iter) {
      assert(std::pmr::get_current_frame_allocator() == &main_res);
    }

    for (auto& t : threads)
      t.join();

    assert(std::pmr::get_current_frame_allocator() == &main_res);
  }

  assert(std::pmr::get_current_frame_allocator() == nullptr);
  return 0;
}
