// REQUIRES: asserts
// RUN: %clang_cc1 -fsyntax-only -verify -fprofiles -fcxx-exceptions -fexceptions -std=c++23 -DLOCALS=8 -DCONDITIONALS=4 %s
// RUN: %clang_cc1 -fsyntax-only -fprofiles -fcxx-exceptions -fexceptions -std=c++23 -print-stats -DLOCALS=4 %s 2>&1 | FileCheck %s --check-prefix=LOCALS512
// RUN: %clang_cc1 -fsyntax-only -fprofiles -fcxx-exceptions -fexceptions -std=c++23 -print-stats -DLOCALS=8 %s 2>&1 | FileCheck %s --check-prefix=LOCALS1024
// RUN: %clang_cc1 -fsyntax-only -fprofiles -fcxx-exceptions -fexceptions -std=c++23 -print-stats -DCONDITIONALS=2 %s 2>&1 | FileCheck %s --check-prefix=CONDITIONALS32
// RUN: %clang_cc1 -fsyntax-only -fprofiles -fcxx-exceptions -fexceptions -std=c++23 -print-stats -DCONDITIONALS=4 %s 2>&1 | FileCheck %s --check-prefix=CONDITIONALS64
// expected-no-diagnostics

// The std::invalidation engine's cost grows linearly with the body: the
// facts, regions, tokens, and origins it creates and the block visits of its
// fixpoint.

[[profiles::enforce(std::invalidation)]];

void sink(int);

#define REPEAT4(M, n) M(n##0) M(n##1) M(n##2) M(n##3)
#define REPEAT16(M, n) REPEAT4(M, n##0) REPEAT4(M, n##1) REPEAT4(M, n##2) REPEAT4(M, n##3)
#define REPEAT64(M, n) REPEAT16(M, n##0) REPEAT16(M, n##1) REPEAT16(M, n##2) REPEAT16(M, n##3)

// Pointer locals, each copied, used, and deleted
// LOCALS512: {{^ *}}259 std-invalidation - Number of std::invalidation block visits
// LOCALS512: {{^ *}}3072 std-invalidation - Number of std::invalidation facts generated
// LOCALS512: {{^ *}}256 std-invalidation - Number of std::invalidation kills applied
// LOCALS512: {{^ *}}2560 std-invalidation - Number of std::invalidation origins created
// LOCALS512: {{^ *}}768 std-invalidation - Number of std::invalidation origin values poisoned by a kill
// LOCALS512: {{^ *}}768 std-invalidation - Number of std::invalidation regions interned
// LOCALS512: {{^ *}}1024 std-invalidation - Number of std::invalidation tokens interned
// LOCALS1024: {{^ *}}515 std-invalidation - Number of std::invalidation block visits
// LOCALS1024: {{^ *}}6144 std-invalidation - Number of std::invalidation facts generated
// LOCALS1024: {{^ *}}512 std-invalidation - Number of std::invalidation kills applied
// LOCALS1024: {{^ *}}5120 std-invalidation - Number of std::invalidation origins created
// LOCALS1024: {{^ *}}1536 std-invalidation - Number of std::invalidation origin values poisoned by a kill
// LOCALS1024: {{^ *}}1536 std-invalidation - Number of std::invalidation regions interned
// LOCALS1024: {{^ *}}2048 std-invalidation - Number of std::invalidation tokens interned
#ifdef LOCALS
#define LOCAL(n)                                                               \
  int *p##n = new int(0);                                                      \
  int *q##n = p##n;                                                            \
  sink(*q##n);                                                                 \
  delete p##n;
void locals() {
  REPEAT64(LOCAL, 1)
  REPEAT64(LOCAL, 2)
  REPEAT64(LOCAL, 3)
  REPEAT64(LOCAL, 4)
#if LOCALS > 4
  REPEAT64(LOCAL, 5)
  REPEAT64(LOCAL, 6)
  REPEAT64(LOCAL, 7)
  REPEAT64(LOCAL, 8)
#endif
}
#endif

// Loops whose bodies choose a pointer with ?: and carry it to the next
// iteration
// CONDITIONALS32: {{^ *}}420 std-invalidation - Number of std::invalidation block visits
// CONDITIONALS32: {{^ *}}706 std-invalidation - Number of std::invalidation facts generated
// CONDITIONALS32: {{^ *}}546 std-invalidation - Number of std::invalidation origins created
// CONDITIONALS32: {{^ *}}69 std-invalidation - Number of std::invalidation regions interned
// CONDITIONALS32: {{^ *}}69 std-invalidation - Number of std::invalidation tokens interned
// CONDITIONALS64: {{^ *}}836 std-invalidation - Number of std::invalidation block visits
// CONDITIONALS64: {{^ *}}1410 std-invalidation - Number of std::invalidation facts generated
// CONDITIONALS64: {{^ *}}1090 std-invalidation - Number of std::invalidation origins created
// CONDITIONALS64: {{^ *}}133 std-invalidation - Number of std::invalidation regions interned
// CONDITIONALS64: {{^ *}}133 std-invalidation - Number of std::invalidation tokens interned
#ifdef CONDITIONALS
#define CONDITIONAL(n)                                                         \
  for (int i##n = 0; i##n < k; ++i##n) {                                       \
    int *t##n = i##n % 2 ? a : b;                                              \
    sink(*t##n);                                                               \
    a = t##n;                                                                  \
  }
void conditionals(int *a, int *b, int k) {
  REPEAT16(CONDITIONAL, 1)
  REPEAT16(CONDITIONAL, 2)
#if CONDITIONALS > 2
  REPEAT16(CONDITIONAL, 3)
  REPEAT16(CONDITIONAL, 4)
#endif
}
#endif
