// RUN: rm -rf %t && mkdir -p %t
// RUN: split-file %s %t
// RUN: %clang_cc1 -fsyntax-only -verify=expected -fprofiles -fprofiles-verify-deferred-checks -std=c++23 -fexceptions -fcxx-exceptions -isystem %t/sys %t/local.cpp
// RUN: %clang_cc1 -fsyntax-only -verify=no-profiles -std=c++23 -fexceptions -fcxx-exceptions -isystem %t/sys %t/local.cpp
// RUN: %clang_cc1 -fsyntax-only -verify=expected -fprofiles -fprofiles-verify-deferred-checks -std=c++23 -DLEADING_ERROR -fexceptions -fcxx-exceptions -isystem %t/sys %t/local.cpp
// RUN: %clang_cc1 -fsyntax-only -verify=expected -fprofiles -fprofiles-verify-deferred-checks -std=c++23 -Wunreachable-code -fexceptions -fcxx-exceptions -isystem %t/sys %t/local.cpp
// RUN: %clang_cc1 -fsyntax-only -verify=expected -fprofiles -fprofiles-verify-deferred-checks -std=c++23 -fexceptions -fcxx-exceptions -isystem %t/sys %t/std-array.cpp
// RUN: %clang_cc1 -fsyntax-only -verify=no-profiles -std=c++23 -fexceptions -fcxx-exceptions -isystem %t/sys %t/std-array.cpp
// RUN: %clang_cc1 -fsyntax-only -verify=expected -fprofiles -fprofiles-verify-deferred-checks -std=c++23 -DLEADING_ERROR -fexceptions -fcxx-exceptions -isystem %t/sys %t/std-array.cpp
// RUN: %clang_cc1 -fsyntax-only -verify=expected -fprofiles -fprofiles-verify-deferred-checks -std=c++23 -Wunreachable-code -fexceptions -fcxx-exceptions -isystem %t/sys %t/std-array.cpp
// RUN: %clang_cc1 -fsyntax-only -verify=expected -fprofiles -fprofiles-verify-deferred-checks -std=c++23 -fexceptions -fcxx-exceptions -isystem %t/sys %t/members.cpp
// RUN: %clang_cc1 -fsyntax-only -verify=no-profiles -std=c++23 -fexceptions -fcxx-exceptions -isystem %t/sys %t/members.cpp
// RUN: %clang_cc1 -fsyntax-only -verify=expected -fprofiles -fprofiles-verify-deferred-checks -std=c++23 -DLEADING_ERROR -fexceptions -fcxx-exceptions -isystem %t/sys %t/members.cpp
// RUN: %clang_cc1 -fsyntax-only -verify=expected -fprofiles -fprofiles-verify-deferred-checks -std=c++23 -Wunreachable-code -fexceptions -fcxx-exceptions -isystem %t/sys %t/members.cpp
// RUN: %clang_cc1 -fsyntax-only -verify=expected -fprofiles -fprofiles-verify-deferred-checks -std=c++23 -fexceptions -fcxx-exceptions -isystem %t/sys %t/pointers.cpp
// RUN: %clang_cc1 -fsyntax-only -verify=no-profiles -std=c++23 -fexceptions -fcxx-exceptions -isystem %t/sys %t/pointers.cpp
// RUN: %clang_cc1 -fsyntax-only -verify=expected -fprofiles -fprofiles-verify-deferred-checks -std=c++23 -DLEADING_ERROR -fexceptions -fcxx-exceptions -isystem %t/sys %t/pointers.cpp
// RUN: %clang_cc1 -fsyntax-only -verify=expected -fprofiles -fprofiles-verify-deferred-checks -std=c++23 -Wunreachable-code -fexceptions -fcxx-exceptions -isystem %t/sys %t/pointers.cpp
// RUN: %clang_cc1 -fsyntax-only -verify=expected -fprofiles -fprofiles-verify-deferred-checks -std=c++23 -fexceptions -fcxx-exceptions -isystem %t/sys %t/handles.cpp
// RUN: %clang_cc1 -fsyntax-only -verify=no-profiles -std=c++23 -fexceptions -fcxx-exceptions -isystem %t/sys %t/handles.cpp
// RUN: %clang_cc1 -fsyntax-only -verify=expected -fprofiles -fprofiles-verify-deferred-checks -std=c++23 -DLEADING_ERROR -fexceptions -fcxx-exceptions -isystem %t/sys %t/handles.cpp
// RUN: %clang_cc1 -fsyntax-only -verify=expected -fprofiles -fprofiles-verify-deferred-checks -std=c++23 -Wunreachable-code -fexceptions -fcxx-exceptions -isystem %t/sys %t/handles.cpp
// RUN: %clang_cc1 -fsyntax-only -verify=expected -fprofiles -fprofiles-verify-deferred-checks -std=c++23 -fexceptions -fcxx-exceptions -isystem %t/sys %t/multidim.cpp
// RUN: %clang_cc1 -fsyntax-only -verify=no-profiles -std=c++23 -fexceptions -fcxx-exceptions -isystem %t/sys %t/multidim.cpp
// RUN: %clang_cc1 -fsyntax-only -verify=expected -fprofiles -fprofiles-verify-deferred-checks -std=c++23 -DLEADING_ERROR -fexceptions -fcxx-exceptions -isystem %t/sys %t/multidim.cpp
// RUN: %clang_cc1 -fsyntax-only -verify=expected -fprofiles -fprofiles-verify-deferred-checks -std=c++23 -Wunreachable-code -fexceptions -fcxx-exceptions -isystem %t/sys %t/multidim.cpp
// RUN: %clang_cc1 -fsyntax-only -verify=expected -fprofiles -fprofiles-verify-deferred-checks -std=c++23 -fexceptions -fcxx-exceptions -isystem %t/sys %t/ranges.cpp
// RUN: %clang_cc1 -fsyntax-only -verify=no-profiles -std=c++23 -fexceptions -fcxx-exceptions -isystem %t/sys %t/ranges.cpp
// RUN: %clang_cc1 -fsyntax-only -verify=expected -fprofiles -fprofiles-verify-deferred-checks -std=c++23 -DLEADING_ERROR -fexceptions -fcxx-exceptions -isystem %t/sys %t/ranges.cpp
// RUN: %clang_cc1 -fsyntax-only -verify=expected -fprofiles -fprofiles-verify-deferred-checks -std=c++23 -Wunreachable-code -fexceptions -fcxx-exceptions -isystem %t/sys %t/ranges.cpp
// RUN: %clang_cc1 -fsyntax-only -verify=expected -fprofiles -fprofiles-verify-deferred-checks -std=c++23 -fexceptions -fcxx-exceptions -isystem %t/sys %t/loops.cpp
// RUN: %clang_cc1 -fsyntax-only -verify=no-profiles -std=c++23 -fexceptions -fcxx-exceptions -isystem %t/sys %t/loops.cpp
// RUN: %clang_cc1 -fsyntax-only -verify=expected -fprofiles -fprofiles-verify-deferred-checks -std=c++23 -DLEADING_ERROR -fexceptions -fcxx-exceptions -isystem %t/sys %t/loops.cpp
// RUN: %clang_cc1 -fsyntax-only -verify=expected -fprofiles -fprofiles-verify-deferred-checks -std=c++23 -Wunreachable-code -fexceptions -fcxx-exceptions -isystem %t/sys %t/loops.cpp
// RUN: %clang_cc1 -fsyntax-only -verify=expected -fprofiles -fprofiles-verify-deferred-checks -std=c++23 -fexceptions -fcxx-exceptions -isystem %t/sys %t/destroys.cpp
// RUN: %clang_cc1 -fsyntax-only -verify=no-profiles -std=c++23 -fexceptions -fcxx-exceptions -isystem %t/sys %t/destroys.cpp
// RUN: %clang_cc1 -fsyntax-only -verify=expected -fprofiles -fprofiles-verify-deferred-checks -std=c++23 -DLEADING_ERROR -fexceptions -fcxx-exceptions -isystem %t/sys %t/destroys.cpp
// RUN: %clang_cc1 -fsyntax-only -verify=expected -fprofiles -fprofiles-verify-deferred-checks -std=c++23 -Wunreachable-code -fexceptions -fcxx-exceptions -isystem %t/sys %t/destroys.cpp
// RUN: %clang_cc1 -fsyntax-only -verify=expected -fprofiles -fprofiles-verify-deferred-checks -std=c++23 -fexceptions -fcxx-exceptions -isystem %t/sys %t/lifecycle.cpp
// RUN: %clang_cc1 -fsyntax-only -verify=no-profiles -std=c++23 -fexceptions -fcxx-exceptions -isystem %t/sys %t/lifecycle.cpp
// RUN: %clang_cc1 -fsyntax-only -verify=expected -fprofiles -fprofiles-verify-deferred-checks -std=c++23 -DLEADING_ERROR -fexceptions -fcxx-exceptions -isystem %t/sys %t/lifecycle.cpp
// RUN: %clang_cc1 -fsyntax-only -verify=expected -fprofiles -fprofiles-verify-deferred-checks -std=c++23 -Wunreachable-code -fexceptions -fcxx-exceptions -isystem %t/sys %t/lifecycle.cpp
// RUN: %clang_cc1 -fsyntax-only -verify=expected -fprofiles -fprofiles-verify-deferred-checks -std=c++23 -fexceptions -fcxx-exceptions -isystem %t/sys %t/seated.cpp
// RUN: %clang_cc1 -fsyntax-only -verify=no-profiles -std=c++23 -fexceptions -fcxx-exceptions -isystem %t/sys %t/seated.cpp
// RUN: %clang_cc1 -fsyntax-only -verify=expected -fprofiles -fprofiles-verify-deferred-checks -std=c++23 -DLEADING_ERROR -fexceptions -fcxx-exceptions -isystem %t/sys %t/seated.cpp
// RUN: %clang_cc1 -fsyntax-only -verify=expected -fprofiles -fprofiles-verify-deferred-checks -std=c++23 -Wunreachable-code -fexceptions -fcxx-exceptions -isystem %t/sys %t/seated.cpp
// RUN: %clang_cc1 -fsyntax-only -verify=expected -fprofiles -fprofiles-verify-deferred-checks -std=c++23 -fexceptions -fcxx-exceptions -isystem %t/sys %t/stores.cpp
// RUN: %clang_cc1 -fsyntax-only -verify=no-profiles -std=c++23 -fexceptions -fcxx-exceptions -isystem %t/sys %t/stores.cpp
// RUN: %clang_cc1 -fsyntax-only -verify=expected -fprofiles -fprofiles-verify-deferred-checks -std=c++23 -DLEADING_ERROR -fexceptions -fcxx-exceptions -isystem %t/sys %t/stores.cpp
// RUN: %clang_cc1 -fsyntax-only -verify=expected -fprofiles -fprofiles-verify-deferred-checks -std=c++23 -Wunreachable-code -fexceptions -fcxx-exceptions -isystem %t/sys %t/stores.cpp

// std::init: an element of an array the body names at a constant index has
// state of its own (ProfilesFramework.rst, "Reads of Uninitialized
// Objects"). Case titles cite the P4222R3 draft as R3:line.

//--- sys/iterator
// The shapes of libstdc++ 15's <iterator>.
#pragma once
namespace std {
using size_t = decltype(sizeof 0);
using ptrdiff_t = decltype((int *)0 - (int *)0);
template <class T> struct remove_cv { using type = T; };
template <class T> struct remove_cv<const T> { using type = T; };
template <class T> using remove_cv_t = typename remove_cv<T>::type;
template <class T> struct iterator_traits;
template <class T> struct iterator_traits<T *> {
  using value_type = remove_cv_t<T>;
  using difference_type = ptrdiff_t;
  using pointer = T *;
  using reference = T &;
};
template <class C> constexpr auto begin(C &c) -> decltype(c.begin());
template <class C> constexpr auto end(C &c) -> decltype(c.end());
template <class T, size_t N> constexpr T *begin(T (&a)[N]) noexcept;
template <class T, size_t N> constexpr T *end(T (&a)[N]) noexcept;
template <class C> constexpr auto data(C &c) -> decltype(c.data());
template <class It>
constexpr It next(It it,
                  typename iterator_traits<It>::difference_type n = 1);
template <class It>
constexpr It prev(It it,
                  typename iterator_traits<It>::difference_type n = 1);
} // namespace std

namespace __gnu_cxx {
template <class It, class Container> class __normal_iterator {
  It _M_current;
  using traits = std::iterator_traits<It>;

public:
  using value_type = typename traits::value_type;
  using difference_type = typename traits::difference_type;
  using pointer = typename traits::pointer;
  using reference = typename traits::reference;
  constexpr __normal_iterator() noexcept : _M_current() {}
  explicit constexpr __normal_iterator(const It &i) noexcept : _M_current(i) {}
  constexpr reference operator*() const noexcept { return *_M_current; }
  constexpr pointer operator->() const noexcept { return _M_current; }
  constexpr __normal_iterator &operator++() noexcept;
  constexpr reference operator[](difference_type n) const noexcept;
  constexpr __normal_iterator operator+(difference_type n) const noexcept;
};
template <class ItL, class ItR, class Container>
constexpr bool operator==(const __normal_iterator<ItL, Container> &l,
                          const __normal_iterator<ItR, Container> &r) noexcept;
} // namespace __gnu_cxx

//--- sys/algorithm
// The shapes of libstdc++ 15's <algorithm>.
#pragma once
#include <iterator>
namespace std {
template <class FwdIt, class T> void fill(FwdIt first, FwdIt last, const T &v);
template <class OutIt, class Size, class T>
OutIt fill_n(OutIt first, Size n, const T &v);
template <class InIt, class OutIt>
OutIt copy(InIt first, InIt last, OutIt result);
} // namespace std

