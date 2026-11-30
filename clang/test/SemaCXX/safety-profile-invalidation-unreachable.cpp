// RUN: %clang_cc1 -fsyntax-only -verify -fprofiles -std=c++23 -fexceptions -fcxx-exceptions -Wno-return-stack-address %s
// RUN: %clang_cc1 -fsyntax-only -verify=no-profiles -std=c++23 -fexceptions -fcxx-exceptions -Wno-return-stack-address %s
// RUN: %clang_cc1 -fsyntax-only -verify -fprofiles -std=c++23 -fexceptions -fcxx-exceptions -Wno-return-stack-address -DLEADING_ERROR %s
// RUN: %clang_cc1 -fsyntax-only -verify=expected,unreachable -fprofiles -std=c++23 -fexceptions -fcxx-exceptions -Wno-return-stack-address -Wunreachable-code %s
// RUN: %clang_cc1 -fsyntax-only -verify -fprofiles -std=c++23 -fexceptions -fcxx-exceptions -Wno-return-stack-address -w %s

// std::invalidation analyzes code no path reaches as well, each unreachable
// region starting from the state at the function's entry.

// no-profiles-warning@+1 {{'profiles::enforce' attribute ignored}}
[[profiles::enforce(std::invalidation)]];

#ifdef LEADING_ERROR
int leading_error = undeclared_identifier; // expected-error {{use of undeclared identifier 'undeclared_identifier'}}
#endif

[[noreturn]] void die();

// Code after a return
int *after_return(int *p) {
  return p;
  int x = 7; // unreachable-warning {{code will never be executed}}
  int *q = &x;
  return q; // expected-error {{returning a pointer or container that may hold a pointer to 'x'}}
}

// Code after a call that does not return
void after_noreturn() {
  die();
  int *p = new int;
  delete p; // expected-note {{deleted here}}
  *p = 1; // expected-error {{use of a value bound to a dynamically allocated object after it was deleted on every path}}
}

// An unreachable region starts with the parameters' entry values
void entry_values(int *p) {
  return;
  delete p; // expected-note {{deleted here}}
  *p = 1; // expected-error {{use of a value bound to an object reached through 'p' after it was deleted on every path}}
}

// Code after a loop without an exit
int *after_endless_loop() {
  for (;;) {
  }
  int x;
  return &x; // expected-error {{returning a pointer or container that may hold a pointer to 'x'}}
}
