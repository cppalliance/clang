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
} // namespace __gnu_cxx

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
  std::construct_at(&a[0], D{1});
  std::construct_at(&a[3], D{1});
  std::destroy(&a[1], &a[4]);
  return a[0].v + a[3].v; // expected-error {{read of a subobject of an '[[uninit]]' object accesses uninitialized memory}}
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
};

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

//--- multidim.cpp
// no-profiles-warning@+1 {{'profiles::enforce' attribute ignored}}
[[profiles::enforce(std::init)]];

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

// R3:1033: a default member initializer reads the element before any
// constructor body
struct Defaulted {
  std::array<int, 4> arr [[uninit]];
  int v = arr[0]; // expected-error {{read of a subobject of an '[[uninit]]' object accesses uninitialized memory}}
  Defaulted() {}
};