//--- sys/memory
// The shapes of libstdc++ 15's <memory>.
#pragma once
#include <iterator>
namespace std {
template <class T, class... A> constexpr T *construct_at(T *p, A &&...args);
template <class T> constexpr void destroy_at(T *p);
template <class FwdIt, class T>
void uninitialized_fill(FwdIt first, FwdIt last, const T &x);
template <class FwdIt, class Size, class T>
FwdIt uninitialized_fill_n(FwdIt first, Size n, const T &x);
template <class FwdIt> void destroy(FwdIt first, FwdIt last);
template <class FwdIt, class Size> FwdIt destroy_n(FwdIt first, Size n);
namespace ranges {
struct __uninitialized_fill_fn {
  template <class I, class S, class T>
  I operator()(I first, S last, const T &x) const;
  template <class R, class T> void operator()(R &&r, const T &x) const;
};
inline constexpr __uninitialized_fill_fn uninitialized_fill{};
} // namespace ranges
template <class T> struct default_delete {
  void operator()(T *p) const;
};
template <class T> struct default_delete<T[]> {
  template <class U> void operator()(U *p) const;
};
template <class T, class D = default_delete<T>> class unique_ptr;
template <class T, class D> class unique_ptr<T[], D> {
  T *_M_p;

public:
  using pointer = T *;
  using element_type = T;
  template <class U> explicit unique_ptr(U p) noexcept;
  unique_ptr(unique_ptr &&) = default;
  ~unique_ptr() noexcept;
  T &operator[](size_t i) const;
  pointer get() const noexcept;
};
} // namespace std

//--- sys/span
// The shapes of libstdc++ 15's <span>.
#pragma once
#include <iterator>
namespace std {
inline constexpr size_t dynamic_extent = static_cast<size_t>(-1);
template <class T, size_t Extent = dynamic_extent> class span {
  struct __iter_tag;
  T *_M_ptr;
  size_t _M_extent;

public:
  using element_type = T;
  using value_type = remove_cv_t<T>;
  using size_type = size_t;
  using pointer = T *;
  using reference = T &;
  using iterator = __gnu_cxx::__normal_iterator<pointer, __iter_tag>;
  constexpr span() noexcept;
  template <class It> constexpr span(It first, size_type count) noexcept;
  template <size_t ArrayExtent>
  constexpr span(element_type (&arr)[ArrayExtent]) noexcept;
  constexpr span(const span &) noexcept = default;
  constexpr size_type size() const noexcept;
  constexpr reference front() const noexcept;
  constexpr reference back() const noexcept;
  constexpr reference operator[](size_type idx) const noexcept;
  constexpr pointer data() const noexcept;
  constexpr iterator begin() const noexcept;
  constexpr iterator end() const noexcept;
};
} // namespace std

//--- sys/array
// The shapes of libstdc++ 15's <array>.
#pragma once
#include <iterator>
namespace std {
template <class T, size_t N> struct array {
  T _M_elems[N];
  using value_type = T;
  using iterator = T *;
  constexpr iterator begin() noexcept;
  constexpr iterator end() noexcept;
  constexpr size_t size() const noexcept;
  constexpr T &operator[](size_t n) noexcept;
  constexpr const T &operator[](size_t n) const noexcept;
  constexpr T &at(size_t n);
  constexpr T &front() noexcept;
  constexpr T &back() noexcept;
  constexpr T *data() noexcept;
};
} // namespace std

//--- local.cpp
// no-profiles-warning@+1 {{'profiles::enforce' attribute ignored}}
[[profiles::enforce(std::init)]];

#include <memory>

#ifdef LEADING_ERROR
int leading_unrelated_error = undeclared_identifier;
// expected-error@-1 {{use of undeclared identifier 'undeclared_identifier'}}
// no-profiles-error@-2 {{use of undeclared identifier 'undeclared_identifier'}}
#endif

struct D {
  int v;
};
void sink(const int *);

// R3:587: the element constructed at a constant index is initialized
int k_ctor_read() {
  int a [[uninit]] [4];
  std::construct_at(&a[2], 10);
  return a[2];
}

// R3:352: another element stays uninitialized
int k_ctor_read_other() {
  int a [[uninit]] [4];
  std::construct_at(&a[2], 10);
  return a[1]; // expected-error {{read of a subobject of an '[[uninit]]' object accesses uninitialized memory}}
}

// R3:590: a variable index may name another element
int k_ctor_read_var(int i) {
  int a [[uninit]] [4];
  std::construct_at(&a[2], 10);
  return a[i]; // expected-error {{read of a subobject of an '[[uninit]]' object accesses uninitialized memory}}
}

// R3:587: every element constructed at a constant index, then a read
int every_elem_read() {
  int a [[uninit]] [4];
  std::construct_at(&a[0], 1);
  std::construct_at(&a[1], 1);
  std::construct_at(&a[2], 1);
  std::construct_at(&a[3], 1);
  return a[3];
}

// R3:587: the element form *(a + 2) and the index 2[a] name the same element
int k_ctor_forms() {
  int a [[uninit]] [4];
  std::construct_at(a + 2, 10);
  return *(a + 2) + 2[a];
}

// R3:352: a construction on one path only does not initialize the element
int k_ctor_some_path(bool c) {
  int a [[uninit]] [4];
  if (c)
    std::construct_at(&a[2], 10);
  return a[2]; // expected-error {{read of a subobject of an '[[uninit]]' object accesses uninitialized memory}}
}

// R3:572, R3:1093: an element is constructed once
void k_ctor_twice() {
  int a [[uninit]] [4];
  std::construct_at(&a[1], 1);
  std::construct_at(&a[2], 1);
  std::construct_at(&a[1], 2); // expected-error {{pointer marked '[[ref_to_uninit]]' must refer to uninitialized memory}}
}

// R3:591: "double initialization? I1 could be == 2"; an unrecognized loop
// after a construction at the start
void k_ctor_then_var_ctor(int i) {
  int a [[uninit]] [4];
  std::construct_at(&a[2], 10);
  std::construct_at(&a[i], 10); // expected-error {{pointer marked '[[ref_to_uninit]]' must refer to uninitialized memory}}
}
void loop_unrec() {
  D a [[uninit]] [4];
  std::construct_at(&a[0], D{0});
  for (int i = 1; i < 4; ++i)
    std::construct_at(&a[i], D{1}); // expected-error {{pointer marked '[[ref_to_uninit]]' must refer to uninitialized memory}}
}

// R3:409, R3:410: an unmarked binding of an element is judged by that element
void unmarked_bind_elem() {
  int a [[uninit]] [4];
  std::construct_at(&a[1], 1);
  sink(&a[1]);
  sink(&a[2]); // expected-error {{pointer to uninitialized memory must be marked '[[ref_to_uninit]]'}}
}

// R3:1092, R3:409: a whole use of an array of which some element is
// uninitialized
void k_ctor_some_then_whole() {
  int a [[uninit]] [2];
  std::construct_at(&a[0], 1);
  sink(a); // expected-error {{pointer to uninitialized memory must be marked '[[ref_to_uninit]]'}}
}

// R3:409: a marked binding of an element past a constant prefix credit
void prefix_bind_tail() {
  int a [[uninit]] [4];
  std::uninitialized_fill(a, a + 2, 0);
  int *q [[ref_to_uninit]] = a + 2;
  int *r [[ref_to_uninit]] = a + 1; // expected-error {{pointer marked '[[ref_to_uninit]]' must refer to uninitialized memory}}
  (void)q;
  (void)r;
}

// R3:352: a read past a constant prefix credit
int prefix_read_tail() {
  int a [[uninit]] [4];
  std::uninitialized_fill(a, a + 2, 0);
  return a[1] + a[3]; // expected-error {{read of a subobject of an '[[uninit]]' object accesses uninitialized memory}}
}

// R3:158: a fill of a count the analysis does not see initializes the array
// from its start, every element as the array
int fill_n_elems(int n) {
  D a [[uninit]] [4];
  std::uninitialized_fill_n(a, n, D{1});
  std::destroy_at(&a[3]);
  return a[1].v + a[3].v; // expected-error {{read of a subobject of an '[[uninit]]' object accesses uninitialized memory}}
}

// R3:572: a destroyed element is uninitialized again
int k_destroy_read() {
  D a [[uninit]] [2];
  std::construct_at(&a[1], D{1});
  std::destroy_at(&a[1]);
  return a[1].v; // expected-error {{read of a subobject of an '[[uninit]]' object accesses uninitialized memory}}
}

// R3:572: an element destroyed at a variable index may be the one read
int k_var_destroy_read(int i) {
  D a [[uninit]] [2];
  std::construct_at(&a[1], D{1});
  std::destroy_at(&a[i]);
  return a[1].v; // expected-error {{read of a subobject of an '[[uninit]]' object accesses uninitialized memory}}
}

// R3:587: a member of a constructed element is initialized
int k_ctor_member_read() {
  D a [[uninit]] [2];
  std::construct_at(&a[1], D{1});
  return a[1].v;
}

// R3:572: a range destroy from an element may end every element after it
int range_destroy_read() {
  D a [[uninit]] [4];
  std::uninitialized_fill(a, a + 4, D{1});
  std::destroy(&a[1], &a[4]);
  int r = a[0].v + a[3].v; // expected-error {{read of a subobject of an '[[uninit]]' object accesses uninitialized memory}}
  std::uninitialized_fill(&a[1], &a[4], D{2});
  return r;
}

// R3:1092: an array every element of which is constructed at a constant
// index is initialized whole, for a whole use and at a variable index
void k_ctor_all_then_whole() {
  int a [[uninit]] [2];
  std::construct_at(&a[0], 1);
  std::construct_at(&a[1], 2);
  sink(a);
}
int k_ctor_all_then_var(int i) {
  int a [[uninit]] [2];
  std::construct_at(&a[0], 1);
  std::construct_at(&a[1], 2);
  return a[i];
}

// R3:352: an array some element of which is not constructed is not
int k_ctor_some_then_var(int i) {
  int a [[uninit]] [3];
  std::construct_at(&a[0], 1);
  std::construct_at(&a[1], 2);
  return a[i]; // expected-error {{read of a subobject of an '[[uninit]]' object accesses uninitialized memory}}
}

// R3:410: a marked binding of an element of an array initialized whole
void promoted_bind() {
  int a [[uninit]] [2];
  std::construct_at(&a[0], 1);
  std::construct_at(&a[1], 2);
  int *q [[ref_to_uninit]] = a + 1; // expected-error {{pointer marked '[[ref_to_uninit]]' must refer to uninitialized memory}}
  (void)q;
}

// R3:572, R3:591: a construction at a variable index into an array
// initialized whole
void promoted_var_ctor(int i) {
  int a [[uninit]] [2];
  std::construct_at(&a[0], 1);
  std::construct_at(&a[1], 2);
  std::construct_at(&a[i], 3); // expected-error {{pointer marked '[[ref_to_uninit]]' must refer to uninitialized memory}}
}

// R3:425: a [[must_init]] reference to an array is initialized by a
// construction of every element, not of some
void ref_array_elems(int (&r [[must_init]])[2]) {
  std::construct_at(&r[0], 1);
  std::construct_at(&r[1], 2);
}
void ref_array_some(int (&r [[must_init]])[2]) { // expected-note {{declared here}}
  std::construct_at(&r[0], 1);
} // expected-error {{storage referred to by parameter 'r' is not initialized on every path that returns}}

// R3:249, R3:134: a construction at a variable index into an [[uninit]]
// array is random access to it
void var_ctor_fresh(int i) {
  int a [[uninit]] [4];
  std::construct_at(&a[i], 1); // expected-error {{constructing an element of an '[[uninit]]' array at an index that is not a constant initializes no element the analysis can follow}}
}
void class_var_ctor(int i) {
  D a [[uninit]] [2];
  std::construct_at(&a[i], D{1}); // expected-error {{constructing an element of an '[[uninit]]' array at an index that is not a constant initializes no element the analysis can follow}}
}

// R3:249: a constant index after it is not judged against it
void var_ctor_then_k(int i) {
  int a [[uninit]] [4];
  std::construct_at(&a[i], 1); // expected-error {{constructing an element of an '[[uninit]]' array at an index that is not a constant initializes no element the analysis can follow}}
  std::construct_at(&a[1], 2);
}

// R3:591: an element replaced in place at a variable index may be another
// one the fill constructed
void replace_var(int i) {
  int a [[uninit]] [4];
  std::uninitialized_fill(a, a + 4, 0);
  std::destroy_at(&a[i]);
  std::construct_at(&a[i], 1); // expected-error {{pointer marked '[[ref_to_uninit]]' must refer to uninitialized memory}}
}

// R3:409: a marked parameter given an element at a variable index is no
// construction
void take(int *p [[ref_to_uninit]]);
void marked_param_elem(int i) {
  int a [[uninit]] [4];
  take(&a[2]);
  take(&a[i]);
}

// R3:134: random access is relegated to suppressed code
void var_ctor_suppressed(int i) {
  int a [[uninit]] [4];
  // no-profiles-warning@+1 {{'profiles::suppress' attribute ignored}}
  [[profiles::suppress(std::init, rule: "uninit_write")]]
  std::construct_at(&a[i], 1);
}

//--- members.cpp
// no-profiles-warning@+1 {{'profiles::enforce' attribute ignored}}
[[profiles::enforce(std::init)]];

#include <memory>

