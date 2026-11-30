// RUN: %clang_cc1 -fsyntax-only -verify -fprofiles -std=c++23 -fexceptions -fcxx-exceptions -Wno-return-stack-address -Wno-dangling %s
// RUN: %clang_cc1 -fsyntax-only -verify=no-profiles -std=c++23 -fexceptions -fcxx-exceptions -Wno-return-stack-address -Wno-dangling %s
// RUN: %clang_cc1 -fsyntax-only -verify -fprofiles -std=c++23 -fexceptions -fcxx-exceptions -Wno-return-stack-address -Wno-dangling -DLEADING_ERROR %s
// RUN: %clang_cc1 -fsyntax-only -verify -fprofiles -std=c++23 -fexceptions -fcxx-exceptions -Wno-return-stack-address -Wno-dangling -Wunreachable-code %s
// RUN: %clang_cc1 -fsyntax-only -verify -fprofiles -std=c++23 -fexceptions -fcxx-exceptions -Wno-return-stack-address -Wno-dangling -w %s

// std::invalidation's dangling_return rule: returning or throwing a pointer
// or reference that may designate an automatic object or a temporary of the
// body. Pointers to the objects of parameters, statics, *this, and the free
// store may leave the body.

// no-profiles-warning@+1 {{'profiles::enforce' attribute ignored}}
[[profiles::enforce(std::invalidation)]];

#ifdef LEADING_ERROR
int leading_error = undeclared_identifier; // expected-error {{use of undeclared identifier 'undeclared_identifier'}}
#endif

int global;

// The address of a local
int *address_of_local() {
  int x = 5;
  return &x; // expected-error {{returning a pointer or container that may hold a pointer to 'x' under profile 'std::invalidation'}}
}

// The address of a by-value parameter
int *address_of_parameter(int x) {
  return &x; // expected-error {{returning a pointer or container that may hold a pointer to 'x'}}
}

// A reference to a local
int &reference_to_local() {
  int x = 1;
  int &r = x;
  return r; // expected-error {{returning a pointer or container that may hold a pointer to 'x'}}
}

// A pointer that designates a local on some paths
int *some_paths(bool c, int *p) {
  int x = 7;
  int *q = p;
  if (c)
    q = &x;
  return q; // expected-error {{returning a pointer or container that may hold a pointer to 'x'}}
}

// Returns on two paths, each of a different local
int *two_returns(bool c) {
  int x = 7;
  int y = 9;
  if (c)
    return &x; // expected-error {{returning a pointer or container that may hold a pointer to 'x'}}
  return &y; // expected-error {{returning a pointer or container that may hold a pointer to 'y'}}
}

// The address of a temporary
const int *address_of_temporary(int k) {
  return &static_cast<const int &>(k + 1); // expected-error {{returning a pointer or container that may hold a pointer to a temporary object}}
}

// Throwing the address of a local
void throw_local() {
  int x = 0;
  throw &x; // expected-error {{throwing a pointer or container that may hold a pointer to 'x'}}
}

// A local member's value
struct S {
  int m;
  int *p;
  int *member() { return &m; }
  S *self() { return this; }
};
int *member_of_local() {
  int x = 0;
  S s;
  s.p = &x;
  return s.p; // expected-error {{returning a pointer or container that may hold a pointer to 'x'}}
}

// A lambda's local
auto lambda = [] {
  int y = 0;
  return &y; // expected-error {{returning a pointer or container that may hold a pointer to 'y'}}
};

// Pointers that may leave the body: what a parameter designates, a static,
// a string literal, the free store, *this, and a pointer loaded through a
// parameter
int *parameter(int *p) { return p; }
int &reference_parameter(int &r) { return r; }
int *static_local() {
  static int s = 0;
  return &s;
}
int *global_variable() { return &global; }
const char *string_literal() { return "abc"; }
int *free_store() { return new int; }
int *loaded(int **pp) { return *pp; }

// A pointer reassigned to a parameter's value before the return
int *reassigned(int *p) {
  int x = 0;
  int *q = &x;
  q = p;
  return q;
}
