//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

// UNSUPPORTED: c++03, c++11, c++14, c++17

// <coroutine>
// Test exception propagation from Resume, reentrant resumption, and
// self-destroying / self-deleting Resume and Destroy callbacks (P4126R2 §2.3).

#include <cassert>
#include <coroutine>
#include <new>

#include "test_macros.h"

#ifndef TEST_HAS_NO_EXCEPTIONS
struct ResumeException {
  int code;
};

struct ThrowingCb : std::frame_cb {
  bool should_throw = true;
  int resumes       = 0;
  int destroys      = 0;

  static void on_resume(std::frame_cb* p) {
    auto* self = static_cast<ThrowingCb*>(p);
    ++self->resumes;
    if (self->should_throw)
      throw ResumeException{self->resumes * 10};
  }

  static void on_destroy(std::frame_cb* p) noexcept { ++static_cast<ThrowingCb*>(p)->destroys; }

  constexpr ThrowingCb() noexcept : std::frame_cb(std::frame_cb_target<&on_resume, &on_destroy>{}) {}
};
#endif

struct ReentrantCb : std::frame_cb {
  int remaining = 0;
  int visited   = 0;
  bool cleaned  = false;

  static void on_resume(std::frame_cb* p) {
    auto* self = static_cast<ReentrantCb*>(p);
    ++self->visited;
    if (self->remaining > 0) {
      --self->remaining;
      self->handle().resume();
    }
  }

  static void on_destroy(std::frame_cb* p) noexcept { static_cast<ReentrantCb*>(p)->cleaned = true; }

  constexpr explicit ReentrantCb(int depth) noexcept
      : std::frame_cb(std::frame_cb_target<&on_resume, &on_destroy>{}), remaining(depth) {}
};

struct SelfDeletingOnResume : std::frame_cb {
  int* events;

  static void on_resume(std::frame_cb* p) {
    auto* self = static_cast<SelfDeletingOnResume*>(p);
    int* ev    = self->events;
    delete self;
    *ev += 1;
  }

  static void on_destroy(std::frame_cb* p) noexcept {
    auto* self = static_cast<SelfDeletingOnResume*>(p);
    int* ev    = self->events;
    delete self;
    *ev += 10;
  }

  explicit SelfDeletingOnResume(int* ev) noexcept
      : std::frame_cb(std::frame_cb_target<&on_resume, &on_destroy>{}), events(ev) {}
};

struct InPlaceDestroyingCb : std::frame_cb {
  int* dtor_counter;

  ~InPlaceDestroyingCb() { ++*dtor_counter; }

  static void on_resume(std::frame_cb* p) {
    auto* self = static_cast<InPlaceDestroyingCb*>(p);
    self->~InPlaceDestroyingCb();
  }

  static void on_destroy(std::frame_cb* p) noexcept {
    auto* self = static_cast<InPlaceDestroyingCb*>(p);
    self->~InPlaceDestroyingCb();
  }

  explicit InPlaceDestroyingCb(int* c) noexcept
      : std::frame_cb(std::frame_cb_target<&on_resume, &on_destroy>{}), dtor_counter(c) {}
};

int main(int, char**) {
#ifndef TEST_HAS_NO_EXCEPTIONS
  {
    ThrowingCb cb;
    std::coroutine_handle<> h = cb.handle();

    int caught = 0;
    try {
      h.resume();
      assert(false);
    } catch (const ResumeException& ex) {
      caught = ex.code;
    }
    assert(caught == 10);
    assert(!h.done());

    try {
      h();
      assert(false);
    } catch (const ResumeException& ex) {
      caught = ex.code;
    }
    assert(caught == 20);
    assert(!h.done());

    // Subsequent non-throwing resume() and destroy() remain valid
    cb.should_throw = false;
    h.resume();
    assert(cb.resumes == 3);
    assert(!h.done());
    h.destroy();
    assert(cb.destroys == 1);
  }
#endif

  // Reentrant resume() from within Resume callback
  {
    ReentrantCb cb{4};
    cb.handle().resume();
    assert(cb.remaining == 0);
    assert(cb.visited == 5);
    assert(!cb.handle().done());
    cb.handle().destroy();
    assert(cb.cleaned);
  }

  // Self-deleting Resume and Destroy callbacks (must not touch *this after callback returns)
  {
    int events = 0;
    auto* r_op = new SelfDeletingOnResume(&events);
    r_op->handle().resume();
    assert(events == 1);

    auto* d_op = new SelfDeletingOnResume(&events);
    d_op->handle().destroy();
    assert(events == 11);
  }

  // In-place explicit destruction inside Resume and Destroy
  {
    int dtors = 0;
    alignas(InPlaceDestroyingCb) unsigned char storage[sizeof(InPlaceDestroyingCb)];

    auto* p1 = ::new (static_cast<void*>(storage)) InPlaceDestroyingCb(&dtors);
    p1->handle().resume();
    assert(dtors == 1);

    auto* p2 = ::new (static_cast<void*>(storage)) InPlaceDestroyingCb(&dtors);
    p2->handle().destroy();
    assert(dtors == 2);
  }

  return 0;
}