#ifdef LEADING_ERROR
int leading_unrelated_error = undeclared_identifier;
// expected-error@-1 {{use of undeclared identifier 'undeclared_identifier'}}
// no-profiles-error@-2 {{use of undeclared identifier 'undeclared_identifier'}}
#endif

// R3:587: an element of a member array constructed in a constructor body
struct M1 {
  int buf [[uninit]] [4];
  int n;
  M1() : n(0) {
    std::construct_at(&buf[1], 5);
    n = buf[1];
  }
};

// R3:352: another element of the member array stays uninitialized
struct M2 {
  int buf [[uninit]] [4];
  int n;
  M2() : n(0) {
    std::construct_at(&buf[1], 5);
    n = buf[2]; // expected-error {{read of a subobject of an '[[uninit]]' object accesses uninitialized memory}}
  }
};

// R3:572, R3:1093: an element of a member array is constructed once
struct M3 {
  int buf [[uninit]] [4];
  M3() {
    std::construct_at(&buf[0], 1);
    std::construct_at(&buf[2], 1);
    std::construct_at(&buf[0], 2); // expected-error {{pointer marked '[[ref_to_uninit]]' must refer to uninitialized memory}}
    std::construct_at(&buf[2], 2); // expected-error {{pointer marked '[[ref_to_uninit]]' must refer to uninitialized memory}}
  }
};

// R3:587: an element of a marked pointer member's referent
struct Buffer {
  int *elem [[ref_to_uninit]];
  int read_constructed() {
    std::construct_at(elem + 1, 1);
    return elem[1];
  }
  int read_other() {
    std::construct_at(elem + 1, 1);
    return elem[2]; // expected-error {{read through a '[[ref_to_uninit]]' pointer or reference accesses uninitialized memory}}
  }
  // R3:572, R3:1093: and constructed once
  void ctor_twice() {
    std::construct_at(elem + 1, 1);
    std::construct_at(&elem[1], 2); // expected-error {{pointer marked '[[ref_to_uninit]]' must refer to uninitialized memory}}
  }
  // R3:682: push_back, once or twice, at variable offsets
  int n = 0;
  void push_two(int x) {
    std::construct_at(elem + n, x);
    std::construct_at(elem + n + 1, x);
    n += 2;
  }
  // R3:591: a variable offset after a known one
  void k_then_push(int x) {
    std::construct_at(elem, x);
    std::construct_at(elem + n, x); // expected-error {{pointer marked '[[ref_to_uninit]]' must refer to uninitialized memory}}
  }
};

// R3:249: a construction at a variable index into a member array in a
// constructor body is random access to it
struct M4 {
  int buf [[uninit]] [4];
  M4(int i) {
    std::construct_at(&buf[i], 1); // expected-error {{constructing an element of an '[[uninit]]' array member at an index that is not a constant initializes no element the analysis can follow}}
  }
};
template <class T, int N> struct IV {
  T buf [[uninit]] [N];
  int n = 0;
  IV(int k, const T &v) : n(k) {
    for (int i = 0; i < k; ++i)
      std::construct_at(&buf[i], v); // expected-error {{constructing an element of an '[[uninit]]' array member at an index that is not a constant initializes no element the analysis can follow}}
  }
  // In another member function, the member array is not judged by it
  void push_back(const T &x) {
    std::construct_at(&buf[n], x);
    ++n;
  }
};
template struct IV<int, 4>; // expected-note {{in instantiation of member function 'IV<int, 4>::IV' requested here}}

//--- pointers.cpp
// no-profiles-warning@+1 {{'profiles::enforce' attribute ignored}}
[[profiles::enforce(std::init)]];

#include <memory>

#ifdef LEADING_ERROR
int leading_unrelated_error = undeclared_identifier;
// expected-error@-1 {{use of undeclared identifier 'undeclared_identifier'}}
// no-profiles-error@-2 {{use of undeclared identifier 'undeclared_identifier'}}
#endif

void sink(const int *);

// R3:587-589: an element of a marked pointer's referent constructed at a
// constant offset, then read
int k_ctor_read(int *p [[ref_to_uninit]]) {
  std::construct_at(p + 2, 1);
  return p[2];
}

// R3:411: another element of the referent stays uninitialized
int k_ctor_read_other(int *p [[ref_to_uninit]]) {
  std::construct_at(p + 2, 1);
  return p[3]; // expected-error {{read through a '[[ref_to_uninit]]' pointer or reference accesses uninitialized memory}}
}

// R3:482: element 0 is the object *p names, element 1 constructed
int two_elems(int *p [[ref_to_uninit]]) {
  std::construct_at(p, 1);
  std::construct_at(p + 1, 2);
  return p[0] + p[1] + *(p + 1);
}

// R3:587: std::next names the element p + K does
int next_elem(int *p [[ref_to_uninit]]) {
  std::construct_at(std::next(p, 2), 1);
  return p[2];
}

// R3:587: an unmarked binding of a constructed element is accepted
void bind_elem(int *p [[ref_to_uninit]]) {
  std::construct_at(p + 2, 1);
  sink(&p[2]);
  sink(&p[3]); // expected-error {{pointer to uninitialized memory must be marked '[[ref_to_uninit]]'}}
}

// R3:699: fill_n(p, n) proves no element past the start initialized
int fill_n_last(int *p [[ref_to_uninit]], int n) {
  std::uninitialized_fill_n(p, n, 0);
  return p[n - 1]; // expected-error {{read through a '[[ref_to_uninit]]' pointer or reference accesses uninitialized memory}}
}

// R3:482, R3:699: after fill_n(p, n), p[0] is the object *p names; an element
// past it is not initialized but where constructed
int fill_n_start(int *p [[ref_to_uninit]], int n) {
  std::uninitialized_fill_n(p, n, 0);
  std::construct_at(p + 3, 1);
  return p[0] + p[3] + p[2]; // expected-error {{read through a '[[ref_to_uninit]]' pointer or reference accesses uninitialized memory}}
}

// R3:572, R3:1093: an element of a marked pointer's referent is constructed
// once, element 0 included
void k_ctor_twice(int *p [[ref_to_uninit]]) {
  std::construct_at(p + 1, 1);
  std::construct_at(p + 1, 2); // expected-error {{pointer marked '[[ref_to_uninit]]' must refer to uninitialized memory}}
}
void start_ctor_twice(int *p [[ref_to_uninit]]) {
  std::construct_at(p, 1);
  std::construct_at(&p[0], 2); // expected-error {{pointer marked '[[ref_to_uninit]]' must refer to uninitialized memory}}
}

// R3:410: a marked binding of a constructed element
void bind_constructed(int *p [[ref_to_uninit]]) {
  std::construct_at(p + 2, 1);
  int *q [[ref_to_uninit]] = p + 2; // expected-error {{pointer marked '[[ref_to_uninit]]' must refer to uninitialized memory}}
  int *r [[ref_to_uninit]] = p + 3;
  (void)q;
  (void)r;
}

// R3:682: a construction at a variable offset may have written any element
// and constructs none the analysis follows: an unmarked binding of the
// referent, and a construction at a constant offset after it, are accepted
void var_ctor(int *p [[ref_to_uninit]], int i) {
  std::construct_at(p + i, 1);
  sink(p);
  std::construct_at(p + 2, 1);
}

// R3:591: "double initialization? I1 could be == 2": a construction or marked
// binding at a variable offset after a construction at a known one, or after
// the referent was initialized
void k_then_var_ctor(int *p [[ref_to_uninit]], int i) {
  std::construct_at(p + 2, 1);
  std::construct_at(p + i, 1); // expected-error {{pointer marked '[[ref_to_uninit]]' must refer to uninitialized memory}}
}
void start_then_var_bind(int *p [[ref_to_uninit]], int i) {
  std::construct_at(p, 1);
  int *q [[ref_to_uninit]] = &p[i]; // expected-error {{pointer marked '[[ref_to_uninit]]' must refer to uninitialized memory}}
  (void)q;
}
void store_then_var_ctor(int *p [[ref_to_uninit]], int i) {
  *p = 1;
  std::construct_at(p + i, 1); // expected-error {{pointer marked '[[ref_to_uninit]]' must refer to uninitialized memory}}
}

// R3:415, R3:682: a construction at a variable offset into fresh memory, and
// one after another such construction or after a range credit of part of
// the referent (an append), are accepted; so is a start construction after a
// variable one (the order R3:591 does not show)
void var_ctor_twice(int *p [[ref_to_uninit]], int i, int j) {
  std::construct_at(p + i, 1);
  std::construct_at(p + j, 2);
  std::construct_at(p, 3);
}
void push_after_fill(int *p [[ref_to_uninit]], int n) {
  std::uninitialized_fill_n(p, n, 0);
  std::construct_at(p + n, 1);
  std::construct_at(p + n + 1, 2);
  int *q [[ref_to_uninit]] = p + n + 2;
  (void)q;
}
void fill4_then_push(int *p [[ref_to_uninit]], int n) {
  std::uninitialized_fill_n(p, 4, 0);
  std::construct_at(p + 4, 1);
  std::construct_at(p + n, 1);
}

// R3:415: libstdc++'s reallocation orders: the new element first, then the
// old ones around it; an append first, then the prefix
struct R {
  int v;
  R(int);
  ~R();
};
void realloc_insert(R *old, int n, int pos, const R &x) {
  R *p [[ref_to_uninit]] = static_cast<R *>(::operator new((n + 1) * sizeof(R)));
  std::construct_at(p + pos, x);
  std::uninitialized_fill(p, p + pos, x);
  std::uninitialized_fill(p + pos + 1, p + n + 1, x);
}
void realloc_append(int n, const R &x) {
  R *p [[ref_to_uninit]] = static_cast<R *>(::operator new((n + 1) * sizeof(R)));
  std::construct_at(p + n, x);
  std::uninitialized_fill_n(p, n, x);
}

// R3:587: a marked reference to an array
int ref_to_array_k(int (&r [[ref_to_uninit]])[4]) {
  std::construct_at(&r[1], 1);
  return r[1];
}

// R3:587: a pointer to either of two arrays has its own referent's elements
int either_array(bool c) {
  int a [[uninit]] [4];
  int b [[uninit]] [4];
  int *p [[ref_to_uninit]] = c ? a : b;
  std::construct_at(p + 1, 1);
  return p[1];
}

// R3:411: an element the storage a pointer refers to has no entity for is
// read by its form
int alias_lacks_element(int *p [[ref_to_uninit]]) {
  int *q [[ref_to_uninit]] = p;
  std::construct_at(q + 1, 1);
  return q[1]; // expected-error {{read through a '[[ref_to_uninit]]' pointer or reference accesses uninitialized memory}}
}

// R3:572: a destroyed element of a pointer's referent is uninitialized
struct D {
  int v;
};
int destroy_read(D *p [[ref_to_uninit]]) {
  std::construct_at(p + 1, D{1});
  std::destroy_at(p + 1);
  return p[1].v; // expected-error {{read through a '[[ref_to_uninit]]' pointer or reference accesses uninitialized memory}}
}

// R3:572: a range destroy, by an end or a count, may end every element from
// its first; a destroy of one element ends that element alone
int range_destroy_read(D *p [[ref_to_uninit]], int n) {
  std::construct_at(p + 3, D{1});
  std::destroy_n(p + 1, n);
  return p[3].v; // expected-error {{read through a '[[ref_to_uninit]]' pointer or reference accesses uninitialized memory}}
}
int one_destroy_read(D *p [[ref_to_uninit]]) {
  std::construct_at(p + 1, D{1});
  std::construct_at(p + 3, D{1});
  std::destroy_at(p + 1);
  return p[3].v;
}

// R3:572: a reseat to a fresh referent forgets the elements
int reseat_read(int *p [[ref_to_uninit]], int *q [[ref_to_uninit]]) {
  std::construct_at(p + 1, 1);
  p = q;
  return p[1]; // expected-error {{read through a '[[ref_to_uninit]]' pointer or reference accesses uninitialized memory}}
}

//--- handles.cpp
// no-profiles-warning@+1 {{'profiles::enforce' attribute ignored}}
[[profiles::enforce(std::init)]];

#include <memory>
#include <span>

#ifdef LEADING_ERROR
int leading_unrelated_error = undeclared_identifier;
// expected-error@-1 {{use of undeclared identifier 'undeclared_identifier'}}
// no-profiles-error@-2 {{use of undeclared identifier 'undeclared_identifier'}}
#endif

struct D {
  int v;
};

// R3:587: "only s[2] is initialized"
int k_ctor_read(std::span<int> s [[ref_to_uninit]]) {
  std::construct_at(&s[2], 1);
  return s[2];
}

// R3:590: "reading uninitialized? i2 could be != 2"
int k_ctor_read_var(std::span<int> s [[ref_to_uninit]], int i) {
  std::construct_at(&s[2], 1);
  return s[i]; // expected-error {{read through a '[[ref_to_uninit]]' pointer or reference accesses uninitialized memory}}
}

// R3:587: front() is element 0; an iterator at a constant offset names its
// element
int k_front_and_offset(std::span<int> s [[ref_to_uninit]]) {
  std::construct_at(&s[0], 1);
  std::construct_at(&s[1], 1);
  return s.front() + *(s.begin() + 1);
}

// R3:587: an element stays initialized after another element's destroy
int fill_destroy_read_other(std::span<D> s [[ref_to_uninit]]) {
  std::ranges::uninitialized_fill(s, D{1});
  std::destroy_at(&s[1]);
  return s[0].v;
}

// R3:572: the destroyed element is uninitialized
int fill_destroy_read_same(std::span<D> s [[ref_to_uninit]]) {
  std::ranges::uninitialized_fill(s, D{1});
  std::destroy_at(&s[1]);
  return s[1].v; // expected-error {{read through a '[[ref_to_uninit]]' pointer or reference accesses uninitialized memory}}
}

