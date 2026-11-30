// RUN: %clang_cc1 -fsyntax-only -verify -fprofiles -std=c++23 -fexceptions -fcxx-exceptions %s
// RUN: %clang_cc1 -fsyntax-only -verify=no-profiles -std=c++23 -fexceptions -fcxx-exceptions %s
// RUN: %clang_cc1 -fsyntax-only -verify -fprofiles -std=c++23 -fexceptions -fcxx-exceptions -DLEADING_ERROR %s
// RUN: %clang_cc1 -fsyntax-only -verify -fprofiles -std=c++23 -fexceptions -fcxx-exceptions -Wunreachable-code %s
// RUN: %clang_cc1 -fsyntax-only -verify -fprofiles -std=c++23 -fexceptions -fcxx-exceptions -w %s
// RUN: %clang_cc1 -fsyntax-only -verify=preview -fprofiles -std=c++23 -fexceptions -fcxx-exceptions -Wprofile-std-invalidation -DPREVIEW %s
// RUN: %clang_cc1 -fsyntax-only -verify=preview -fprofiles -std=c++23 -fexceptions -fcxx-exceptions -Wprofile-std-invalidation-use-after-delete -DPREVIEW %s

// std::invalidation's use_after_delete rule: a use of a value bound to an
// object after a delete-expression, a deallocation call, a destructor call,
// or a placement new ended the object, on every path or on some path.

#ifdef PREVIEW
// A -W option for the profile or the rule makes the profile live without an
// enforcement and reports violations as warnings
void preview() {
  int *p = new int;
  delete p; // preview-note {{deleted here}}
  *p = 1; // preview-warning {{use of a value bound to a dynamically allocated object after it was deleted on every path reaching this point under profile 'std::invalidation'}}
}
#else

// no-profiles-warning@+1 {{'profiles::enforce' attribute ignored}}
[[profiles::enforce(std::invalidation)]];

#ifdef LEADING_ERROR
int leading_error = undeclared_identifier; // expected-error {{use of undeclared identifier 'undeclared_identifier'}}
#endif

typedef __SIZE_TYPE__ size_t;
extern "C" void *malloc(size_t);
extern "C" void *realloc(void *, size_t);
extern "C" void free(void *);
void *operator new(size_t, void *p) noexcept;
namespace std {
template <class T> struct remove_reference { using type = T; };
template <class T> struct remove_reference<T &> { using type = T; };
template <class T>
typename remove_reference<T>::type &&move(T &&t) noexcept {
  return static_cast<typename remove_reference<T>::type &&>(t);
}
} // namespace std

struct S {
  int m;
  int *p;
  void f();
};

void sink(int);
void take(int *);
void take_ref(int *&);

// Dereference after a delete on every path
void deref_after_delete() {
  int *p = new int{7};
  delete p; // expected-note {{deleted here}}
  *p = 9; // expected-error {{use of a value bound to a dynamically allocated object after it was deleted on every path reaching this point under profile 'std::invalidation'}}
}

// Dereference after a delete on some path
void deref_after_conditional_delete(bool c) {
  int *p = new int{7};
  if (c)
    delete p; // expected-note {{deleted here}}
  *p = 10; // expected-error {{use of a value bound to a dynamically allocated object after it was deleted on some path reaching this point}}
}

// Every use after the delete is diagnosed, conditional ones included
void every_use(bool c) {
  int *q = new int{8};
  delete q; // expected-note 2 {{deleted here}}
  if (c)
    *q = 11; // expected-error {{after it was deleted on every path}}
  *q = 9; // expected-error {{after it was deleted on every path}}
}

// A delete in an earlier iteration reaches the next iteration's use
void loop_carried(int n) {
  int *p = new int;
  for (int i = 0; i < n; ++i) {
    *p = i; // expected-error {{after it was deleted on some path}}
    delete p; // expected-note {{deleted here}}
  }
}

// Assigning a new allocation makes the pointer usable again
void reassigned() {
  int *p = new int;
  delete p;
  p = new int;
  *p = 1;
  delete p;
}

// A copy of the pointer is dead too
void alias() {
  int *p = new int{7};
  int *q = p;
  delete p; // expected-note {{deleted here}}
  *q = 9; // expected-error {{after it was deleted on every path}}
}

// Member access and member calls through the pointer
void members(S *s) {
  delete s; // expected-note 2 {{deleted here}}
  s->m = 1; // expected-error {{use of a value bound to an object reached through 's' after it was deleted on every path}}
  s->f(); // expected-error {{use of a value bound to an object reached through 's' after it was deleted on every path}}
}

