// RUN: %clang_cc1 -fsyntax-only -verify -fprofiles -std=c++23 -fexceptions -fcxx-exceptions -fprofiles-invalidation-max-cfg-blocks=8 %s
// RUN: %clang_cc1 -fsyntax-only -verify=no-profiles -std=c++23 -fexceptions -fcxx-exceptions -fprofiles-invalidation-max-cfg-blocks=8 %s
// RUN: %clang_cc1 -fsyntax-only -verify -fprofiles -std=c++23 -fexceptions -fcxx-exceptions -fprofiles-invalidation-max-cfg-blocks=8 -DLEADING_ERROR %s
// RUN: %clang_cc1 -fsyntax-only -verify -fprofiles -std=c++23 -fexceptions -fcxx-exceptions -fprofiles-invalidation-max-cfg-blocks=8 -Wunreachable-code %s
// RUN: %clang_cc1 -fsyntax-only -verify -fprofiles -std=c++23 -fexceptions -fcxx-exceptions -fprofiles-invalidation-max-cfg-blocks=8 -w %s
// RUN: %clang_cc1 -fsyntax-only -verify=expected,unlimited -fprofiles -std=c++23 -fexceptions -fcxx-exceptions -fprofiles-invalidation-max-cfg-blocks=0 -DUNLIMITED %s

// std::invalidation's too_complex rule: a function beyond the limits of the
// analysis is rejected, and nothing else in it is diagnosed.

// no-profiles-warning@+1 {{'profiles::enforce' attribute ignored}}
[[profiles::enforce(std::invalidation)]];

#ifdef LEADING_ERROR
int leading_error = undeclared_identifier; // expected-error {{use of undeclared identifier 'undeclared_identifier'}}
#endif

void sink(int);

// A function within the limit is analyzed
void small() {
  int *p = new int;
  delete p; // expected-note {{deleted here}}
  *p = 1; // expected-error {{use of a value bound to a dynamically allocated object after it was deleted on every path}}
}

// A function whose CFG has more blocks than the limit
#ifndef UNLIMITED
// expected-error@+2 {{function is too complex for the analysis of profile 'std::invalidation': its control-flow graph has more than 8 blocks}}
#endif
void large(int a) {
  int *p = new int;
  if (a)
    sink(1);
  if (a > 1)
    sink(2);
  if (a > 2)
    sink(3);
  if (a > 3)
    sink(4);
  delete p; // unlimited-note {{deleted here}}
  *p = 1; // unlimited-error {{use of a value bound to a dynamically allocated object after it was deleted on every path}}
}

// A lambda body is reported at the lambda
#ifndef UNLIMITED
// expected-error@+2 {{function is too complex for the analysis of profile 'std::invalidation': its control-flow graph has more than 8 blocks}}
#endif
auto lambda = [](int a) {
  if (a)
    sink(1);
  if (a > 1)
    sink(2);
  if (a > 2)
    sink(3);
  if (a > 3)
    sink(4);
};

// The rule can be suppressed
// no-profiles-warning@+1 {{'profiles::suppress' attribute ignored}}
[[profiles::suppress(std::invalidation, rule: "too_complex")]] void
suppressed(int a) {
  if (a)
    sink(1);
  if (a > 1)
    sink(2);
  if (a > 2)
    sink(3);
  if (a > 3)
    sink(4);
}