// R3:572, R3:1093: an element of a span is constructed once
void k_ctor_twice(std::span<int> s [[ref_to_uninit]]) {
  std::construct_at(&s[1], 1);
  std::construct_at(&s[1], 2); // expected-error {{pointer marked '[[ref_to_uninit]]' must refer to uninitialized memory}}
}

// R3:572, R3:1093: an element of a span filled whole holds an object
void fill_then_k_ctor(std::span<int> s [[ref_to_uninit]]) {
  std::ranges::uninitialized_fill(s, 0);
  std::construct_at(&s[0], 1); // expected-error {{pointer marked '[[ref_to_uninit]]' must refer to uninitialized memory}}
}

// R3:572: an element a range destroy to the span's end ended may be
// constructed again; one before it still holds its object
void offset_destroy_reconstruct(std::span<D> s [[ref_to_uninit]]) {
  std::ranges::uninitialized_fill(s, D{1});
  std::destroy(s.begin() + 1, s.end());
  std::construct_at(&s[3], D{2});
  std::construct_at(&s[0], D{2}); // expected-error {{pointer marked '[[ref_to_uninit]]' must refer to uninitialized memory}}
}

// R3:585-591, the span example: a construction at a variable index after one
// at a known index
void init(std::span<D> s [[ref_to_uninit]], int i1) {
  std::construct_at(&s[2], D{10});
  std::construct_at(&s[i1], D{10}); // expected-error {{pointer marked '[[ref_to_uninit]]' must refer to uninitialized memory}}
}

// R3:572, R3:1093: a whole construction of a span's or a reference's
// referent after a construction at a variable index constructs that element
// again; another variable index is not judged against it
void span_whole_after_var(std::span<int> s [[ref_to_uninit]], int i, int j) {
  std::construct_at(&s[i], 1);
  std::construct_at(&s[j], 2);
  std::ranges::uninitialized_fill(s, 0); // expected-error {{handle of type 'std::span<int>' marked '[[ref_to_uninit]]' must refer to uninitialized memory}}
}
void ref_whole_after_var(int (&r [[ref_to_uninit]])[4], int i) {
  std::construct_at(&r[i], 1);
  std::uninitialized_fill(r, r + 4, 0); // expected-error {{pointer marked '[[ref_to_uninit]]' must refer to uninitialized memory}}
}

//--- multidim.cpp
// no-profiles-warning@+1 {{'profiles::enforce' attribute ignored}}
[[profiles::enforce(std::init)]];

#include <array>
#include <memory>

#ifdef LEADING_ERROR
int leading_unrelated_error = undeclared_identifier;
// expected-error@-1 {{use of undeclared identifier 'undeclared_identifier'}}
// no-profiles-error@-2 {{use of undeclared identifier 'undeclared_identifier'}}
#endif

// R3:587: an element of a 2-D array is m[1][2], index 6 of its elements
int k_ctor_read() {
  int m [[uninit]] [3][4];
  std::construct_at(&m[1][2], 5);
  return m[1][2] + *(m[1] + 2);
}

// R3:352: the element of another row stays uninitialized
int k_ctor_read_other() {
  int m [[uninit]] [3][4];
  std::construct_at(&m[1][2], 5);
  return m[2][1]; // expected-error {{read of a subobject of an '[[uninit]]' object accesses uninitialized memory}}
}

// R3:587: a large array tracks the elements the body names
int sparse() {
  int m [[uninit]] [64][64];
  std::construct_at(&m[10][20], 5);
  return m[10][20];
}

// R3:572, R3:1093: an element of a 2-D array is constructed once, in a
// large array too
void k_ctor_twice() {
  int m [[uninit]] [3][4];
  std::construct_at(&m[1][2], 5);
  std::construct_at(&m[1][2], 6); // expected-error {{pointer marked '[[ref_to_uninit]]' must refer to uninitialized memory}}
}
void sparse_ctor_twice() {
  int m [[uninit]] [64][64];
  std::construct_at(&m[10][20], 5);
  std::construct_at(&m[10][21], 5);
  std::construct_at(&m[10][20], 6); // expected-error {{pointer marked '[[ref_to_uninit]]' must refer to uninitialized memory}}
}

// R3:198-203: a range-for whose body is a range-for storing each element of its
// row initializes the array
int nested_range_for() {
  int m [[uninit]] [3][4];
  for (auto &row : m)
    for (int &x : row)
      x = 0;
  return m[2][3];
}

// R3:198-203: the same over a std::array of std::array, and a nest of three
int nested_std_array() {
  std::array<std::array<int, 2>, 2> m [[uninit]];
  for (auto &row : m)
    for (int &x : row)
      x = 1;
  return m[1][1];
}
int nested_three() {
  int m [[uninit]] [2][3][4];
  for (auto &plane : m)
    for (auto &row : plane)
      for (int &x : row)
        x = 0;
  return m[1][2][3];
}

// R3:198-203, R3:158: a range-for constructing each row of a std::array of
// std::array through an unmarked loop variable
int arr_of_arr() {
  std::array<std::array<int, 2>, 2> m [[uninit]];
  for (auto &row : m)
    std::ranges::uninitialized_fill(row, 0);
  return m[1][1];
}

// R3:198: a range-for whose body initializes each row whole
int row_memset() {
  int m [[uninit]] [3][4];
  for (auto &row : m)
    __builtin_memset(&row, 0, sizeof row);
  return m[2][3];
}

// R3:203: an inner loop that may break does not really complete, so the outer
// loop initializes nothing
int nested_inner_break(bool c) {
  int m [[uninit]] [3][4];
  for (auto &row : m) // expected-error {{reference to uninitialized memory must be marked '[[ref_to_uninit]]'}}
    for (int &x : row) {
      x = 0;
      if (c)
        break;
    }
  return m[2][3]; // expected-error {{read of a subobject of an '[[uninit]]' object accesses uninitialized memory}}
}

// R3:203: a break of a switch statement in the inner loop leaves the switch
int nested_inner_switch(int k) {
  int m [[uninit]] [3][4];
  for (auto &row : m)
    for (int &x : row) {
      x = 0;
      switch (k) {
      case 1:
        break;
      }
    }
  return m[2][3];
}

// R3:198-203: a nest of more than four loops is not recognized
int nested_five() {
  int m [[uninit]] [2][2][2][2][2];
  for (auto &a : m) // expected-error {{reference to uninitialized memory must be marked '[[ref_to_uninit]]'}}
    for (auto &b : a)
      for (auto &c : b)
        for (auto &d : c)
          for (int &x : d)
            x = 0;
  return m[1][1][1][1][1]; // expected-error {{read of a subobject of an '[[uninit]]' object accesses uninitialized memory}}
}

//--- ranges.cpp
// no-profiles-warning@+1 {{'profiles::enforce' attribute ignored}}
[[profiles::enforce(std::init)]];

#include <algorithm>
#include <memory>
#include <span>

#ifdef LEADING_ERROR
int leading_unrelated_error = undeclared_identifier;
// expected-error@-1 {{use of undeclared identifier 'undeclared_identifier'}}
// no-profiles-error@-2 {{use of undeclared identifier 'undeclared_identifier'}}
#endif

// R3:158: a fill of the second half, then of the first, initializes every
// element; the second fill constructs elements the first did not
int halves() {
  int a [[uninit]] [4];
  std::uninitialized_fill(a + 2, a + 4, 0);
  std::uninitialized_fill(a, a + 2, 0);
  return a[0] + a[3];
}

// R3:158: the two halves in natural order
int halves_natural() {
  int a [[uninit]] [4];
  std::uninitialized_fill(a, a + 2, 0);
  std::uninitialized_fill(a + 2, a + 4, 0);
  return a[1] + a[2];
}

// R3:572: overlapping fills construct element 2 twice
void overlap() {
  int a [[uninit]] [4];
  std::uninitialized_fill(a, a + 3, 0);
  std::uninitialized_fill(a + 2, a + 4, 0); // expected-error {{pointer marked '[[ref_to_uninit]]' must refer to uninitialized memory}}
}

// R3:249, R3:591: a construction at a variable index is random access, and a
// fill after it may construct an element twice
void after_variable_ctor(int i) {
  int a [[uninit]] [4];
  std::construct_at(&a[i], 1); // expected-error {{constructing an element of an '[[uninit]]' array at an index that is not a constant initializes no element the analysis can follow}}
  std::uninitialized_fill(a, a + 2, 0); // expected-error {{pointer marked '[[ref_to_uninit]]' must refer to uninitialized memory}}
}

// R3:482: an element a counted prefix fill covers is initialized
int prefix_fill_read_in() {
  int a [[uninit]] [4];
  std::uninitialized_fill_n(a, 2, 0);
  return a[1];
}

// R3:352: an element past an interval of constant bounds is not
int past_interval() {
  int a [[uninit]] [4];
  std::uninitialized_fill(a + 1, a + 3, 0);
  return a[2] + a[3]; // expected-error {{read of a subobject of an '[[uninit]]' object accesses uninitialized memory}}
}

// R3:482: a row of a 2-D array is initialized by its fill, another row is
// not
int row_fill() {
  int m [[uninit]] [3][4];
  std::uninitialized_fill(m[1], m[1] + 4, 0);
  return m[1][3] + m[2][0]; // expected-error {{read of a subobject of an '[[uninit]]' object accesses uninitialized memory}}
}

// R3:158: a fill from the first element's address over every element
// initializes the array whole
int flat_fill(int i, int j) {
  int m [[uninit]] [3][4];
  std::uninitialized_fill(&m[0][0], &m[0][0] + 12, 0);
  return m[i][j] + m[0][0];
}
int from_elem0(int i) {
  int a [[uninit]] [4];
  std::uninitialized_fill(&a[0], &a[0] + 4, 0);
  return a[i];
}

// R3:578: an element-assigning algorithm over a prefix of constant bounds
// initializes its elements
int fill_prefix() {
  int a [[uninit]] [4];
  std::fill(a, a + 2, 0);
  return a[1] + a[2]; // expected-error {{read of a subobject of an '[[uninit]]' object accesses uninitialized memory}}
}

// R3:578: a range whose end is in other storage initializes nothing
void fill_other_end(int (&b)[4]) {
  int a [[uninit]] [4];
  std::fill(a, b + 4, 0); // expected-error {{pointer to uninitialized memory must be marked '[[ref_to_uninit]]'}}
}

// R3:482: a constant count through a marked pointer initializes the elements
// it covers; an element past them is judged by form
int fill_4_read(int *p [[ref_to_uninit]]) {
  std::uninitialized_fill_n(p, 4, 0);
  return p[3] + p[4]; // expected-error {{read through a '[[ref_to_uninit]]' pointer or reference accesses uninitialized memory}}
}

// R3:482: a prefix of a marked span from its begin()
int prefix_then_read(std::span<int> s [[ref_to_uninit]]) {
  std::uninitialized_fill(s.begin(), s.begin() + 2, 0);
  return s[1] + s[2]; // expected-error {{read through a '[[ref_to_uninit]]' pointer or reference accesses uninitialized memory}}
}

// R3:753: a marked std::unique_ptr<int[]> filled through get()
int uptr_fill_read() {
  std::unique_ptr<int[]> up [[ref_to_uninit]](new int[4]);
  std::uninitialized_fill_n(up.get(), 4, 0);
  return up[2];
}

// R3:409, R3:482: a marked pointer bound to a decayed array refers to the
// array, so a fill through it initializes the array's elements
int ptr_to_owned_read() {
  int a [[uninit]] [4];
  int *p [[ref_to_uninit]] = a;
  std::uninitialized_fill(p, p + 4, 0);
  return p[2] + a[2];
}

// R3:352: a fill of a constant prefix initializes the array in part, so
// neither a whole use of it nor a read at a variable index is accepted
void sink(const int *);
void prefix_fill_whole_use() {
  int a [[uninit]] [4];
  std::uninitialized_fill(a, a + 2, 0);
  sink(a); // expected-error {{pointer to uninitialized memory must be marked '[[ref_to_uninit]]'}}
}
int prefix_fill_var_read(int i) {
  int a [[uninit]] [4];
  std::uninitialized_fill(a, a + 2, 0);
  return a[1] + a[i]; // expected-error {{read of a subobject of an '[[uninit]]' object accesses uninitialized memory}}
}

// R3:415: a marked binding of the array, or of the rest past the prefix, may
// refer to the part the fill left uninitialized
void take(int *p [[ref_to_uninit]]);
void owned_prefix_bind() {
  int a [[uninit]] [4];
  std::uninitialized_fill(a, a + 2, 0);
  int *q [[ref_to_uninit]] = a;
  (void)q;
}
void owned_prefix_n_bind() {
  int a [[uninit]] [4];
  std::uninitialized_fill_n(a, 2, 0);
  take(a);
  take(a + 2);
}

// R3:352, R3:578: a byte writer's constant count of whole elements writes
// those elements alone
int memset_prefix() {
  int a [[uninit]] [4];
  __builtin_memset(a, 0, sizeof(int));
  return a[0] + a[3]; // expected-error {{read of a subobject of an '[[uninit]]' object accesses uninitialized memory}}
}
int memset_whole(int i) {
  int a [[uninit]] [4];
  __builtin_memset(a, 0, sizeof a);
  return a[i];
}

