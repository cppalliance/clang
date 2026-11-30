// REQUIRES: asserts
// RUN: %clang_cc1 -fsyntax-only -verify -fprofiles -fcxx-exceptions -fexceptions -std=c++23 -DLOCALS=8 -DTEMPORARIES=8 -DCONDITIONALS=4 -DLISTS=2 -DCHAINS=2 %s
// RUN: %clang_cc1 -fsyntax-only -fprofiles -fcxx-exceptions -fexceptions -std=c++23 -print-stats -DLOCALS=4 %s 2>&1 | FileCheck %s --check-prefix=LOCALS512
// RUN: %clang_cc1 -fsyntax-only -fprofiles -fcxx-exceptions -fexceptions -std=c++23 -print-stats -DLOCALS=8 %s 2>&1 | FileCheck %s --check-prefix=LOCALS1024
// RUN: %clang_cc1 -fsyntax-only -fprofiles -fcxx-exceptions -fexceptions -std=c++23 -print-stats -DTEMPORARIES=4 %s 2>&1 | FileCheck %s --check-prefix=TEMPORARIES512
// RUN: %clang_cc1 -fsyntax-only -fprofiles -fcxx-exceptions -fexceptions -std=c++23 -print-stats -DTEMPORARIES=8 %s 2>&1 | FileCheck %s --check-prefix=TEMPORARIES1024
// RUN: %clang_cc1 -fsyntax-only -fprofiles -fcxx-exceptions -fexceptions -std=c++23 -print-stats -DCONDITIONALS=2 %s 2>&1 | FileCheck %s --check-prefix=CONDITIONALS32
// RUN: %clang_cc1 -fsyntax-only -fprofiles -fcxx-exceptions -fexceptions -std=c++23 -print-stats -DCONDITIONALS=4 %s 2>&1 | FileCheck %s --check-prefix=CONDITIONALS64
// RUN: %clang_cc1 -fsyntax-only -fprofiles -fcxx-exceptions -fexceptions -std=c++23 -print-stats -DLISTS=1 %s 2>&1 | FileCheck %s --check-prefix=LISTS16
// RUN: %clang_cc1 -fsyntax-only -fprofiles -fcxx-exceptions -fexceptions -std=c++23 -print-stats -DLISTS=2 %s 2>&1 | FileCheck %s --check-prefix=LISTS32
// RUN: %clang_cc1 -fsyntax-only -fprofiles -fcxx-exceptions -fexceptions -std=c++23 -print-stats -DCHAINS=1 %s 2>&1 | FileCheck %s --check-prefix=CHAINS16
// RUN: %clang_cc1 -fsyntax-only -fprofiles -fcxx-exceptions -fexceptions -std=c++23 -print-stats -DCHAINS=2 %s 2>&1 | FileCheck %s --check-prefix=CHAINS32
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
// LOCALS512: {{^ *}}3584 std-invalidation - Number of std::invalidation facts generated
// LOCALS512: {{^ *}}768 std-invalidation - Number of std::invalidation kills applied
// LOCALS512: {{^ *}}2560 std-invalidation - Number of std::invalidation origins created
// LOCALS512: {{^ *}}769 std-invalidation - Number of std::invalidation origin values poisoned by a kill
// LOCALS512: {{^ *}}768 std-invalidation - Number of std::invalidation regions interned
// LOCALS512: {{^ *}}1025 std-invalidation - Number of std::invalidation tokens interned
// LOCALS1024: {{^ *}}515 std-invalidation - Number of std::invalidation block visits
// LOCALS1024: {{^ *}}7168 std-invalidation - Number of std::invalidation facts generated
// LOCALS1024: {{^ *}}1536 std-invalidation - Number of std::invalidation kills applied
// LOCALS1024: {{^ *}}5120 std-invalidation - Number of std::invalidation origins created
// LOCALS1024: {{^ *}}1537 std-invalidation - Number of std::invalidation origin values poisoned by a kill
// LOCALS1024: {{^ *}}1536 std-invalidation - Number of std::invalidation regions interned
// LOCALS1024: {{^ *}}2049 std-invalidation - Number of std::invalidation tokens interned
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

// Temporaries, each bound to a reference, used, and destroyed at the end of
// its full-expression
// TEMPORARIES512: {{^ *}}515 std-invalidation - Number of std::invalidation block visits
// TEMPORARIES512: {{^ *}}3584 std-invalidation - Number of std::invalidation facts generated
// TEMPORARIES512: {{^ *}}512 std-invalidation - Number of std::invalidation kills applied
// TEMPORARIES512: {{^ *}}2560 std-invalidation - Number of std::invalidation origins created
// TEMPORARIES512: {{^ *}}513 std-invalidation - Number of std::invalidation regions interned
// TEMPORARIES512: {{^ *}}513 std-invalidation - Number of std::invalidation tokens interned
// TEMPORARIES1024: {{^ *}}1027 std-invalidation - Number of std::invalidation block visits
// TEMPORARIES1024: {{^ *}}7168 std-invalidation - Number of std::invalidation facts generated
// TEMPORARIES1024: {{^ *}}1024 std-invalidation - Number of std::invalidation kills applied
// TEMPORARIES1024: {{^ *}}5120 std-invalidation - Number of std::invalidation origins created
// TEMPORARIES1024: {{^ *}}1025 std-invalidation - Number of std::invalidation regions interned
// TEMPORARIES1024: {{^ *}}1025 std-invalidation - Number of std::invalidation tokens interned
#ifdef TEMPORARIES
#define TEMPORARY(n)                                                           \
  sink(*&static_cast<const int &>(k + n));                                     \
  sink(*&static_cast<const int &>(k - n));
