//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

// UNSUPPORTED: c++03, c++11, c++14, c++17
// UNSUPPORTED: no-threads

// <coroutine>
// Test cross-thread suspension, observer inspection, resumption, and
// cancellation of std::frame_cb handles through a multi-worker reactor queue.

#include <atomic>
#include <cassert>
#include <condition_variable>
#include <coroutine>
#include <cstddef>
#include <deque>
#include <mutex>
#include <thread>
#include <vector>

#include "make_test_thread.h"
#include "test_macros.h"

struct WorkItem {
  std::coroutine_handle<> h;
  bool cancel;
};

class ReactorQueue {
  std::mutex mtx_;
  std::condition_variable cv_;
  std::deque<WorkItem> items_;
  bool closed_ = false;

public:
  void push(std::coroutine_handle<> h, bool cancel) {
    {
      std::lock_guard<std::mutex> lk(mtx_);
      items_.push_back(WorkItem{h, cancel});
    }
    cv_.notify_one();
  }

  void close() {
    {
      std::lock_guard<std::mutex> lk(mtx_);
      closed_ = true;
    }
    cv_.notify_all();
  }

  bool pop(WorkItem& out) {
    std::unique_lock<std::mutex> lk(mtx_);
    cv_.wait(lk, [&] { return !items_.empty() || closed_; });
    if (items_.empty())
      return false;
    out = items_.front();
    items_.pop_front();
    return true;
  }
};

struct CrossThreadOp : std::frame_cb {
  std::atomic<int>* resumed_total  = nullptr;
  std::atomic<int>* canceled_total = nullptr;
  int weight                       = 0;
  std::atomic<bool> finished{false};

  static void on_resume(std::frame_cb* p) {
    auto* self = static_cast<CrossThreadOp*>(p);
    self->resumed_total->fetch_add(self->weight, std::memory_order_relaxed);
    self->finished.store(true, std::memory_order_release);
  }

  static void on_destroy(std::frame_cb* p) noexcept {
    auto* self = static_cast<CrossThreadOp*>(p);
    self->canceled_total->fetch_add(1, std::memory_order_relaxed);
    self->finished.store(true, std::memory_order_release);
  }

  CrossThreadOp() noexcept : std::frame_cb(std::frame_cb_target<&on_resume, &on_destroy>{}) {}
};

int main(int, char**) {
  constexpr std::size_t kNumOps     = 256;
  constexpr std::size_t kNumWorkers = 4;

  ReactorQueue queue;
  std::atomic<int> resumed_sum{0};
  std::atomic<int> canceled_count{0};

  CrossThreadOp ops[kNumOps];
  int expected_sum      = 0;
  int expected_canceled = 0;

  std::vector<std::thread> workers;
  workers.reserve(kNumWorkers);
  for (std::size_t w = 0; w < kNumWorkers; ++w) {
    workers.push_back(support::make_test_thread([&queue] {
      WorkItem item{};
      while (queue.pop(item)) {
        assert(static_cast<bool>(item.h));
        assert(!item.h.done());
        assert(item.h != std::noop_coroutine());
        if (item.cancel)
          item.h.destroy();
        else
          item.h.resume();
      }
    }));
  }

  for (std::size_t i = 0; i < kNumOps; ++i) {
    ops[i].resumed_total  = &resumed_sum;
    ops[i].canceled_total = &canceled_count;
    ops[i].weight         = static_cast<int>(i + 1);
    bool cancel           = (i % 4 == 3);
    if (cancel)
      ++expected_canceled;
    else
      expected_sum += ops[i].weight;
    queue.push(ops[i].handle(), cancel);
  }

  queue.close();
  for (auto& t : workers)
    t.join();

  for (std::size_t i = 0; i < kNumOps; ++i)
    assert(ops[i].finished.load(std::memory_order_acquire));

  assert(resumed_sum.load(std::memory_order_relaxed) == expected_sum);
  assert(canceled_count.load(std::memory_order_relaxed) == expected_canceled);

  // Concurrent handle(), observer, and non-destructive resume() calls on a single shared frame_cb (P4126R2 §2.3)
  {
    struct SharedCb : std::frame_cb {
      std::atomic<int> count{0};
      static void on_resume(std::frame_cb* p) {
        static_cast<SharedCb*>(p)->count.fetch_add(1, std::memory_order_relaxed);
      }
      static void on_destroy(std::frame_cb* p) noexcept {
        static_cast<SharedCb*>(p)->count.fetch_add(10000, std::memory_order_relaxed);
      }
      SharedCb() noexcept : std::frame_cb(std::frame_cb_target<&on_resume, &on_destroy>{}) {}
    } shared;

    void* const expected_addr = shared.handle().address();
    std::vector<std::thread> racers;
    racers.reserve(kNumWorkers);
    for (std::size_t w = 0; w < kNumWorkers; ++w) {
      racers.push_back(support::make_test_thread([&shared, expected_addr] {
        for (int i = 0; i < 200; ++i) {
          std::coroutine_handle<> h = shared.handle();
          assert(static_cast<bool>(h));
          assert(h.address() == expected_addr);
          assert(!h.done());
          h.resume();
        }
      }));
    }
    for (auto& t : racers)
      t.join();

    assert(shared.count.load(std::memory_order_relaxed) == static_cast<int>(kNumWorkers * 200));
    shared.handle().destroy();
    assert(shared.count.load(std::memory_order_relaxed) == static_cast<int>(kNumWorkers * 200 + 10000));
  }

  return 0;
}
