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

// Per-thread isolation of get_current_frame_allocator, set_current_frame_allocator,
// and frame_allocator_guard across concurrent threads.

#include <atomic>
#include <cassert>
#include <cstddef>
#include <memory_resource>
#include <thread>
#include <vector>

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

  std::pmr::frame_allocator_guard main_guard(&main_res);
  assert(std::pmr::get_current_frame_allocator() == &main_res);

  std::atomic<int> ready{0};
  std::atomic<bool> go{false};

  std::vector<std::thread> threads;
  threads.reserve(kNumThreads);

  for (int i = 0; i < kNumThreads; ++i) {
    threads.emplace_back([&, i] {
      // Newly spawned thread must start with nullptr even while main thread holds &main_res
      assert(std::pmr::get_current_frame_allocator() == nullptr);

      ready.fetch_add(1, std::memory_order_release);
      while (!go.load(std::memory_order_acquire)) {
      }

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
    });
  }

  while (ready.load(std::memory_order_acquire) != kNumThreads) {
  }
  go.store(true, std::memory_order_release);

  for (int iter = 0; iter < kIterations; ++iter) {
    assert(std::pmr::get_current_frame_allocator() == &main_res);
  }

  for (auto& t : threads)
    t.join();

  assert(std::pmr::get_current_frame_allocator() == &main_res);
  main_guard.restore();
  assert(std::pmr::get_current_frame_allocator() == nullptr);
  return 0;
}