// R3:482: through a pointer seated at the array, the count is from the
// pointer's start
int memset_through_seat(int i) {
  int a [[uninit]] [4];
  int *p [[ref_to_uninit]] = a;
  __builtin_memset(p, 0, sizeof a);
  return a[i];
}
int memset_prefix_through_seat() {
  int a [[uninit]] [4];
  int *p [[ref_to_uninit]] = a;
  __builtin_memset(p, 0, 2 * sizeof(int));
  return a[1] + a[3]; // expected-error {{read of a subobject of an '[[uninit]]' object accesses uninitialized memory}}
}

// R3:572: elements a destroy of a constant prefix ended are constructed again
struct D2 {
  int v;
  ~D2();
};
void prefix_destroy_reconstruct() {
  D2 arr [[uninit]] [4];
  std::uninitialized_fill(arr, arr + 4, D2{1});
  std::destroy(arr, arr + 2);
  std::construct_at(&arr[0], D2{2});
  std::construct_at(&arr[1], D2{2});
}

//--- loops.cpp
// no-profiles-warning@+1 {{'profiles::enforce' attribute ignored}}
[[profiles::enforce(std::init)]];

#include <memory>

#ifdef LEADING_ERROR
int leading_unrelated_error = undeclared_identifier;
// expected-error@-1 {{use of undeclared identifier 'undeclared_identifier'}}
// no-profiles-error@-2 {{use of undeclared identifier 'undeclared_identifier'}}
#endif

struct D {
  int v;
  ~D();
};
void sink(const int *);

// R3:782: a counted construct loop through a marked local pointer initializes
// its referent; a construction at its start then constructs element 0 again
int marked_local_loop(int n) {
  int *p [[ref_to_uninit]] = new int[8];
  for (int i = 0; i < n; ++i)
    std::construct_at(p + i, i);
  int r = *p;
  std::construct_at(p, 1); // expected-error {{pointer marked '[[ref_to_uninit]]' must refer to uninitialized memory}}
  return r;
}

// R3:578: a counted store loop through a marked pointer parameter
int marked_store_loop(int *p [[ref_to_uninit]], int n) {
  for (int i = 0; i < n; ++i)
    p[i] = i;
  return *p;
}

// R3:782: a counted construct loop through a marked pointer parameter
int fill_marked(int *p [[ref_to_uninit]], int n) {
  for (int i = 0; i < n; ++i)
    std::construct_at(p + i, i);
  return *p;
}

// R3:578: the store and the construction may name the element as *(p + i)
// and &p[i]
int element_forms(int *p [[ref_to_uninit]], int *q [[ref_to_uninit]], int n) {
  for (int i = 0; i != n; i++)
    *(p + i) = i;
  for (int i = 0; i < n; i += 1)
    std::construct_at(&q[i], i);
  return *p + *q;
}

// R3:782: an index declared 0 right before the loop
template <class T> T my_fill_idx(T *p [[ref_to_uninit]], int n, const T &v) {
  int i = 0;
  for (; i < n; ++i)
    std::construct_at(p + i, v);
  return *p;
}
template D my_fill_idx(D *, int, const D &);

// R3:782: a loop over a marked pointer member of the current object whose body
// is its first statement alone
struct Buf {
  int *elem [[ref_to_uninit]];
  int n;
  Buf(int *p [[ref_to_uninit]], int k) : elem(p), n(k) {}
  int fill_read() {
    for (int i = 0; i < n; ++i)
      std::construct_at(elem + i, i);
    return *elem;
  }
  // R3:205: a member's loop body that does more is not recognized
  int fill_more(int k) {
    for (int i = 0; i < n; ++i) {
      std::construct_at(this->elem + i, i);
      sink(&k);
    }
    return *elem; // expected-error {{read through a '[[ref_to_uninit]]' pointer or reference accesses uninitialized memory}}
  }
};

// R3:782: the credit is of what the pointer refers to at the loop
int reseat_after(int *p [[ref_to_uninit]], int *q [[ref_to_uninit]], int n) {
  for (int i = 0; i < n; ++i)
    p[i] = i;
  p = q;
  return *p; // expected-error {{read through a '[[ref_to_uninit]]' pointer or reference accesses uninitialized memory}}
}
int reseat_before(int *p [[ref_to_uninit]], int *q [[ref_to_uninit]], int n) {
  p = q;
  for (int i = 0; i < n; ++i)
    p[i] = i;
  return *q;
}

// R3:205: loops that skip elements are not recognized: a stride of 2, a start
// of 1, <=, an index used before the loop, and a break
int stride_two(int *p [[ref_to_uninit]], int n) {
  for (int i = 0; i < n; i += 2)
    p[i] = i;
  return *p; // expected-error {{read through a '[[ref_to_uninit]]' pointer or reference accesses uninitialized memory}}
}
int start_one(int *p [[ref_to_uninit]], int n) {
  for (int i = 1; i < n; ++i)
    p[i] = i;
  return *p; // expected-error {{read through a '[[ref_to_uninit]]' pointer or reference accesses uninitialized memory}}
}
int less_equal(int *p [[ref_to_uninit]], int n) {
  for (int i = 0; i <= n; ++i)
    p[i] = i;
  return *p; // expected-error {{read through a '[[ref_to_uninit]]' pointer or reference accesses uninitialized memory}}
}
int index_used_before(int *p [[ref_to_uninit]], int n) {
  int i = 0;
  sink(&i);
  for (; i < n; ++i)
    p[i] = i;
  return *p; // expected-error {{read through a '[[ref_to_uninit]]' pointer or reference accesses uninitialized memory}}
}
int break_out(int *p [[ref_to_uninit]], int n, bool c) {
  for (int i = 0; i < n; ++i) {
    p[i] = i;
    if (c)
      break;
  }
  return *p; // expected-error {{read through a '[[ref_to_uninit]]' pointer or reference accesses uninitialized memory}}
}

// R3:782: a body naming the pointer after its first statement is not
// recognized
int names_pointer_again(int *p [[ref_to_uninit]], int n) {
  for (int i = 0; i < n; ++i) {
    p[i] = i;
    (void)p;
  }
  return *p; // expected-error {{read through a '[[ref_to_uninit]]' pointer or reference accesses uninitialized memory}}
}

// R3:205-213, R3:249: a counted loop over an [[uninit]] array is not
// recognized, and its constructions are random access
int array_loop() {
  int a [[uninit]] [4];
  for (int i = 0; i < 4; ++i)
    std::construct_at(&a[i], i); // expected-error {{constructing an element of an '[[uninit]]' array at an index that is not a constant initializes no element the analysis can follow}}
  return a[0]; // expected-error {{read of a subobject of an '[[uninit]]' object accesses uninitialized memory}}
}

// R3:572, R3:1093: a recognized loop's first statement is judged once, as a
// construction from the pointer's start: a second loop constructs every
// element again
void fill_marked_twice(int *p [[ref_to_uninit]], int n) {
  for (int i = 0; i < n; ++i)
    std::construct_at(p + i, i);
  for (int i = 0; i < n; ++i)
    std::construct_at(p + i, i); // expected-error {{pointer marked '[[ref_to_uninit]]' must refer to uninitialized memory}}
}
void store_then_loop(int *p [[ref_to_uninit]], int n) {
  *p = 1;
  for (int i = 0; i < n; ++i)
    std::construct_at(&p[i], i); // expected-error {{pointer marked '[[ref_to_uninit]]' must refer to uninitialized memory}}
}
void fill_n_then_loop(int *p [[ref_to_uninit]], int n) {
  std::uninitialized_fill_n(p, n, 0);
  for (int i = 0; i < n; ++i)
    std::construct_at(p + i, i); // expected-error {{pointer marked '[[ref_to_uninit]]' must refer to uninitialized memory}}
}
struct Twice {
  int *elem [[ref_to_uninit]];
  int n;
  void fill() {
    for (int i = 0; i < n; ++i)
      std::construct_at(elem + i, i);
    for (int i = 0; i < n; ++i)
      std::construct_at(elem + i, i); // expected-error {{pointer marked '[[ref_to_uninit]]' must refer to uninitialized memory}}
  }
};

// R3:591: an unrecognized construct loop after a construction at the start
void loop_unrec(int *p [[ref_to_uninit]], int n) {
  std::construct_at(p, 0);
  for (int i = 1; i < n; ++i)
    std::construct_at(p + i, 1); // expected-error {{pointer marked '[[ref_to_uninit]]' must refer to uninitialized memory}}
}

// R3:245: a loop of unknown bound through a marked pointer to an array leaves
// the array uninitialized at its scope exit
void through_ptr(int k) {
  D buf [[uninit]] [4]; // expected-note {{'buf' is destroyed at the end of its scope}}
  D *p [[ref_to_uninit]] = buf;
  for (int i = 0; i < k; ++i)
    std::construct_at(p + i, D{1});
} // expected-error {{uninitialized storage is destroyed by its scope-exit destructor}}

// R3:572: a counted destroy loop through a marked pointer parameter destroys
// its referent, which a fill then constructs again
void destroy_loop_refill_ptr(D *p [[ref_to_uninit]], int n) {
  std::uninitialized_fill_n(p, n, D{1});
  for (int i = 0; i < n; ++i)
    std::destroy_at(p + i);
  std::uninitialized_fill_n(p, n, D{2});
}

// R3:572: the element may be named as &p[i], and destroyed by its destructor
void destroy_loop_forms(D *p [[ref_to_uninit]], D *q [[ref_to_uninit]],
                        int n) {
  std::uninitialized_fill_n(p, n, D{1});
  std::uninitialized_fill_n(q, n, D{1});
  for (int i = 0; i < n; ++i)
    std::destroy_at(&p[i]);
  for (int i = 0; i != n; i++)
    q[i].~D();
  std::uninitialized_fill_n(p, n, D{2});
  std::uninitialized_fill_n(q, n, D{2});
}

// R3:572: what a destroy loop destroyed is not read
int destroy_loop_read(D *p [[ref_to_uninit]], int n) {
  std::uninitialized_fill_n(p, n, D{1});
  for (int i = 0; i < n; ++i)
    std::destroy_at(p + i);
  return p->v; // expected-error {{read through a '[[ref_to_uninit]]' pointer or reference accesses uninitialized memory}}
}

// R3:1094: a destroy loop over a marked pointer member, then a destroy of its
// start, destroys element 0 twice
struct Vec {
  D *elem [[ref_to_uninit]];
  int n;
  void clear_then_start() {
    for (int i = 0; i < n; ++i)
      std::destroy_at(elem + i);
    std::destroy_at(elem); // expected-error {{storage already destroyed is destroyed again by a '[[now_uninit]]' function}}
  }
  void clear_by_destructor_then_start() {
    for (int i = 0; i < n; ++i)
      (elem + i)->~D();
    std::destroy_at(elem); // expected-error {{storage already destroyed is destroyed again by a '[[now_uninit]]' function}}
  }
};

// R3:205-213: a counted destroy loop over an [[uninit]] array is not
// recognized
void array_destroy_loop() {
  D a [[uninit]] [3];
  std::uninitialized_fill(a, a + 3, D{1});
  for (int i = 0; i < 3; ++i)
    std::destroy_at(&a[i]);
  std::uninitialized_fill(a, a + 3, D{2}); // expected-error {{pointer marked '[[ref_to_uninit]]' must refer to uninitialized memory}}
}

// R3:205, R3:249: aar7 written with std::construct_at: each construction is
// random access
int aar7_ctor() {
  int a [[uninit]] [10];
  for (int x = 0; x < 10; x += 2)
    std::construct_at(&a[x], 2); // expected-error {{constructing an element of an '[[uninit]]' array at an index that is not a constant initializes no element the analysis can follow}}
  for (int x = 1; x < 10; x += 2)
    std::construct_at(&a[x], 1); // expected-error {{constructing an element of an '[[uninit]]' array at an index that is not a constant initializes no element the analysis can follow}}
  return a[0]; // expected-error {{read of a subobject of an '[[uninit]]' object accesses uninitialized memory}}
}

// R3:205, R3:249: a reverse loop or a nest of counted loops over an
// [[uninit]] array constructs at a variable index
void reverse_loop() {
  D a [[uninit]] [4];
  for (int i = 3; i >= 0; --i)
    std::construct_at(&a[i], D{1}); // expected-error {{constructing an element of an '[[uninit]]' array at an index that is not a constant initializes no element the analysis can follow}}
}
int nested_counted() {
  int m [[uninit]] [3][4];
  for (int i = 0; i < 3; ++i)
    for (int j = 0; j < 4; ++j)
      std::construct_at(&m[i][j], 0); // expected-error {{constructing an element of an '[[uninit]]' array at an index that is not a constant initializes no element the analysis can follow}}
  return m[1][1]; // expected-error {{read of a subobject of an '[[uninit]]' object accesses uninitialized memory}}
}

//--- destroys.cpp
// no-profiles-warning@+1 {{'profiles::enforce' attribute ignored}}
[[profiles::enforce(std::init)]];

#include <array>
#include <memory>
#include <span>

#ifdef LEADING_ERROR
int leading_unrelated_error = undeclared_identifier;
// expected-error@-1 {{use of undeclared identifier 'undeclared_identifier'}}
// no-profiles-error@-2 {{use of undeclared identifier 'undeclared_identifier'}}
#endif

struct D {
  int v;
  ~D();
};

// R3:572, R3:1094: every element constructed again after a whole destroy;
// the scope exit destroys each once
void whole_destroy_then_elems() {
  D a [[uninit]] [2];
  std::uninitialized_fill(a, a + 2, D{1});
  std::destroy(a, a + 2);
  std::construct_at(&a[0], D{2});
  std::construct_at(&a[1], D{3});
}

