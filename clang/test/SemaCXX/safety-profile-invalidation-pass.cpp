// REQUIRES: asserts
// RUN: %clang_cc1 -fsyntax-only -fprofiles-enforce=std::invalidation -fcxx-exceptions -fexceptions -std=c++23 -print-stats -DORDINARY %s 2>&1 | FileCheck %s --check-prefix=ORDINARY
// RUN: %clang_cc1 -fsyntax-only -fprofiles-enforce=std::invalidation -fcxx-exceptions -fexceptions -std=c++23 -print-stats -DORDINARY -Wunreachable-code %s 2>&1 | FileCheck %s --check-prefix=ORDINARY
// RUN: %clang_cc1 -fsyntax-only -fprofiles-enforce=std::invalidation -fcxx-exceptions -fexceptions -std=c++23 -print-stats -DORDINARY -w %s 2>&1 | FileCheck %s --check-prefix=ORDINARY
// RUN: not %clang_cc1 -fsyntax-only -fprofiles-enforce=std::invalidation -fcxx-exceptions -fexceptions -std=c++23 -print-stats -DORDINARY -DLEADING_ERROR %s 2>&1 | FileCheck %s --check-prefix=ORDINARY
// RUN: %clang_cc1 -fsyntax-only -fprofiles-enforce=std::invalidation -fcxx-exceptions -fexceptions -std=c++23 -print-stats -DPATTERN %s 2>&1 | FileCheck %s --check-prefix=NONE
// RUN: %clang_cc1 -fsyntax-only -fprofiles-enforce=std::invalidation -fcxx-exceptions -fexceptions -std=c++23 -print-stats -DINSTANTIATION %s 2>&1 | FileCheck %s --check-prefix=ONE
// RUN: %clang_cc1 -fsyntax-only -fprofiles-enforce=std::invalidation -fcxx-exceptions -fexceptions -std=c++23 -print-stats -DLAMBDA %s 2>&1 | FileCheck %s --check-prefix=ONE
// RUN: %clang_cc1 -fsyntax-only -fprofiles-enforce=std::invalidation -fcxx-exceptions -fexceptions -std=c++23 -print-stats -DGENERIC_LAMBDA %s 2>&1 | FileCheck %s --check-prefix=TWO
// RUN: %clang_cc1 -fsyntax-only -fprofiles -fcxx-exceptions -fexceptions -std=c++23 -print-stats -DORDINARY %s 2>&1 | FileCheck %s --check-prefix=NONE
// RUN: %clang_cc1 -fsyntax-only -fprofiles -Wprofile-std-invalidation -fcxx-exceptions -fexceptions -std=c++23 -print-stats -DORDINARY %s 2>&1 | FileCheck %s --check-prefix=ORDINARY
// RUN: %clang_cc1 -fsyntax-only -fprofiles -Wprofile-std-invalidation -w -fcxx-exceptions -fexceptions -std=c++23 -print-stats -DORDINARY %s 2>&1 | FileCheck %s --check-prefix=NONE

// The std::invalidation pass analyzes every body in a non-dependent context
// on a CFG of its own, whatever CFG shape the other analyses use, on the
// normal, -w, and post-error paths; it never runs while the profile is not
// live. An enforcement or a -W option for the profile's group makes it live,
// the option only without -w.

// ORDINARY: {{^ *}}1 std-invalidation - Number of bodies the std::invalidation analysis ran on
// ORDINARY: {{^ *}}4 std-invalidation - Number of CFG blocks the std::invalidation analysis built
// ONE: {{^ *}}1 std-invalidation - Number of bodies the std::invalidation analysis ran on
// TWO: {{^ *}}2 std-invalidation - Number of bodies the std::invalidation analysis ran on
// NONE-NOT: std-invalidation

#ifdef LEADING_ERROR
int leading_error = undeclared_identifier;
#endif

#ifdef ORDINARY
// Ordinary function whose calls can throw: entry, one block per call, exit
void callee();
void ordinary() {
  callee();
  callee();
}
#endif

#ifdef PATTERN
// Uninstantiated template
template <class T> T *pattern(T *p) { return p; }
#endif

#ifdef INSTANTIATION
// Template instantiation, without its pattern
template <class T> T *instantiated(T *p) { return p; }
template int *instantiated<int>(int *);
#endif

#ifdef LAMBDA
// Lambda call operator
auto lambda = [](int *p) { return p; };
#endif

#ifdef GENERIC_LAMBDA
// Specialization of a generic lambda's call operator, and its caller
auto generic = [](auto *p) { return p; };
int *use_generic(int *p) { return generic(p); }
#endif
