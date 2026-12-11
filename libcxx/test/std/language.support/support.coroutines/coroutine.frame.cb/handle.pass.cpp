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
// [[nodiscard]] coroutine_handle<> frame_cb::handle() noexcept;

#include <cassert>
#include <compare>
#include <coroutine>
#include <functional>

#include "test_macros.h"

struct TrackedCb : std::frame_cb {
  int resume_calls      = 0;
  int destroy_calls     = 0;
  std::frame_cb* last_p = nullptr;

  static void on_resume(std::frame_cb* p) {
    auto* self   = static_cast<TrackedCb*>(p);
    self->last_p = p;
    ++self->resume_calls;
  }

  static void on_destroy(std::frame_cb* p) noexcept {
    auto* self   = static_cast<TrackedCb*>(p);
    self->last_p = p;
    ++self->destroy_calls;
  }

  constexpr TrackedCb() noexcept : std::frame_cb(std::frame_cb_target<&on_resume, &on_destroy>{}) {}
};

int main(int, char**) {
  TrackedCb cb1;
  TrackedCb cb2;

  std::coroutine_handle<> h1 = cb1.handle();
  std::coroutine_handle<> h2 = cb2.handle();

  // Observers and handle identity invariants
  assert(static_cast<bool>(h1));
  assert(h1 != nullptr);
  assert(h1.address() != nullptr);
  assert(!h1.done());

  // Idempotence and from_address round-trip
  assert(cb1.handle() == h1);
  assert(cb1.handle().address() == h1.address());
  assert(std::coroutine_handle<>::from_address(h1.address()) == h1);

  // Distinct from noop_coroutine and from another live frame_cb
  assert(h1 != std::noop_coroutine());
  assert(h2 != std::noop_coroutine());
  assert(h1 != h2);
  assert(h1.address() != h2.address());

  // Three-way comparison and std::hash consistency
  std::strong_ordering cmp = h1 <=> h2;
  assert(cmp == std::strong_ordering::less || cmp == std::strong_ordering::greater);
  assert((h1 <=> cb1.handle()) == std::strong_ordering::equal);

  std::hash<std::coroutine_handle<>> hasher;
  assert(hasher(h1) == hasher(cb1.handle()));
  assert(hasher(h1) == std::hash<void*>{}(h1.address()));

  // resume() and operator()() dispatch to Resume(&cb) and leave done() false
  h1.resume();
  assert(cb1.resume_calls == 1);
  assert(cb1.destroy_calls == 0);
  assert(cb1.last_p == static_cast<std::frame_cb*>(&cb1));
  assert(!h1.done());

  h1();
  assert(cb1.resume_calls == 2);
  assert(cb1.destroy_calls == 0);
  assert(!h1.done());

  // destroy() dispatches to Destroy(&cb)
  h1.destroy();
  assert(cb1.resume_calls == 2);
  assert(cb1.destroy_calls == 1);
  assert(cb1.last_p == static_cast<std::frame_cb*>(&cb1));

  // Second instance remains independent
  assert(cb2.resume_calls == 0);
  assert(cb2.destroy_calls == 0);
  h2.resume();
  h2.destroy();
  assert(cb2.resume_calls == 1);
  assert(cb2.destroy_calls == 1);
  assert(cb2.last_p == static_cast<std::frame_cb*>(&cb2));

  // Polymorphic derived class (vptr precedes std::frame_cb base subobject at non-zero offset)
  struct PolyOp : std::frame_cb {
    int state         = 0;
    virtual ~PolyOp() = default;
    virtual int bias() const noexcept { return 10; }
    static void on_resume(std::frame_cb* p) {
      auto* self = static_cast<PolyOp*>(p);
      self->state += self->bias();
    }
    static void on_destroy(std::frame_cb* p) noexcept {
      auto* self = static_cast<PolyOp*>(p);
      self->state += 5;
    }
    PolyOp() noexcept : std::frame_cb(std::frame_cb_target<&on_resume, &on_destroy>{}) {}
  } poly;

  poly.handle().resume();
  poly.handle().destroy();
  assert(poly.state == 15);

  return 0;
}