// R3:1094: one element constructed again after a whole destroy; the scope
// exit destroys the other again
void whole_destroy_then_one() {
  D a [[uninit]] [2]; // expected-note {{'a' is destroyed at the end of its scope}}
  std::uninitialized_fill(a, a + 2, D{1});
  std::destroy(a, a + 2);
  std::construct_at(&a[0], D{2});
} // expected-error {{storage already destroyed is destroyed again by its scope-exit destructor}}

// R3:572: an element destroyed after a whole fill is constructed again; the
// other stays initialized
int destroy_reconstruct() {
  D a [[uninit]] [2];
  std::uninitialized_fill(a, a + 2, D{1});
  std::destroy_at(&a[1]);
  int r = a[0].v;
  std::construct_at(&a[1], D{2});
  return r;
}

// R3:572: an element of a std::array constructed again after its destroy
void class_elems() {
  std::array<D, 2> a [[uninit]];
  std::construct_at(a.data(), D{1});
  std::construct_at(a.data() + 1, D{2});
  std::destroy_at(a.data() + 1);
  std::construct_at(a.data() + 1, D{3});
}

// R3:572: the elements a range destroy of constant bounds ends are
// constructed again
void offset_range_destroy_reconstruct() {
  D a [[uninit]] [4];
  std::uninitialized_fill(a, a + 4, D{1});
  std::destroy(a + 1, a + 4);
  std::construct_at(&a[3], D{2});
  std::construct_at(&a[1], D{2});
  std::construct_at(&a[2], D{2});
}

// R3:572: a counted destroy ends the elements it counts; the element past
// them still holds its object
void counted_destroy_reconstruct() {
  D a [[uninit]] [4];
  std::uninitialized_fill(a, a + 4, D{1});
  std::destroy_n(a + 1, 2);
  std::construct_at(&a[2], D{2});
  std::construct_at(&a[3], D{2}); // expected-error {{pointer marked '[[ref_to_uninit]]' must refer to uninitialized memory}}
  std::construct_at(&a[1], D{2});
}

// R3:572: a destroy of a count the analysis does not see may leave an
// element alive
void open_destroy_reconstruct(int n) {
  D a [[uninit]] [4];
  std::uninitialized_fill(a, a + 4, D{1});
  std::destroy_n(a + 1, n);
  std::construct_at(&a[2], D{2}); // expected-error {{pointer marked '[[ref_to_uninit]]' must refer to uninitialized memory}}
}

// R3:608: an element of a marked span destroyed through data() leaves the
// span initialized but for that element: a read at a variable index may
// read it
int span_data_destroy_read(std::span<D> s [[ref_to_uninit]], int i) {
  std::ranges::uninitialized_fill(s, D{1});
  std::destroy_at(s.data() + 1);
  return s[0].v + s[i].v; // expected-error {{read through a '[[ref_to_uninit]]' pointer or reference accesses uninitialized memory}}
}

// R3:591: a construction at a variable index into an array that holds
// objects; a construction of the destroyed element after it is not judged
// against it
void destroy_then_var_ctor(int i) {
  D a [[uninit]] [3];
  std::uninitialized_fill(a, a + 3, D{1});
  std::destroy_at(&a[1]);
  std::construct_at(&a[i], D{2}); // expected-error {{pointer marked '[[ref_to_uninit]]' must refer to uninitialized memory}}
  std::construct_at(&a[1], D{3});
}

// R3:572: a read of an element after its destroy
int read_after_elem_destroy() {
  D a [[uninit]] [2];
  std::uninitialized_fill(a, a + 2, D{1});
  std::destroy_at(&a[1]);
  int r = a[1].v; // expected-error {{read of a subobject of an '[[uninit]]' object accesses uninitialized memory}}
  std::construct_at(&a[1], D{2});
  return r + a[0].v;
}

// R3:608's reason, R3:591's: after a destroy at a variable index, a destroy
// and a construction at a constant index are not judged against it
void var_then_k_destroy(int i) {
  D a [[uninit]] [3];
  std::uninitialized_fill(a, a + 3, D{1});
  std::destroy_at(&a[i]);
  std::destroy_at(&a[1]);
  std::construct_at(&a[i], D{2}); // expected-error {{pointer marked '[[ref_to_uninit]]' must refer to uninitialized memory}}
  std::construct_at(&a[1], D{2});
}

// R3:572: the elements a range destroy to the array's end ended may be
// constructed again; one before it still holds its object
void to_end_destroy_reconstruct() {
  D a [[uninit]] [4];
  std::uninitialized_fill(a, a + 4, D{1});
  std::destroy(a + 2, std::end(a));
  std::construct_at(&a[3], D{2});
  std::construct_at(&a[2], D{2});
  std::construct_at(&a[1], D{2}); // expected-error {{pointer marked '[[ref_to_uninit]]' must refer to uninitialized memory}}
}

// R3:572, R3:1094: an element of a std::array destroyed twice
void class_elems_twice() {
  std::array<D, 2> a [[uninit]];
  std::construct_at(a.data(), D{1});
  std::construct_at(a.data() + 1, D{2});
  std::destroy_at(a.data() + 1);
  std::destroy_at(a.data() + 1); // expected-error {{storage already destroyed is destroyed again by a '[[now_uninit]]' function}}
  std::construct_at(a.data() + 1, D{3});
}

// R3:85, R3:1094: the scope exit destroys an element never constructed
void some_elems() {
  D a [[uninit]] [2]; // expected-note {{'a' is destroyed at the end of its scope}}
  std::construct_at(&a[0], D{1});
} // expected-error {{uninitialized storage is destroyed by its scope-exit destructor}}

// R3:245, R3:1095: an element constructed on one path only
void some_path_elem(bool c) {
  D a [[uninit]] [2]; // expected-note {{'a' is destroyed at the end of its scope}}
  if (c)
    std::construct_at(&a[0], D{1});
  std::construct_at(&a[1], D{2});
} // expected-error {{uninitialized storage is destroyed by its scope-exit destructor}}

// R3:572, R3:1094: an element destroyed twice after a whole fill
void k_destroy_twice() {
  D a [[uninit]] [2];
  std::uninitialized_fill(a, a + 2, D{1});
  std::destroy_at(&a[1]);
  std::destroy_at(&a[1]); // expected-error {{storage already destroyed is destroyed again by a '[[now_uninit]]' function}}
  std::construct_at(&a[1], D{2});
}

// R3:608: a destroy at a variable index after one at a constant index may
// destroy it again, and so does the scope exit
void k_then_var_destroy(int i) {
  D a [[uninit]] [3]; // expected-note {{'a' is destroyed at the end of its scope}}
  std::uninitialized_fill(a, a + 3, D{1});
  std::destroy_at(&a[2]);
  std::destroy_at(&a[i]); // expected-error {{storage already destroyed is destroyed again by a '[[now_uninit]]' function}}
} // expected-error {{storage already destroyed is destroyed again by its scope-exit destructor}}

// R3:1094: the scope exit after a destroy at a variable index destroys that
// element again
void var_destroy_then_whole(int i) {
  D a [[uninit]] [3]; // expected-note {{'a' is destroyed at the end of its scope}}
  std::uninitialized_fill(a, a + 3, D{1});
  std::destroy_at(&a[i]);
} // expected-error {{storage already destroyed is destroyed again by its scope-exit destructor}}

// R3:591's reason: a construction after a destroy at a variable index may
// construct that element again, so the scope exit is not judged against it
void var_destroy_var_ctor(int i, int j) {
  D a [[uninit]] [3];
  std::uninitialized_fill(a, a + 3, D{1});
  std::destroy_at(&a[i]);
  std::construct_at(&a[j], D{2}); // expected-error {{pointer marked '[[ref_to_uninit]]' must refer to uninitialized memory}}
}

// R3:1094: a counted destroy loop over an [[uninit]] array, then the scope
// exit
void destroy_loop() {
  D a [[uninit]] [3]; // expected-note {{'a' is destroyed at the end of its scope}}
  std::uninitialized_fill(a, a + 3, D{1});
  for (int i = 0; i < 3; ++i)
    std::destroy_at(&a[i]);
} // expected-error {{storage already destroyed is destroyed again by its scope-exit destructor}}

// R3:572: a reverse destroy loop over a filled [[uninit]] array, then a
// whole fill
void reverse_destroy_loop() {
  D a [[uninit]] [3];
  std::uninitialized_fill(a, a + 3, D{1});
  for (int i = 2; i >= 0; --i)
    std::destroy_at(&a[i]);
  std::uninitialized_fill(a, a + 3, D{2}); // expected-error {{pointer marked '[[ref_to_uninit]]' must refer to uninitialized memory}}
}

// R3:245: an unrecognized construction loop leaves elements uninitialized on
// a path at the scope exit
void loop_unrec() {
  D a [[uninit]] [4]; // expected-note {{'a' is destroyed at the end of its scope}}
  std::construct_at(&a[0], D{0});
  for (int i = 1; i < 4; ++i)
    std::construct_at(&a[i], D{1}); // expected-error {{pointer marked '[[ref_to_uninit]]' must refer to uninitialized memory}}
} // expected-error {{uninitialized storage is destroyed by its scope-exit destructor}}

// R3:483, R3:85: an element of a marked pointer's referent the body never
// constructed is destroyed, then destroyed again
void ptr_k_destroy_twice(D *p [[ref_to_uninit]]) {
  std::destroy_at(p + 1); // expected-error {{uninitialized storage is destroyed by a '[[now_uninit]]' function}}
  std::destroy_at(p + 1); // expected-error {{storage already destroyed is destroyed again by a '[[now_uninit]]' function}}
}
void ptr_dtor_twice(D *p [[ref_to_uninit]]) {
  std::construct_at(p + 1, D{1});
  p[1].~D();
  p[1].~D(); // expected-error {{storage already destroyed is destroyed again by a destructor call}}
}

// R3:608: a destroy at a variable offset after one at a constant offset
void ptr_k_then_var_destroy(D *p [[ref_to_uninit]], int i) {
  std::destroy_at(p + 2); // expected-error {{uninitialized storage is destroyed by a '[[now_uninit]]' function}}
  std::destroy_at(p + i); // expected-error {{storage already destroyed is destroyed again by a '[[now_uninit]]' function}}
}

// R3:483, R3:85: a destroy at a variable offset of a fresh marked referent
void ptr_var_destroy_fresh(D *p [[ref_to_uninit]], int i) {
  std::destroy_at(p + i); // expected-error {{uninitialized storage is destroyed by a '[[now_uninit]]' function}}
}

// R3:572: a constructed element destroyed, and one past a constructed one
// destroyed at a variable offset that may name it
void ptr_ctor_destroy(D *p [[ref_to_uninit]], int i) {
  std::construct_at(p + 1, D{1});
  std::destroy_at(p + 1);
  std::construct_at(p + 1, D{1});
  std::destroy_at(p + i);
}

// R3:1094: a destroy of a constant count after an element's destroy
void ptr_k_then_whole(D *p [[ref_to_uninit]]) {
  std::uninitialized_fill_n(p, 4, D{1});
  std::destroy_at(p + 1);
  std::destroy_n(p, 4); // expected-error {{storage already destroyed is destroyed again by a '[[now_uninit]]' function}}
}

// R3:572: elements past a range destroy of constant bounds constructed again
void ptr_range_destroy(D *p [[ref_to_uninit]]) {
  std::uninitialized_fill_n(p, 4, D{1});
  std::destroy(p + 1, p + 4);
  std::construct_at(p + 3, D{2});
}

// R3:572, R3:1094: a span element destroyed and constructed again, then the
// whole destroy
void span_k_then_whole(std::span<D> s [[ref_to_uninit]]) {
  std::ranges::uninitialized_fill(s, D{1});
  std::destroy_at(&s[1]);
  std::construct_at(&s[1], D{2});
  std::destroy(s.begin(), s.end());
}
void span_k_destroy_twice(std::span<D> s [[ref_to_uninit]]) {
  std::destroy_at(&s[1]); // expected-error {{uninitialized storage is destroyed by a '[[now_uninit]]' function}}
  std::destroy_at(&s[1]); // expected-error {{storage already destroyed is destroyed again by a '[[now_uninit]]' function}}
}

// R3:483, R3:85 against KG-M39: a marked pointer member's entry assertion is
// no evidence for a destroy; R3:608's reason in the order it does not state
// is not judged
struct Vec {
  D *elem [[ref_to_uninit]];
  int n;
  void pop_back() {
    --n;
    std::destroy_at(elem + n);
  }
  void pop_two() {
    std::destroy_at(elem + n - 1);
    std::destroy_at(elem + n - 1);
  }
};

// R3:572: destroys of disjoint elements are no double destruction: the start
// object, then the element after it; a counted prefix, then the rest
void disjoint_destroys(D *p [[ref_to_uninit]],
                       std::span<D> s [[ref_to_uninit]]) {
  std::construct_at(p, D{1});
  std::construct_at(p + 1, D{1});
  std::destroy_at(p);
  std::destroy_at(p + 1);
  std::ranges::uninitialized_fill(s, D{1});
  std::destroy_n(s.begin(), 1);
  std::destroy(s.begin() + 1, s.end());
}

// R3:1094: an object of another type in a byte buffer is judged by the buffer
void byte_buffer_object() {
  alignas(D) unsigned char buf [[uninit]] [sizeof(D)];
  std::construct_at((D *)buf, D{1});
  std::destroy_at((D *)buf);
}

//--- lifecycle.cpp
// no-profiles-warning@+1 {{'profiles::enforce' attribute ignored}}
[[profiles::enforce(std::init)]];

#include <memory>

