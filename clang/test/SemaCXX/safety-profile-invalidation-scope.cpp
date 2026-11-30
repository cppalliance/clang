// RUN: %clang_cc1 -fsyntax-only -verify -fprofiles -std=c++23 -fexceptions -fcxx-exceptions -Wno-dangling %s
// RUN: %clang_cc1 -fsyntax-only -verify=expected,cxx20 -fprofiles -std=c++20 -fexceptions -fcxx-exceptions -Wno-dangling %s
// RUN: %clang_cc1 -fsyntax-only -verify=no-profiles -std=c++23 -fexceptions -fcxx-exceptions -Wno-dangling %s
// RUN: %clang_cc1 -fsyntax-only -verify -fprofiles -std=c++23 -fexceptions -fcxx-exceptions -Wno-dangling -DLEADING_ERROR %s
// RUN: %clang_cc1 -fsyntax-only -verify -fprofiles -std=c++23 -fexceptions -fcxx-exceptions -Wno-dangling -Wunreachable-code %s
// RUN: %clang_cc1 -fsyntax-only -verify -fprofiles -std=c++23 -fexceptions -fcxx-exceptions -Wno-dangling -w %s

// std::invalidation's use_after_scope rule: a use of a value bound to an
// automatic object after its scope ended, to a temporary after its
// full-expression ended, or to an object of a try block after an exception
// left the block.

// no-profiles-warning@+1 {{'profiles::enforce' attribute ignored}}
[[profiles::enforce(std::invalidation)]];

#ifdef LEADING_ERROR
int leading_error = undeclared_identifier; // expected-error {{use of undeclared identifier 'undeclared_identifier'}}
#endif

void sink(int);
void may_throw();

struct S {
  int *p;
};

// A local of an inner block, used after the block
void inner_block() {
  int *p = nullptr;
  {
    int x = 7;
    p = &x;
  } // expected-note {{lifetime of 'x' ends here}}
  *p = 9; // expected-error {{use of a value bound to 'x' after its lifetime ended on every path reaching this point under profile 'std::invalidation'}}
}

// A local that a pointer refers to on some paths only
void some_paths(bool c) {
  int y = 0;
  int *p = &y;
  {
    int x = 7;
    if (c)
      p = &x;
  } // expected-note {{lifetime of 'x' ends here}}
  *p = 9; // expected-error {{use of a value bound to 'x' after its lifetime ended on some path}}
}

// The local of an earlier iteration
void earlier_iteration(int n) {
  int *p = nullptr;
  for (int i = 0; i < n; ++i) {
    if (p)
      sink(*p); // expected-error {{use of a value bound to 'x' after its lifetime ended on every path}}
    int x = i;
    p = &x;
  } // expected-note {{lifetime of 'x' ends here}}
}

// A reference to a local of an inner block
void reference(int n) {
  int z = 0;
  int *p = &z;
  {
    int &r = n > 0 ? n : z;
    int x = 1;
    p = &x;
    sink(r);
  } // expected-note {{lifetime of 'x' ends here}}
  sink(*p); // expected-error {{use of a value bound to 'x' after its lifetime ended on every path}}
}

// A new value makes the pointer usable again
void reassigned() {
  int y = 0;
  int *p = nullptr;
  {
    int x = 7;
    p = &x;
  }
  p = &y;
  *p = 1;
}

// A jump out of the block ends the local too
void jump(bool c) {
  int y = 0;
  int *p = &y;
  {
    int x = 1;
    p = &x;
    if (c)
      goto done; // expected-note {{lifetime of 'x' ends here}}
    sink(x);
  }
  return;
done:
  *p = 2; // expected-error {{use of a value bound to 'x' after its lifetime ended on every path}}
}

// A member of a local holding a pointer to a local of an inner block
void member() {
  S s;
  {
    int x = 1;
    s.p = &x;
  } // expected-note {{lifetime of 'x' ends here}}
  *s.p = 2; // expected-error {{use of a value bound to 'x' after its lifetime ended on every path}}
}

// A static local and a parameter outlive every inner block
void outliving(int param) {
  int *p = nullptr;
  int *q = nullptr;
  {
    static int x = 0;
    p = &x;
    q = &param;
  }
  *p = 1;
  *q = 2;
}

// A temporary dies at the end of its full-expression
void temporary(int k) {
  const int *p = &static_cast<const int &>(k + 1); // expected-note {{temporary is destroyed here}}
  sink(*p); // expected-error {{use of a value bound to a temporary object after it was destroyed at the end of its full-expression on every path}}
  sink(*&static_cast<const int &>(k + 2));
}

// A temporary bound to a reference dies with the reference
void extended() {
  const int *p;
  {
    const int &r = 5;
    p = &r;
    sink(*p);
  } // expected-note {{lifetime of 'r' ends here}}
  sink(*p); // expected-error {{use of a value bound to a temporary object after its lifetime ended on every path}}
}

// An exception ends the objects of the try block before its handler runs
void handler() {
  int *p = nullptr;
  try {
    int x = 1;
    p = &x;
    may_throw();
  } catch (...) { // expected-note {{lifetime of 'x' ends when this handler is entered}}
    sink(*p); // expected-error {{use of a value bound to 'x' after its lifetime ended on every path}}
  }
}

// The exception object of a handler dies with the handler's variable
void exception_object() {
  int *p = nullptr;
  try {
    may_throw();
  } catch (int &e) {
    p = &e;
  } // expected-note {{lifetime of 'e' ends here}}
  if (p)
    sink(*p); // expected-error {{use of a value bound to a temporary object after its lifetime ended on every path}}
}

// Before C++23, a temporary of a range-for's initializer that no reference
// binds directly dies before the loop runs
using A = int[2];
void range_initializer() {
  for (int x : *&static_cast<const A &>(A{1, 2})) // cxx20-error {{use of a value bound to a temporary object after it was destroyed at the end of its full-expression on every path}} cxx20-note {{temporary is destroyed here}}
    sink(x);
}
