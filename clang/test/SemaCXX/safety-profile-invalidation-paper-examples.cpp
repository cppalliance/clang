// RUN: %clang_cc1 -fsyntax-only -verify -fprofiles -std=c++23 -fexceptions -fcxx-exceptions -Wno-return-stack-address %s
// RUN: %clang_cc1 -fsyntax-only -verify=no-profiles -std=c++23 -fexceptions -fcxx-exceptions -Wno-return-stack-address %s
// RUN: %clang_cc1 -fsyntax-only -verify -fprofiles -std=c++23 -fexceptions -fcxx-exceptions -Wno-return-stack-address -DLEADING_ERROR %s
// RUN: %clang_cc1 -fsyntax-only -verify -fprofiles -std=c++23 -fexceptions -fcxx-exceptions -Wno-return-stack-address -Wunreachable-code %s
// RUN: %clang_cc1 -fsyntax-only -verify -fprofiles -std=c++23 -fexceptions -fcxx-exceptions -Wno-return-stack-address -w %s

// The examples of the invalidation draft (Stroustrup, "An invalidation
// profile", 2026-10-13) and of P3446R0, each with the verdict the paper
// gives it, for the verdicts std::invalidation implements.

// no-profiles-warning@+1 {{'profiles::enforce' attribute ignored}}
[[profiles::enforce(std::invalidation)]];

#ifdef LEADING_ERROR
int leading_error = undeclared_identifier; // expected-error {{use of undeclared identifier 'undeclared_identifier'}}
#endif

// The invalidation draft §1
int *d1_f() {
  int x = 5;
  int *p = new int{7};
  delete p; // expected-note {{deleted here}}
  *p = 9; // expected-error {{use of a value bound to a dynamically allocated object after it was deleted on every path}}
  return &x; // expected-error {{returning a pointer or container that may hold a pointer to 'x'}}
}

// The invalidation draft §2
void d2_f(int x, int y) {
  int *q = new int{8};
  delete q; // expected-note 2 {{deleted here}}
  if (0 < x)
    *q = 11; // expected-error {{after it was deleted on every path}}
  *q = 9; // expected-error {{after it was deleted on every path}}

  int *p = new int{7};
  if (0 < x)
    delete p; // expected-note 2 {{deleted here}}
  *p = 10; // expected-error {{after it was deleted on some path}}
  if (0 < y)
    *p = 1; // expected-error {{after it was deleted on some path}}
}

// The invalidation draft §6: valid pointers
int glob = 5;
void d6_valid(int *p1) {
  int x = 7;
  int *p2 = &x;
  int *p3 = new int{9};
  int *p4 = &glob;
  *p1 = 1;
  *p2 = 2;
  *p3 = 3;
  *p4 = 4;
}

// The invalidation draft §6: escaping pointers, with the paper's
// int glob_ptr read as int *glob_ptr
int *glob_ptr = nullptr;
void d6_escape(int *p1) {
  int x = 7;
  glob_ptr = &x; // expected-error {{storing a pointer or container that may hold a pointer to 'x' into 'glob_ptr', which outlives it}}
  glob_ptr = p1;
  glob_ptr = new int{9};
  glob_ptr = &glob;
}

// P3446R0 §1.2
void p12_f(int x) {
  int *p = new int{7};
  int *q = new int{8};
  delete q; // expected-note 2 {{deleted here}}
  *q = 9; // expected-error {{after it was deleted on every path}}
  if (x)
    *q = 11; // expected-error {{after it was deleted on every path}}
  if (x)
    delete p; // expected-note 2 {{deleted here}}
  *p = 10; // expected-error {{after it was deleted on some path}}
  if (0 < x)
    *p = 1; // expected-error {{after it was deleted on some path}}
}

// P3446R0 §1.3
void p13_f() {
  int *p = nullptr;
  int *q = nullptr;
  {
    int x = 7;
    p = &x;
    if (x)
      q = &x;
  } // expected-note 2 {{lifetime of 'x' ends here}}
  *p = 9; // expected-error {{use of a value bound to 'x' after its lifetime ended on every path}}
  *q = 7; // expected-error {{use of a value bound to 'x' after its lifetime ended on every path}}
}

// P3446R0 §1.3, with the paper's Int read as int
int *p13_g() {
  int x = 7;
  int y = 9;
  if (x)
    return &x; // expected-error {{returning a pointer or container that may hold a pointer to 'x'}}
  return &y; // expected-error {{returning a pointer or container that may hold a pointer to 'y'}}
}

// P3446R0 §1.5
int *p15_glob = nullptr;
int *p15_f(int *p) {
  return p;
  return p15_glob;
  return new int{7};
}

// P3446R0 §1.6, with the paper's return x read as return &x
int *p16_glob() {
  static int x = 7;
  return &x;
}

// P3446R0 §2.2; the second **pp, through a null pointer, is not diagnosed:
// null pointers are another profile's concern (the invalidation draft §11)
void sink(int);
void p22() {
  int x = 7;
  int *p = &x;
  int **pp = &p;
  sink(**pp);
  p = nullptr;
  sink(**pp);
}

// P3446R0 §4.0, with the owner<int*> of the paper as the implicit ownership
// of P3446R0 §3 (a variable initialized by new)
void p40_alias() {
  int *p = new int{7};
  int *q = p;
  delete p; // expected-note {{deleted here}}
  *q = 9; // expected-error {{after it was deleted on every path}}
}
