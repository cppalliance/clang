// RUN: %clang_cc1 -triple x86_64-unknown-linux-gnu -std=c++20 -emit-pch %s -o %t.pch
// RUN: %clang_cc1 -triple x86_64-unknown-linux-gnu -std=c++20 -include-pch %t.pch -fsyntax-only -verify %s
// RUN: %clang_cc1 -triple x86_64-unknown-linux-gnu -std=c++20 -emit-pch -fpch-instantiate-templates %s -o %t.inst.pch
// RUN: %clang_cc1 -triple x86_64-unknown-linux-gnu -std=c++20 -include-pch %t.inst.pch -fsyntax-only -verify %s
// RUN: %clang_cc1 -triple x86_64-unknown-linux-gnu -std=c++20 -fexperimental-new-constant-interpreter -emit-pch %s -o %t.bc.pch
// RUN: %clang_cc1 -triple x86_64-unknown-linux-gnu -std=c++20 -fexperimental-new-constant-interpreter -include-pch %t.bc.pch -fsyntax-only -verify %s

#ifndef HEADER_INCLUDED
#define HEADER_INCLUDED

class PchFrameCb;

template <void (*Resume)(PchFrameCb *), void (*Destroy)(PchFrameCb *) noexcept>
struct PchFrameCbTarget {};

class PchFrameCb {
  void *resume_;
  void *destroy_;

protected:
  ~PchFrameCb() = default;

public:
  template <void (*Resume)(PchFrameCb *),
            void (*Destroy)(PchFrameCb *) noexcept>
  explicit constexpr PchFrameCb(PchFrameCbTarget<Resume, Destroy>) noexcept
      : resume_(__builtin_coro_fn_ptr(Resume)),
        destroy_(__builtin_coro_fn_ptr(Destroy)) {}

  PchFrameCb(const PchFrameCb &) = delete;
  PchFrameCb &operator=(const PchFrameCb &) = delete;

  constexpr bool has_slots() const noexcept {
    return bool(resume_) && bool(destroy_);
  }
};

inline void pch_resume(PchFrameCb *) {}
inline void pch_destroy(PchFrameCb *) noexcept {}

struct PchDerived : PchFrameCb {
  int tag = 17;
  constexpr PchDerived() noexcept
      : PchFrameCb(PchFrameCbTarget<&pch_resume, &pch_destroy>{}) {}
};

inline constinit PchDerived g_pch_op;

template <typename T>
struct PchTemplateDerived : PchFrameCb {
  T val;
  static void on_resume(PchFrameCb *) {}
  static void on_destroy(PchFrameCb *) noexcept {}
  constexpr explicit PchTemplateDerived(T v) noexcept
      : PchFrameCb(PchFrameCbTarget<&on_resume, &on_destroy>{}), val(v) {}
};

#else

// expected-no-diagnostics

static_assert(PchDerived{}.has_slots());
static_assert(PchDerived{}.tag == 17);

constinit PchTemplateDerived<int> g_tu_op{55};
static_assert(PchTemplateDerived<long>{88}.has_slots());
static_assert(PchTemplateDerived<long>{88}.val == 88);

#endif