void temporaries(int k) {
  REPEAT64(TEMPORARY, 1)
  REPEAT64(TEMPORARY, 2)
  REPEAT64(TEMPORARY, 3)
  REPEAT64(TEMPORARY, 4)
#if TEMPORARIES > 4
  REPEAT64(TEMPORARY, 5)
  REPEAT64(TEMPORARY, 6)
  REPEAT64(TEMPORARY, 7)
  REPEAT64(TEMPORARY, 8)
#endif
}
#endif

// Loops whose bodies choose a pointer with ?: and carry it to the next
// iteration
// CONDITIONALS32: {{^ *}}389 std-invalidation - Number of std::invalidation block visits
// CONDITIONALS32: {{^ *}}770 std-invalidation - Number of std::invalidation facts generated
// CONDITIONALS32: {{^ *}}65 std-invalidation - Number of std::invalidation kills applied
// CONDITIONALS32: {{^ *}}546 std-invalidation - Number of std::invalidation origins created
// CONDITIONALS32: {{^ *}}33 std-invalidation - Number of std::invalidation origin values poisoned by a kill
// CONDITIONALS32: {{^ *}}69 std-invalidation - Number of std::invalidation regions interned
// CONDITIONALS32: {{^ *}}101 std-invalidation - Number of std::invalidation tokens interned
// CONDITIONALS64: {{^ *}}773 std-invalidation - Number of std::invalidation block visits
// CONDITIONALS64: {{^ *}}1538 std-invalidation - Number of std::invalidation facts generated
// CONDITIONALS64: {{^ *}}129 std-invalidation - Number of std::invalidation kills applied
// CONDITIONALS64: {{^ *}}1090 std-invalidation - Number of std::invalidation origins created
// CONDITIONALS64: {{^ *}}65 std-invalidation - Number of std::invalidation origin values poisoned by a kill
// CONDITIONALS64: {{^ *}}133 std-invalidation - Number of std::invalidation regions interned
// CONDITIONALS64: {{^ *}}197 std-invalidation - Number of std::invalidation tokens interned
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

// Loops that walk a list: each load through a loaded pointer is one level
// deeper, up to the cap on loads
// LISTS16: {{^ *}}259 std-invalidation - Number of std::invalidation block visits
// LISTS16: {{^ *}}289 std-invalidation - Number of std::invalidation facts generated
// LISTS16: {{^ *}}16 std-invalidation - Number of std::invalidation kills applied
// LISTS16: {{^ *}}225 std-invalidation - Number of std::invalidation origins created
// LISTS16: {{^ *}}29 std-invalidation - Number of std::invalidation regions interned
// LISTS16: {{^ *}}30 std-invalidation - Number of std::invalidation tokens interned
// LISTS32: {{^ *}}515 std-invalidation - Number of std::invalidation block visits
// LISTS32: {{^ *}}577 std-invalidation - Number of std::invalidation facts generated
// LISTS32: {{^ *}}32 std-invalidation - Number of std::invalidation kills applied
// LISTS32: {{^ *}}449 std-invalidation - Number of std::invalidation origins created
// LISTS32: {{^ *}}45 std-invalidation - Number of std::invalidation regions interned
// LISTS32: {{^ *}}46 std-invalidation - Number of std::invalidation tokens interned
#ifdef LISTS
struct Node {
  int value;
  Node *next;
};
#define LIST(id)                                                               \
  for (Node *n##id = head; n##id; n##id = n##id->next)                         \
    sink(n##id->value);
void lists(Node *head) {
  REPEAT16(LIST, 1)
#if LISTS > 1
  REPEAT16(LIST, 2)
#endif
}
#endif

// Loops whose pointer moves to the address of its own object's member: each
// iteration's region is one member deeper, up to the cap on path depth
// CHAINS16: {{^ *}}499 std-invalidation - Number of std::invalidation block visits
// CHAINS16: {{^ *}}338 std-invalidation - Number of std::invalidation facts generated
// CHAINS16: {{^ *}}17 std-invalidation - Number of std::invalidation kills applied
// CHAINS16: {{^ *}}256 std-invalidation - Number of std::invalidation origins created
// CHAINS16: {{^ *}}33 std-invalidation - Number of std::invalidation regions interned
// CHAINS16: {{^ *}}34 std-invalidation - Number of std::invalidation tokens interned
// CHAINS32: {{^ *}}995 std-invalidation - Number of std::invalidation block visits
// CHAINS32: {{^ *}}674 std-invalidation - Number of std::invalidation facts generated
// CHAINS32: {{^ *}}33 std-invalidation - Number of std::invalidation kills applied
// CHAINS32: {{^ *}}512 std-invalidation - Number of std::invalidation origins created
// CHAINS32: {{^ *}}49 std-invalidation - Number of std::invalidation regions interned
// CHAINS32: {{^ *}}50 std-invalidation - Number of std::invalidation tokens interned
#ifdef CHAINS
struct Link {
  Link *self;
  int value;
};
#define CHAIN(id)                                                              \
  for (Link *l##id = &root; l##id->value;                                      \
       l##id = reinterpret_cast<Link *>(&l##id->self))                         \
    sink(l##id->value);
void chains() {
  Link root{nullptr, 1};
  REPEAT16(CHAIN, 1)
#if CHAINS > 1
  REPEAT16(CHAIN, 2)
#endif
}
#endif