#ifdef LEADING_ERROR
int leading_unrelated_error = undeclared_identifier;
// expected-error@-1 {{use of undeclared identifier 'undeclared_identifier'}}
// no-profiles-error@-2 {{use of undeclared identifier 'undeclared_identifier'}}
#endif

struct E {
  int v = 0;
  ~E();
};
void sink(const E *);

// R3:572: an element of a local array destroyed and constructed again
void replace_one() {
  E arr[4];
  std::destroy_at(&arr[1]);
  std::construct_at(&arr[1], E{});
}

// R3:572, R3:1094: an element of a local array destroyed twice
void local_elem_destroy_twice() {
  E arr[4];
  std::destroy_at(&arr[1]);
  std::destroy_at(&arr[1]); // expected-error {{storage already destroyed is destroyed again by a '[[now_uninit]]' function}}
  std::construct_at(&arr[1], E{});
}

// R3:572, R3:24: a read of a destroyed element of a local array; another
// element still holds its object
int local_elem_read_destroyed() {
  E arr[4];
  std::destroy_at(&arr[1]);
  int r = arr[1].v + arr[0].v; // expected-error {{read of a subobject of uninitialized storage accesses uninitialized memory}}
  std::construct_at(&arr[1], E{});
  return r;
}

// R3:1094: the scope exit destroys again an element destroyed before it
void local_elem_destroy_exit() {
  E arr[4]; // expected-note {{'arr' is destroyed at the end of its scope}}
  std::destroy_at(&arr[1]);
} // expected-error {{storage already destroyed is destroyed again by its scope-exit destructor}}

// R3:572, R3:1092: every element constructed again after a whole destroy
// makes the array whole
void whole_destroy_then_elems() {
  E arr[4]{};
  std::destroy(arr, arr + 4);
  std::construct_at(&arr[0], E{});
  std::construct_at(&arr[1], E{});
  std::construct_at(&arr[2], E{});
  std::construct_at(&arr[3], E{});
  sink(arr);
}

// R3:572: a whole use after an element's destroy is judged by the array's
// own state, live from its declaration
void whole_use_after_destroy() {
  E arr[4];
  std::destroy_at(&arr[1]);
  sink(arr);
  std::construct_at(&arr[1], E{});
}

// R3:572: an element of a local array holds its object until destroyed
void construct_live_elem() {
  E arr[4];
  std::construct_at(&arr[1], E{}); // expected-error {{pointer marked '[[ref_to_uninit]]' must refer to uninitialized memory}}
}

// R3:572: an element at a variable index is judged by form
void replace_var(int i) {
  E arr[4];
  std::destroy_at(&arr[i]);
  std::construct_at(&arr[i], E{}); // expected-error {{pointer marked '[[ref_to_uninit]]' must refer to uninitialized memory}}
}

//--- std-array.cpp
// no-profiles-warning@+1 {{'profiles::enforce' attribute ignored}}
[[profiles::enforce(std::init)]];

#include <array>
#include <memory>

#ifdef LEADING_ERROR
int leading_unrelated_error = undeclared_identifier;
// expected-error@-1 {{use of undeclared identifier 'undeclared_identifier'}}
// no-profiles-error@-2 {{use of undeclared identifier 'undeclared_identifier'}}
#endif

struct D {
  int v;
};

// R3:587: operator[] designates an element of a std::array
int k_ctor_read() {
  std::array<int, 4> a [[uninit]];
  std::construct_at(&a[2], 10);
  return a[2];
}

// R3:587: data() + K designates the element operator[] reads
int k_ctor_data() {
  std::array<int, 4> a [[uninit]];
  std::construct_at(a.data() + 2, 10);
  return a[2];
}

// R3:587: at() designates an element too
int std_array_at() {
  std::array<int, 4> a [[uninit]];
  std::construct_at(&a.at(1), 1);
  return a.at(1);
}

// R3:352: another element stays uninitialized
int k_ctor_read_other() {
  std::array<int, 4> a [[uninit]];
  std::construct_at(&a[2], 10);
  return a[1]; // expected-error {{read of a subobject of an '[[uninit]]' object accesses uninitialized memory}}
}

// R3:590: a variable index may name another element
int k_ctor_read_var(int i) {
  std::array<int, 4> a [[uninit]];
  std::construct_at(&a[2], 10);
  return a[i]; // expected-error {{read of a subobject of an '[[uninit]]' object accesses uninitialized memory}}
}

// R3:579: elements of a class type constructed one by one
int class_elems() {
  std::array<D, 2> a [[uninit]];
  std::construct_at(a.data(), D{1});
  std::construct_at(a.data() + 1, D{2});
  return a[0].v + a[1].v;
}

// R3:587: an element of a std::array a marked pointer refers to is part of
// its start object
int through_pointer(std::array<int, 4> *pa [[ref_to_uninit]]) {
  std::construct_at(pa);
  return (*pa)[1] + pa->at(2);
}

// R3:587: an element of a std::array a marked reference refers to
int through_reference(std::array<int, 4> &r [[ref_to_uninit]]) {
  std::construct_at(&r[1], 1);
  return r[1] + r[2]; // expected-error {{read through a '[[ref_to_uninit]]' pointer or reference accesses uninitialized memory}}
}

// R3:572, R3:1093: an element of a std::array is constructed once, also
// through a marked reference
void k_ctor_twice() {
  std::array<int, 4> a [[uninit]];
  std::construct_at(a.data() + 1, 1);
  std::construct_at(&a[1], 2); // expected-error {{pointer marked '[[ref_to_uninit]]' must refer to uninitialized memory}}
}
void ref_ctor_twice(std::array<int, 4> &r [[ref_to_uninit]]) {
  std::construct_at(&r[1], 1);
  std::construct_at(&r[1], 2); // expected-error {{pointer marked '[[ref_to_uninit]]' must refer to uninitialized memory}}
}

// R3:1033: a default member initializer reads the element before any
// constructor body
struct Defaulted {
  std::array<int, 4> arr [[uninit]];
  int v = arr[0]; // expected-error {{read of a subobject of an '[[uninit]]' object accesses uninitialized memory}}
  Defaulted() {}
};

// R3:249: a construction at a variable index into an [[uninit]] std::array
// is random access to it
void var_ctor(int i) {
  std::array<int, 4> a [[uninit]];
  std::construct_at(a.data() + i, 1); // expected-error {{constructing an element of an '[[uninit]]' 'std::array' at an index that is not a constant initializes no element the analysis can follow}}
}

//--- seated.cpp
// no-profiles-warning@+1 {{'profiles::enforce' attribute ignored}}
[[profiles::enforce(std::init)]];

#include <array>
#include <iterator>
#include <memory>
#include <span>

#ifdef LEADING_ERROR
int leading_unrelated_error = undeclared_identifier;
// expected-error@-1 {{use of undeclared identifier 'undeclared_identifier'}}
// no-profiles-error@-2 {{use of undeclared identifier 'undeclared_identifier'}}
#endif

struct D {
  int v;
  ~D();
};
struct E {
  int v = 0;
  ~E();
};
void sink(const int *);

// R3:409, R3:482: a pointer bound to a decayed array refers to the array; a
// store through it initializes element 0 alone
int store_through() {
  int a [[uninit]] [4];
  int *p [[ref_to_uninit]] = a;
  *p = 5;
  return a[0] + a[1]; // expected-error {{read of a subobject of an '[[uninit]]' object accesses uninitialized memory}}
}

// R3:581, R3:1093: an element constructed through the pointer is not
// constructed again by its name
void ctor_twice_named() {
  int a [[uninit]] [4];
  int *p [[ref_to_uninit]] = a;
  std::construct_at(p, 1);
  std::construct_at(&a[0], 2); // expected-error {{pointer marked '[[ref_to_uninit]]' must refer to uninitialized memory}}
}

// R3:482: *p is a[0], constructed by its name
int ctor_named_read_through() {
  int a [[uninit]] [4];
  int *p [[ref_to_uninit]] = a;
  std::construct_at(&a[0], 1);
  return *p;
}

// R3:409, R3:590: std::begin seats the pointer; a store through it
// initializes element 0, not the array a variable index reads
int begin_store_var(int i) {
  int a [[uninit]] [4];
  int *p [[ref_to_uninit]] = std::begin(a);
  *p = 5;
  return a[i]; // expected-error {{read of a subobject of an '[[uninit]]' object accesses uninitialized memory}}
}

// R3:482: a construction through a pointer std::begin seats, then a read
// through it
int begin_ctor_read() {
  int a [[uninit]] [4];
  int *p [[ref_to_uninit]] = std::begin(a);
  std::construct_at(p, 1);
  return *p;
}

// R3:587: &a[0] seats the pointer; a construction at a constant offset
// through it initializes that element of the array
int elem0_offset() {
  int a [[uninit]] [4];
  int *p [[ref_to_uninit]] = &a[0];
  std::construct_at(p + 2, 1);
  return a[2];
}

// R3:409: a store p = a seats the pointer too
int reseat_to_array(int *q [[ref_to_uninit]]) {
  int a [[uninit]] [4];
  int *p [[ref_to_uninit]] = q;
  p = a;
  std::construct_at(p + 2, 1);
  return a[2];
}

// R3:1094: an array of a class type constructed element by element through
// the pointer is destroyed whole at its scope exit
void class_all_through() {
  D buf [[uninit]] [2];
  D *p [[ref_to_uninit]] = buf;
  std::construct_at(p, D{1});
  std::construct_at(p + 1, D{1});
}

// R3:245, R3:85: an element never constructed through the pointer is
// destroyed at the scope exit
void class_start_through() {
  D buf [[uninit]] [2]; // expected-note {{'buf' is destroyed at the end of its scope}}
  D *p [[ref_to_uninit]] = buf;
  std::construct_at(p, D{1});
} // expected-error {{uninitialized storage is destroyed by its scope-exit destructor}}

// R3:572: an element destroyed through the pointer is constructed again by
// its name
void class_destroy_through() {
  D buf [[uninit]] [2];
  D *p [[ref_to_uninit]] = buf;
  std::uninitialized_fill(p, p + 2, D{1});
  std::destroy_at(p);
  std::construct_at(&buf[0], D{2});
}

// R3:85, R3:1094: an element destroyed by its name is not destroyed again
// through the pointer
void class_destroy_twice() {
  D buf [[uninit]] [2];
  D *p [[ref_to_uninit]] = buf;
  std::uninitialized_fill(buf, buf + 2, D{1});
  std::destroy_at(&buf[0]);
  std::destroy_at(p); // expected-error {{storage already destroyed is destroyed again by a '[[now_uninit]]' function}}
  std::construct_at(&buf[0], D{2});
}

// R3:1094: an element destroyed through the pointer and not constructed
// again is destroyed again at the scope exit
void class_destroy_through_unrebuilt() {
  D buf [[uninit]] [2]; // expected-note {{'buf' is destroyed at the end of its scope}}
  D *p [[ref_to_uninit]] = buf;
  std::uninitialized_fill(p, p + 2, D{1});
  std::destroy_at(p);
} // expected-error {{storage already destroyed is destroyed again by its scope-exit destructor}}

// R3:482, R3:581: a marked pointer member a constructor seats at a member
// array refers to it
struct Seated {
  int buf [[uninit]] [4];
  int *elem [[ref_to_uninit]];
  int n = 0;
  Seated() : elem(buf) {
    std::construct_at(elem, 1);
    n = buf[0];
  }
  Seated(int) : elem(buf) {
    std::construct_at(elem, 1);
    std::construct_at(&buf[0], 2); // expected-error {{pointer marked '[[ref_to_uninit]]' must refer to uninitialized memory}}
  }
};

// R3:572: a lifecycle array destroyed whole is reconstructed through a
// pointer seated at it
void lifecycle_through() {
  E arr[2];
  std::destroy(arr, arr + 2);
  E *p [[ref_to_uninit]] = arr;
  std::construct_at(p, E{});
  std::construct_at(p + 1, E{});
}

// R3:482: &a[0] of a std::array seats the pointer at the array
int std_array_elem0() {
  std::array<int, 4> a [[uninit]];
  int *p [[ref_to_uninit]] = &a[0];
  *p = 1;
  return a[0] + a[1]; // expected-error {{read of a subobject of an '[[uninit]]' object accesses uninitialized memory}}
}

// R3:482: a marked reference bound to a[0] refers to the array
int ref_elem0() {
  int a [[uninit]] [4];
  int &r [[ref_to_uninit]] = a[0];
  std::construct_at(&r, 1);
  return a[0];
}

// R3:591: "I1 could be == 2", the known position through the pointer and
// the variable index by name, or the reverse
void known_then_var_named(int i) {
  int a [[uninit]] [4];
  int *p [[ref_to_uninit]] = a;
  std::construct_at(p + 1, 1);
  std::construct_at(&a[i], 2); // expected-error {{pointer marked '[[ref_to_uninit]]' must refer to uninitialized memory}}
}
void known_then_var_through(int i) {
  int a [[uninit]] [4];
  int *p [[ref_to_uninit]] = a;
  std::construct_at(&a[1], 1);
  std::construct_at(p + i, 2); // expected-error {{pointer marked '[[ref_to_uninit]]' must refer to uninitialized memory}}
}

// R3:587, R3:581: an array of more than 16 elements gets the indices named
// through the pointer
int sparse_through() {
  int a [[uninit]] [32];
  int *p [[ref_to_uninit]] = a;
  std::construct_at(p + 5, 1);
  return p[5] + a[5];
}
void sparse_twice() {
  int a [[uninit]] [32];
  int *p [[ref_to_uninit]] = a;
  std::construct_at(p + 5, 1);
  std::construct_at(p + 5, 2); // expected-error {{pointer marked '[[ref_to_uninit]]' must refer to uninitialized memory}}
}

