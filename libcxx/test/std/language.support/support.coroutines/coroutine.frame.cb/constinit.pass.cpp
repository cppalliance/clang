//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

// UNSUPPORTED: c++03, c++11, c++14, c++17

// <coroutine>
// Test constexpr and constinit construction of frame_cb subclasses across
// public, private, protected, and non-zero-offset multiple inheritance as well
// as internal-linkage and template callbacks.

#include <cassert>
#include <cstdint>
#include <coroutine>

#include "test_macros.h"

namespace {
struct InternalOp : std::frame_cb {
  int value = 10;
  constexpr explicit InternalOp(int v) noexcept;
};

void anon_resume(std::frame_cb* p) { static_cast<InternalOp*>(p)->value += 5; }
void anon_destroy(std::frame_cb* p) noexcept { static_cast<InternalOp*>(p)->value *= 2; }

constexpr InternalOp::InternalOp(int v) noexcept
    : std::frame_cb(std::frame_cb_target<&anon_resume, &anon_destroy>{}), value(v) {}
} // namespace

constinit InternalOp g_internal_op{20};

class PrivateInheritedOp : private std::frame_cb {
  int state_ = 0;

  static void on_resume(std::frame_cb* p) { static_cast<PrivateInheritedOp*>(p)->state_ += 3; }
  static void on_destroy(std::frame_cb* p) noexcept { static_cast<PrivateInheritedOp*>(p)->state_ += 30; }

public:
  constexpr explicit PrivateInheritedOp(int s) noexcept
      : std::frame_cb(std::frame_cb_target<&on_resume, &on_destroy>{}), state_(s) {}

  std::coroutine_handle<> get_handle() noexcept { return this->handle(); }
  constexpr int state() const noexcept { return state_; }
};

constinit PrivateInheritedOp g_private_op{4};

class ProtectedInheritedOp : protected std::frame_cb {
  int count_ = 0;

  static void on_resume(std::frame_cb* p) { ++static_cast<ProtectedInheritedOp*>(p)->count_; }
  static void on_destroy(std::frame_cb* p) noexcept { static_cast<ProtectedInheritedOp*>(p)->count_ += 10; }

public:
  constexpr ProtectedInheritedOp() noexcept : std::frame_cb(std::frame_cb_target<&on_resume, &on_destroy>{}) {}

  std::coroutine_handle<> get_handle() noexcept { return this->handle(); }
  int count() const noexcept { return count_; }
};

constinit ProtectedInheritedOp g_protected_op;

struct PrefixA {
  std::uintptr_t a = 0x1111;
};

struct PrefixB {
  std::uintptr_t b = 0x2222;
  std::uintptr_t c = 0x3333;
};

struct MultiBaseOp : PrefixA, PrefixB, std::frame_cb {
  int tag        = 77;
  bool resumed   = false;
  bool destroyed = false;

  static void on_resume(std::frame_cb* p) {
    auto* self = static_cast<MultiBaseOp*>(p);
    assert(self->a == 0x1111);
    assert(self->b == 0x2222);
    assert(self->c == 0x3333);
    assert(self->tag == 77);
    self->resumed = true;
  }

  static void on_destroy(std::frame_cb* p) noexcept {
    auto* self = static_cast<MultiBaseOp*>(p);
    assert(self->tag == 77);
    self->destroyed = true;
  }

  constexpr MultiBaseOp() noexcept
      : PrefixA{}, PrefixB{}, std::frame_cb(std::frame_cb_target<&on_resume, &on_destroy>{}) {}
};

constinit MultiBaseOp g_multi_op;

template <class T>
struct TemplateStaticHolder {
  struct Op : std::frame_cb {
    T acc;
    static void on_resume(std::frame_cb* p) { static_cast<Op*>(p)->acc += T{2}; }
    static void on_destroy(std::frame_cb* p) noexcept { static_cast<Op*>(p)->acc += T{8}; }
    constexpr explicit Op(T init) noexcept
        : std::frame_cb(std::frame_cb_target<&on_resume, &on_destroy>{}), acc(init) {}
  };
  static constinit Op instance;
};

template <class T>
constinit typename TemplateStaticHolder<T>::Op TemplateStaticHolder<T>::instance{T{5}};

constexpr PrivateInheritedOp g_constexpr_op{100};
static_assert(g_constexpr_op.state() == 100);

struct NonTrivialConstexprDtorOp : std::frame_cb {
  int* dtor_log;
  static void on_resume(std::frame_cb*) {}
  static void on_destroy(std::frame_cb*) noexcept {}
  constexpr explicit NonTrivialConstexprDtorOp(int* log) noexcept
      : std::frame_cb(std::frame_cb_target<&on_resume, &on_destroy>{}), dtor_log(log) {}
  constexpr ~NonTrivialConstexprDtorOp() { *dtor_log += 9; }
};

constexpr int test_constexpr_construction() {
  int log = 33;
  {
    NonTrivialConstexprDtorOp scoped{&log};
  }
  PrivateInheritedOp local{log};
  return local.state();
}
static_assert(test_constexpr_construction() == 42);

int main(int, char**) {
  // Anonymous-namespace constinit global
  g_internal_op.handle().resume();
  assert(g_internal_op.value == 25);
  g_internal_op.handle().destroy();
  assert(g_internal_op.value == 50);

  // Private inheritance constinit global
  g_private_op.get_handle().resume();
  g_private_op.get_handle().destroy();
  assert(g_private_op.state() == 37);

  // Protected inheritance constinit global
  g_protected_op.get_handle().resume();
  g_protected_op.get_handle().destroy();
  assert(g_protected_op.count() == 11);

  // Function-local constinit static
  static constinit InternalOp s_local_op{1};
  s_local_op.handle().resume();
  assert(s_local_op.value == 6);

  // Multiple-inheritance non-zero subobject offset
  assert(static_cast<void*>(&g_multi_op) != static_cast<void*>(static_cast<std::frame_cb*>(&g_multi_op)));
  std::coroutine_handle<> mh = g_multi_op.handle();
  mh.resume();
  assert(g_multi_op.resumed);
  assert(!g_multi_op.destroyed);
  mh.destroy();
  assert(g_multi_op.destroyed);

  // Class template static constinit member
  auto& tmpl_op = TemplateStaticHolder<int>::instance;
  tmpl_op.handle().resume();
  tmpl_op.handle().destroy();
  assert(tmpl_op.acc == 15);

  return 0;
}