// Subscript and pointer-to-member access
void subscript_and_member_pointer(int S::*pm) {
  int *a = new int[4];
  delete[] a; // expected-note {{deleted here}}
  a[1] = 0; // expected-error {{after it was deleted on every path}}
  S *s = new S;
  delete s; // expected-note {{deleted here}}
  s->*pm = 0; // expected-error {{after it was deleted on every path}}
}

// Passing the pointer to a function, or binding it to a reference parameter
void arguments() {
  int *p = new int;
  delete p; // expected-note 2 {{deleted here}}
  take(p); // expected-error {{after it was deleted on every path}}
  take_ref(p); // expected-error {{after it was deleted on every path}}
}

// Evaluating a reference bound to the deleted object
void reference() {
  int *p = new int;
  int &r = *p;
  delete p; // expected-note {{deleted here}}
  sink(r); // expected-error {{after it was deleted on every path}}
}

// Returning, throwing, and storing the pointer outside the body
int *g;
int *escapes(int c) {
  int *p = new int;
  delete p; // expected-note 3 {{deleted here}}
  if (c == 1)
    throw p; // expected-error {{after it was deleted on every path}}
  if (c == 2)
    g = p; // expected-error {{after it was deleted on every path}}
  return p; // expected-error {{after it was deleted on every path}}
}

// Comparisons, pointer arithmetic, copies into locals, and a second delete
// are not uses
void not_uses(int *other) {
  int *p = new int[2];
  delete[] p;
  bool b = p == other;
  int *q = p + 1;
  q = p;
  delete[] p;
  (void)b;
  (void)q;
}

// The pointee of a parameter
void parameter(int *p) {
  delete p; // expected-note {{deleted here}}
  *p = 7; // expected-error {{use of a value bound to an object reached through 'p' after it was deleted on every path}}
}

// A destructor call ends the object
void destructor(S *s, int *i) {
  using I = int;
  s->~S(); // expected-note {{destroyed here}}
  s->m = 2; // expected-error {{use of a value bound to an object reached through 's' after it was destroyed on every path}}
  i->~I(); // expected-note {{destroyed here}}
  *i = 3; // expected-error {{use of a value bound to an object reached through 'i' after it was destroyed on every path}}
}

// free, realloc, and a direct call of a deallocation function
void deallocation_functions() {
  int *p = static_cast<int *>(malloc(sizeof(int)));
  free(p); // expected-note {{deleted here}}
  *p = 1; // expected-error {{after it was deleted on every path}}
  int *q = static_cast<int *>(malloc(sizeof(int)));
  int *r = static_cast<int *>(realloc(q, 2 * sizeof(int))); // expected-note {{deleted here}}
  *r = 1;
  *q = 1; // expected-error {{after it was deleted on every path}}
  int *s = new int;
  ::operator delete(s); // expected-note {{deleted here}}
  *s = 1; // expected-error {{after it was deleted on every path}}
}

// A placement new reuses the storage: the old object's pointers die, the
// new-expression's result does not
void placement_new() {
  int *p = new int;
  int *old = p;
  int *fresh = new (p) int(1); // expected-note {{storage reused here}}
  *fresh = 2;
  *old = 3; // expected-error {{use of a value bound to a dynamically allocated object after it had its storage reused on every path}}
  delete fresh;
}

// std::move passes its argument through
void identity() {
  int *p = new int;
  int *q = std::move(p);
  delete q; // expected-note {{deleted here}}
  *p = 1; // expected-error {{after it was deleted on every path}}
}

// The elements of an array share one region, so an element's value is every
// element's
void array_elements() {
  int *a[2] = {new int, new int};
  delete a[0]; // expected-note {{deleted here}}
  *a[1] = 1; // expected-error {{after it was deleted on every path}}
}

// A pointer member of a local, stored and deleted through the member
void member_of_local() {
  S s;
  s.p = new int;
  delete s.p; // expected-note {{deleted here}}
  *s.p = 1; // expected-error {{after it was deleted on every path}}
  s.p = new int;
  *s.p = 2;
  delete s.p;
}

// An implicit copy assignment writes values the analysis does not follow
void implicit_assignment(S other) {
  S s;
  s.p = new int;
  delete s.p;
  s = other;
  *s.p = 1;
}

// A call's result is an object of its own
int *make();
void call_result() {
  int *p = make();
  delete p; // expected-note {{deleted here}}
  *p = 1; // expected-error {{after it was deleted on every path}}
}

#endif