// R3:409: arms seated at different arrays give an anonymous referent
int either_arm(bool c) {
  int a [[uninit]] [4];
  int b [[uninit]] [4];
  int *p [[ref_to_uninit]] = c ? a : b;
  std::construct_at(p + 1, 1);
  return p[1];
}

// R3:482: a flat fill through a pointer seated at a two-dimensional array
int flat_through() {
  int m [[uninit]] [2][2];
  int *p [[ref_to_uninit]] = &m[0][0];
  std::uninitialized_fill(p, p + 4, 0);
  return m[1][1];
}

// R3:394: an unmarked binding of the pointer reads its start object, one of
// the array the whole array
void unmarked_after_start() {
  int a [[uninit]] [4];
  int *p [[ref_to_uninit]] = a;
  std::construct_at(p, 1);
  sink(p);
  sink(a); // expected-error {{pointer to uninitialized memory must be marked '[[ref_to_uninit]]'}}
}

// R3:415, R3:482: a copy of the seated pointer refers to the array too
int copy_of_seat() {
  int a [[uninit]] [4];
  int *p [[ref_to_uninit]] = a;
  int *q [[ref_to_uninit]] = p;
  std::construct_at(q, 1);
  return a[0];
}

// R3:158, R3:249: a fill through the pointer of the array's extent
// initializes the array whole
int fill_through_var(int i) {
  int a [[uninit]] [4];
  int *p [[ref_to_uninit]] = a;
  std::uninitialized_fill(p, p + 4, 0);
  return a[i];
}

// R3:699: a fill of a count the analysis does not see initializes the start
// object alone
int fill_n_through_var(int n, int i) {
  int a [[uninit]] [4];
  int *p [[ref_to_uninit]] = a;
  std::uninitialized_fill_n(p, n, 0);
  return *p + a[i]; // expected-error {{read of a subobject of an '[[uninit]]' object accesses uninitialized memory}}
}

// R3:245, R3:85: a fill through the pointer to a count the analysis does
// not see may leave elements unconstructed at the scope exit
void fill_n_through(int k) {
  D buf [[uninit]] [4]; // expected-note {{'buf' is destroyed at the end of its scope}}
  D *p [[ref_to_uninit]] = buf;
  std::uninitialized_fill_n(p, k, D{1});
} // expected-error {{uninitialized storage is destroyed by its scope-exit destructor}}

// R3:409: a pointer bound past the array's start has a referent of its own,
// so a[1] reads uninitialized and its construction by name is not judged
// against one through the pointer
int offset_seat() {
  int a [[uninit]] [4];
  int *p [[ref_to_uninit]] = a + 1;
  std::construct_at(p, 1);
  return a[1]; // expected-error {{read of a subobject of an '[[uninit]]' object accesses uninitialized memory}}
}
void offset_seat_twice() {
  int a [[uninit]] [4];
  int *p [[ref_to_uninit]] = a + 1;
  std::construct_at(p, 1);
  std::construct_at(&a[1], 2);
}

// R3:409: a span built from a decayed array and a count has a referent of
// its own
int span_from_pointer() {
  int a [[uninit]] [4];
  std::span<int> s [[ref_to_uninit]](a, 4);
  std::ranges::uninitialized_fill(s, 0);
  return a[2]; // expected-error {{read of a subobject of an '[[uninit]]' object accesses uninitialized memory}}
}

// R3:409: a pointer of another type is not seated at the array
int void_pointer() {
  int a [[uninit]] [4];
  void *pv [[ref_to_uninit]] = a;
  std::construct_at(static_cast<int *>(pv), 1);
  return a[0]; // expected-error {{read of a subobject of an '[[uninit]]' object accesses uninitialized memory}}
}

// R3:699: through the seated pointer, p[i] is judged by its form
int fill_through_ptr_var(int i) {
  int a [[uninit]] [4];
  int *p [[ref_to_uninit]] = a;
  std::uninitialized_fill(p, p + 4, 0);
  return p[i]; // expected-error {{read through a '[[ref_to_uninit]]' pointer or reference accesses uninitialized memory}}
}

// R3:198-203: a marked range-for over a span of the array constructs each
// element in turn
int range_for_span() {
  int a [[uninit]] [4];
  std::span<int> s [[ref_to_uninit]](a);
  for (int &x [[ref_to_uninit]] : s)
    std::construct_at(&x, 1);
  return a[0];
}

// R3:249: a construction at a variable index through a pointer seated at an
// [[uninit]] array, or through a pointer member a constructor seats at a
// member array, is random access to the array
void seated_var_ctor(int i) {
  int a [[uninit]] [4];
  int *p [[ref_to_uninit]] = a;
  std::construct_at(p + i, 1); // expected-error {{constructing an element of an '[[uninit]]' array at an index that is not a constant initializes no element the analysis can follow}}
}
struct SeatedVar {
  int buf [[uninit]] [4];
  int *elem [[ref_to_uninit]];
  SeatedVar(int i) : elem(buf) {
    std::construct_at(elem + i, 1); // expected-error {{constructing an element of an '[[uninit]]' array member at an index that is not a constant initializes no element the analysis can follow}}
  }
};

// R3:782: a recognized counted loop through a pointer seated at an array
// constructs from the pointer's start
void seated_loop(int k) {
  int a [[uninit]] [4];
  int *p [[ref_to_uninit]] = a;
  for (int i = 0; i < k; ++i)
    std::construct_at(p + i, 1);
}

//--- stores.cpp
// no-profiles-warning@+1 {{'profiles::enforce' attribute ignored}}
[[profiles::enforce(std::init)]];

#include <array>
#include <memory>
#include <span>

#ifdef LEADING_ERROR
int leading_unrelated_error = undeclared_identifier;
// expected-error@-1 {{use of undeclared identifier 'undeclared_identifier'}}
// no-profiles-error@-2 {{use of undeclared identifier 'undeclared_identifier'}}
#endif

struct D {
  int v;
};
struct Pair {
  int x;
  int y;
};
void sink(const int *);

// R3:578: a store to an element at a constant index initializes it
int k_store_read() {
  int a [[uninit]] [4];
  a[0] = 1;
  return a[0];
}

// R3:352: another element stays uninitialized
int k_store_read_other() {
  int a [[uninit]] [4];
  a[0] = 1;
  return a[1]; // expected-error {{read of a subobject of an '[[uninit]]' object accesses uninitialized memory}}
}

// R3:578: *a is a[0], and a 2-D store initializes its element alone
int deref_and_2d_store() {
  int a [[uninit]] [1];
  *a = 1;
  sink(a);
  int m [[uninit]] [2][2];
  m[1][0] = 1;
  int r = m[1][0];
  return r + m[0][0]; // expected-error {{read of a subobject of an '[[uninit]]' object accesses uninitialized memory}}
}

// R3:578: a store to an element of a std::array, by operator[] or at()
int std_array_store() {
  std::array<int, 4> a [[uninit]];
  a[1] = 3;
  a.at(2) = 4;
  return a[1] + a.at(2) + a[3]; // expected-error {{read of a subobject of an '[[uninit]]' object accesses uninitialized memory}}
}

// R3:1092: an array of at most 16 elements is initialized once each element
// is stored, and not before
void stores_then_whole() {
  int a [[uninit]] [2];
  a[0] = 1;
  sink(a); // expected-error {{pointer to uninitialized memory must be marked '[[ref_to_uninit]]'}}
  a[1] = 2;
  sink(a);
}

// R3:572, R3:581: a construction of an element a store initialized, at its
// index or at a variable one
void store_then_ctor(int i) {
  int a [[uninit]] [4];
  a[1] = 5;
  std::construct_at(&a[1], 6); // expected-error {{pointer marked '[[ref_to_uninit]]' must refer to uninitialized memory}}
  std::construct_at(&a[i], 6); // expected-error {{pointer marked '[[ref_to_uninit]]' must refer to uninitialized memory}}
}

// R3:410: a marked binding of an element a store initialized
void store_then_marked_bind() {
  int a [[uninit]] [4];
  a[1] = 5;
  int *p [[ref_to_uninit]] = &a[1]; // expected-error {{pointer marked '[[ref_to_uninit]]' must refer to uninitialized memory}}
  int *q [[ref_to_uninit]] = &a[2];
  (void)p;
  (void)q;
}

// R3:249: a store at a variable index is random access, and a store through
// a conditional target initializes neither arm
void var_and_conditional_store(int i, bool c) {
  int a [[uninit]] [4];
  int b [[uninit]] [4];
  a[i] = 1; // expected-error {{writing an element of an '[[uninit]]' object does not initialize it}}
  (c ? a : b)[1] = 1; // expected-error {{writing an element of an '[[uninit]]' object does not initialize it}}
}

// R3:578: a compound assignment or increment reads its element first: one a
// store initialized is updated, an uninitialized one is not
void compound_store() {
  int a [[uninit]] [4];
  a[0] = 1;
  a[0] += 2;
  ++a[0];
  a[1] += 2; // expected-error {{writing an element of an '[[uninit]]' object does not initialize it}} \
             // expected-error {{read of a subobject of an '[[uninit]]' object accesses uninitialized memory}}
}

// R3:578: a store of another type than the element's writes part of it and
// initializes nothing
int cast_store() {
  int a [[uninit]] [4];
  *(char *)a = 0; // expected-error {{writing an element of an '[[uninit]]' object does not initialize it}}
  return a[0];    // expected-error {{read of a subobject of an '[[uninit]]' object accesses uninitialized memory}}
}

// R3:578: a store to a member of an element a construction initialized
int member_store_below_ctor() {
  D d [[uninit]] [4];
  std::construct_at(&d[1], D{1});
  d[1].v = 3;
  d[2].v = 3; // expected-error {{writing a member of an '[[uninit]]' object does not initialize it}}
  return d[1].v;
}

// R3:578: through a marked pointer a store at a constant index initializes
// that element of its referent, and p[0] the object *p names
int ptr_k_store_read(int *p [[ref_to_uninit]]) {
  p[3] = 0;
  p[0] = 1;
  return p[3] + *p + p[1]; // expected-error {{read through a '[[ref_to_uninit]]' pointer or reference accesses uninitialized memory}}
}

// R3:578, R3:682: a store at a variable index through a marker is accepted
// after a construction at a known position
void ptr_var_store_after_ctor(int *p [[ref_to_uninit]], int i) {
  std::construct_at(p + 2, 1);
  p[i] = 0;
}

// R3:590's reason: after a store at a variable index a read at a constant
// one is not initialized
int ptr_var_store_then_read(int *p [[ref_to_uninit]], int i) {
  p[i] = 0;
  return p[0]; // expected-error {{read through a '[[ref_to_uninit]]' pointer or reference accesses uninitialized memory}}
}

// R3:409, R3:578: through a pointer seated at an array a store at a constant
// index initializes that element of the array
int seated_k_store() {
  int a [[uninit]] [4];
  int *p [[ref_to_uninit]] = a;
  p[2] = 1;
  return a[2] + a[1]; // expected-error {{read of a subobject of an '[[uninit]]' object accesses uninitialized memory}}
}

// R3:249: a store at a variable index through a pointer or a span over an
// [[uninit]] array, or through a pointer member a constructor seats at a
// member array, is random access to the array
void seated_var_store(int i) {
  int a [[uninit]] [4];
  int *p [[ref_to_uninit]] = a;
  p[i] = 1; // expected-error {{writing an element of uninitialized storage reached through a '[[ref_to_uninit]]' pointer or reference does not initialize it}}
}
void span_var_store(int i) {
  int a [[uninit]] [4];
  std::span<int> s [[ref_to_uninit]](a);
  s[i] = 1; // expected-error {{writing an element of uninitialized storage reached through a '[[ref_to_uninit]]' pointer or reference does not initialize it}}
}
struct SeatedVarStore {
  int buf [[uninit]] [4];
  int *elem [[ref_to_uninit]];
  SeatedVarStore(int i) : elem(buf) {
    elem[i] = 1; // expected-error {{writing an element of uninitialized storage reached through a '[[ref_to_uninit]]' pointer or reference does not initialize it}}
  }
};

// R3:249: a store at a variable index into an array initialized whole is no
// random access
void seated_var_store_after_fill(int i) {
  int a [[uninit]] [4];
  int *p [[ref_to_uninit]] = a;
  std::uninitialized_fill(p, p + 4, 0);
  p[i] = 1;
}

// R3:782: a recognized counted loop through a pointer seated at an array
// stores from the pointer's start
int seated_store_loop(int n) {
  int a [[uninit]] [4];
  int *p [[ref_to_uninit]] = a;
  for (int i = 0; i < n; ++i)
    p[i] = i;
  return *p;
}

// R3:249: random access is relegated to suppressed code
void seated_var_store_suppressed(int i) {
  int a [[uninit]] [4];
  int *p [[ref_to_uninit]] = a;
  // no-profiles-warning@+1 {{'profiles::suppress' attribute ignored}}
  [[profiles::suppress(std::init, rule: "uninit_write")]]
  p[i] = 1;
}

// R3:1009 (10-05 #1): a class element's assignment is a member call, never
// an initialization
void class_element_assignment(Pair *p [[ref_to_uninit]]) {
  p[2] = Pair{1, 2}; // expected-error {{calling member function 'operator=' binds its implicit object parameter to uninitialized memory}}
}

// R3:572: a store initializes again an element of a local array its destroy
// ended
int lifecycle_store() {
  int arr[4] = {1, 2, 3, 4};
  std::destroy_at(&arr[1]);
  arr[1] = 5;
  return arr[1];
}
