// RUN: %clang_cc1 -fsyntax-only -verify=expected -fprofiles -fprofiles-verify-deferred-checks -fblocks -fcxx-exceptions -fdeclspec -std=c++23 %s
// RUN: %clang_cc1 -fsyntax-only -verify=no-profiles -fblocks -fcxx-exceptions -fdeclspec -std=c++23 %s

// std::init / ref_to_uninit (paper §5): a [[ref_to_uninit]] pointer or
// reference must be bound to uninitialized memory, and an unmarked pointer or
// reference must not. This file exercises the rule at variable initialization.

// no-profiles-warning@+1 {{'profiles::enforce' attribute ignored}}
[[profiles::enforce(std::init)]];

int g_init = 0;
int g_init2 = 0;
// Static fixtures supplying uninitialized memory for the pointer/reference
// tests below. A static [[uninit]] is rejected by static_marker (paper section
// 4.2), so suppress that rule here: the test deliberately creates uninitialized
// static storage, and suppression keeps the marker (the source stays
// "uninitialized memory" for the ref_to_uninit checks).
// no-profiles-warning@+1 {{'profiles::suppress' attribute ignored}}
[[profiles::suppress(std::init, rule: "static_marker")]] [[uninit]] int g_uninit;
// no-profiles-warning@+1 {{'profiles::suppress' attribute ignored}}
[[profiles::suppress(std::init, rule: "static_marker")]] [[uninit]] int g_uninit_arr[3];
// no-profiles-warning@+1 {{'profiles::suppress' attribute ignored}}
[[profiles::suppress(std::init, rule: "static_marker")]] [[uninit]] int g_uninit2;
[[ref_to_uninit]] int *allocate(int n);
[[ref_to_uninit]] void *alloc_void();
[[ref_to_uninit]] int &get_uninit_ref();
void h();

void test_pointer_target() {
  int *p1 [[ref_to_uninit]] = &g_uninit; // OK
  int *p2 [[ref_to_uninit]] = &g_init;   // expected-error {{pointer marked '[[ref_to_uninit]]' must refer to uninitialized memory under profile 'std::init'}}
  int *p3 = &g_uninit;                    // expected-error {{pointer to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}
  int *p4 = &g_init;                      // OK
  int *p5 = nullptr;                      // OK
  (void)p1; (void)p2; (void)p3; (void)p4; (void)p5;
}

void test_pointer_sources() {
  int *base [[ref_to_uninit]] = &g_uninit;
  int *from_ptr [[ref_to_uninit]] = base;           // OK: base is [[ref_to_uninit]]
  int *from_array [[ref_to_uninit]] = g_uninit_arr; // OK: array-to-pointer decay
  int *from_call [[ref_to_uninit]] = allocate(3);   // OK: [[ref_to_uninit]] return
  int *bad_from_array = g_uninit_arr;               // expected-error {{pointer to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}
  int *bad_from_call = allocate(3);                 // expected-error {{pointer to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}
  (void)base; (void)from_ptr; (void)from_array; (void)from_call;
  (void)bad_from_array; (void)bad_from_call;
}

// An explicit pointer-to-pointer cast of a [[ref_to_uninit]] pointer is itself
// [[ref_to_uninit]] (paper §4.3); the cast does not launder the marking.
void test_pointer_casts() {
  void *vp [[ref_to_uninit]] = &g_uninit;
  int *c1 [[ref_to_uninit]] = (int *)vp; // OK
  int *c2 = (int *)vp;                    // expected-error {{pointer to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}

  int *sc1 [[ref_to_uninit]] = static_cast<int *>(vp);      // OK
  int *sc2 = static_cast<int *>(vp);                         // expected-error {{pointer to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}
  int *rc1 [[ref_to_uninit]] = reinterpret_cast<int *>(vp); // OK
  int *rc2 = reinterpret_cast<int *>(vp);                    // expected-error {{pointer to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}

  // An initialized pointer round-tripped through a cast stays initialized.
  void *vi = &g_init;
  int *ci1 = (int *)vi;                   // OK
  int *ci2 [[ref_to_uninit]] = (int *)vi; // expected-error {{pointer marked '[[ref_to_uninit]]' must refer to uninitialized memory under profile 'std::init'}}

  // Casting a [[ref_to_uninit]]-returning call result propagates the marking.
  int *cc1 [[ref_to_uninit]] = (int *)alloc_void(); // OK
  int *cc2 = (int *)alloc_void();                    // expected-error {{pointer to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}

  // Trust model: a pointer manufactured from an integer is not propagated.
  int *ti = reinterpret_cast<int *>(0xdeadbeef); // OK

  // Deref of a cast routes back through the pointer recognizer.
  int &dr [[ref_to_uninit]] = *(int *)vp; // OK

  (void)c1; (void)c2; (void)sc1; (void)sc2; (void)rc1; (void)rc2;
  (void)vi; (void)ci1; (void)ci2; (void)cc1; (void)cc2; (void)ti; (void)dr;
}

namespace std {
template <class To, class From> constexpr To bit_cast(const From &from) noexcept;
template <class T> constexpr T *launder(T *p) noexcept;
} // namespace std

// std::bit_cast between object pointer types and std::launder yield their
// argument's pointer value, as a pointer cast does
void test_pointer_identity_functions() {
  int *p [[ref_to_uninit]] = &g_uninit;
  char *b1 [[ref_to_uninit]] = std::bit_cast<char *>(p); // OK
  char *b2 = std::bit_cast<char *>(p);                    // expected-error {{pointer to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}
  int *l1 [[ref_to_uninit]] = std::launder(p);            // OK
  int *l2 = std::launder(p);                               // expected-error {{pointer to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}
  int *i = &g_init;
  char *b3 = std::bit_cast<char *>(i);                    // OK
  char *b4 [[ref_to_uninit]] = std::bit_cast<char *>(i); // expected-error {{pointer marked '[[ref_to_uninit]]' must refer to uninitialized memory under profile 'std::init'}}
  int *l3 [[ref_to_uninit]] = std::launder(i);            // expected-error {{pointer marked '[[ref_to_uninit]]' must refer to uninitialized memory under profile 'std::init'}}
  (void)b1; (void)b2; (void)l1; (void)l2; (void)b3; (void)b4; (void)l3;
}

void test_reference_target() {
  int &r1 [[ref_to_uninit]] = g_uninit; // OK
  int &r2 [[ref_to_uninit]] = g_init;   // expected-error {{reference marked '[[ref_to_uninit]]' must refer to uninitialized memory under profile 'std::init'}}
  int &r3 = g_uninit;                   // expected-error {{reference to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}
  int &r4 = g_init;                     // OK
  int *p [[ref_to_uninit]] = &g_uninit;
  int &r5 [[ref_to_uninit]] = *p;       // OK: *p denotes uninitialized storage
  // A [[ref_to_uninit]] reference is itself a source of uninitialized storage,
  // symmetric to the [[ref_to_uninit]] pointer-copy case.
  int &r6 [[ref_to_uninit]] = r1;       // OK: r1 refers to uninitialized memory
  int &r7 = r1;                         // expected-error {{reference to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}
  (void)r1; (void)r2; (void)r3; (void)r4; (void)r5; (void)r6; (void)r7; (void)p;
}

// A reference cast (an explicit cast yielding a glvalue) denotes the same
// storage as its operand, and a [[ref_to_uninit]]-returning reference call
// denotes uninitialized storage. Symmetric to the pointer side.
void test_reference_casts() {
  int &cr1 [[ref_to_uninit]] = static_cast<int &>(g_uninit); // OK
  int &cr2 = static_cast<int &>(g_uninit);                    // expected-error {{reference to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}
  int &cr3 [[ref_to_uninit]] = (int &)g_init;                 // expected-error {{reference marked '[[ref_to_uninit]]' must refer to uninitialized memory under profile 'std::init'}}

  int &gr1 [[ref_to_uninit]] = get_uninit_ref(); // OK
  int &gr2 = get_uninit_ref();                    // expected-error {{reference to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}

  // Address of a reference cast routes back through the pointer recognizer.
  int *p [[ref_to_uninit]] = &(int &)g_uninit; // OK

  (void)cr1; (void)cr2; (void)cr3; (void)gr1; (void)gr2; (void)p;
}

// A conversion-requiring reference binding materializes a *new* temporary
// initialized from the source's value: the reference binds initialized
// storage, so no ref_to_uninit binding diagnostic applies -- the value load
// from the [[uninit]] source is the flow-based read pass's (which fires
// below). A same-type binding builds no temporary and keeps its rejection.
void take_long(long l);
void test_temporary_binding_is_initialized() {
  int u [[uninit]]; // expected-note {{variable 'u' is declared here}}
  const long &r = u; // expected-error {{variable 'u' is read before initialization under profile 'std::init'}}
  (void)r;
}
void test_temporary_by_value_flavor() {
  int u [[uninit]]; // expected-note {{variable 'u' is declared here}}
  take_long(u); // expected-error {{variable 'u' is read before initialization under profile 'std::init'}}
}
void test_same_type_binding_still_fires() {
  int u [[uninit]];
  const int &r2 = u; // expected-error {{reference to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}
  (void)r2;
}
// The marked direction is symmetric: a marked reference bound to a fresh
// temporary refers to *initialized* memory and is rejected.
struct TempAgg { int m; };
void test_marked_binding_to_temporary_rejected() {
  int u [[uninit]]; // expected-note {{variable 'u' is declared here}}
  long &&rr [[ref_to_uninit]] = u; // expected-error {{reference marked '[[ref_to_uninit]]' must refer to uninitialized memory under profile 'std::init'}} \
                                   // expected-error {{variable 'u' is read before initialization under profile 'std::init'}}
  TempAgg &&sr [[ref_to_uninit]] = TempAgg(); // expected-error {{reference marked '[[ref_to_uninit]]' must refer to uninitialized memory under profile 'std::init'}}
  (void)rr; (void)sr;
}
// A *pointer-typed* temporary is the deliberate exception: its value refers
// to the same storage the source did, so the qualification-conversion
// binding shapes classify by the pointee, exactly as without the temporary.
void test_pointer_temporary_binding(int *q) {
  const int *const &rp1 = q;                         // OK: unmarked value, unmarked target
  const int *const &rp2 [[ref_to_uninit]] = q;       // expected-error {{reference marked '[[ref_to_uninit]]' must refer to uninitialized memory under profile 'std::init'}}
  const int *const &rp3 = allocate(1);               // expected-error {{reference to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}
  const int *const &rp4 [[ref_to_uninit]] = allocate(1); // OK: marked value, marked target
  (void)rp1; (void)rp2; (void)rp3; (void)rp4;
}

// Pass-through sources are transparent to their operand: a single-element
// braced initializer is looked through to its element, a conditional is
// uninitialized if either arm is, and a comma yields its right operand.
void test_braced_pointer() {
  int *b1 [[ref_to_uninit]] = {&g_uninit}; // OK
  int *b2 = {&g_uninit};                    // expected-error {{pointer to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}
  int *b3 [[ref_to_uninit]] = {&g_init};    // expected-error {{pointer marked '[[ref_to_uninit]]' must refer to uninitialized memory under profile 'std::init'}}
  int *b4 = {&g_init};                       // OK
  // Empty {} value-initializes to nullptr, like = nullptr: a null source is
  // consistent with marked and unmarked targets alike (paper §8, §4.3; see
  // test_null_sources).
  int *b5 [[ref_to_uninit]] = {};            // OK
  int *b6 = {};                              // OK
  (void)b1; (void)b2; (void)b3; (void)b4; (void)b5; (void)b6;
}

void test_braced_reference() {
  int &r1 [[ref_to_uninit]] = {g_uninit}; // OK
  int &r2 = {g_uninit};                    // expected-error {{reference to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}
  int &r3 [[ref_to_uninit]] = {g_init};    // expected-error {{reference marked '[[ref_to_uninit]]' must refer to uninitialized memory under profile 'std::init'}}
  int &r4 = {g_init};                       // OK
  (void)r1; (void)r2; (void)r3; (void)r4;
}

// A conditional source whose arms disagree is rejected for a marked target
// as for an unmarked one (P4222R2 §4.9).
void test_conditional_pointer(bool c) {
  int *p1 = c ? &g_uninit : &g_init;                       // expected-error {{pointer to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}
  int *p2 [[ref_to_uninit]] = c ? &g_uninit : &g_uninit2;  // OK: both arms uninitialized
  int *p3 [[ref_to_uninit]] = c ? &g_uninit : &g_init;     // expected-error {{pointer marked '[[ref_to_uninit]]' must refer to uninitialized memory under profile 'std::init'}}
  int *p4 [[ref_to_uninit]] = c ? &g_init : &g_init2;      // expected-error {{pointer marked '[[ref_to_uninit]]' must refer to uninitialized memory under profile 'std::init'}}
  int *p5 = c ? &g_init : &g_init2;                        // OK
  (void)p1; (void)p2; (void)p3; (void)p4; (void)p5;
}

void test_conditional_reference(bool c) {
  int &r1 [[ref_to_uninit]] = c ? g_uninit : g_uninit2; // OK
  int &r2 = c ? g_uninit : g_init;                       // expected-error {{reference to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}
  int &r3 [[ref_to_uninit]] = c ? g_init : g_init2;      // expected-error {{reference marked '[[ref_to_uninit]]' must refer to uninitialized memory under profile 'std::init'}}
  int &r4 = c ? g_init : g_init2;                        // OK
  (void)r1; (void)r2; (void)r3; (void)r4;
}

// `this` denotes the current object: initialized in a member function, so a
// marked pointer or reference to an initialized member is rejected (the
// P4222R2 §4.5 accessor mirror); in a constructor, a member a mem-initializer
// or the body binds to a marked target is live once its own initializer has
// run, and the current object is under construction -- unclassified -- in a
// default member initializer and in a lambda.
struct ThisObject {
  int x = 1;
  int y [[uninit]];
  int *nsd [[ref_to_uninit]] = &x; // OK: under construction
  int *ptr [[ref_to_uninit]];
  ThisObject() : ptr{&x} {} // expected-error {{pointer marked '[[ref_to_uninit]]' must refer to uninitialized memory under profile 'std::init'}}
  ThisObject(int) : ptr{&y} {
    int *p [[ref_to_uninit]] = &x; // expected-error {{pointer marked '[[ref_to_uninit]]' must refer to uninitialized memory under profile 'std::init'}}
    auto l = [this] { int *q [[ref_to_uninit]] = &x; (void)q; }; // OK: under construction
    (void)p; (void)l;
  }
  int &f1 [[ref_to_uninit]] () { return x; }         // expected-error {{reference marked '[[ref_to_uninit]]' must refer to uninitialized memory under profile 'std::init'}}
  int *f2 [[ref_to_uninit]] () { return &x; }        // expected-error {{pointer marked '[[ref_to_uninit]]' must refer to uninitialized memory under profile 'std::init'}}
  int *f3 [[ref_to_uninit]] () { return &this->x; }  // expected-error {{pointer marked '[[ref_to_uninit]]' must refer to uninitialized memory under profile 'std::init'}}
  int &f4 [[ref_to_uninit]] () { return (*this).x; } // expected-error {{reference marked '[[ref_to_uninit]]' must refer to uninitialized memory under profile 'std::init'}}
  int &f5 [[ref_to_uninit]] () { return y; }         // OK: y is [[uninit]]
  int &f6() { return y; }                            // expected-error {{reference to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}
  void g() {
    int *p [[ref_to_uninit]] = &x; // expected-error {{pointer marked '[[ref_to_uninit]]' must refer to uninitialized memory under profile 'std::init'}}
    auto l = [this] { int *q [[ref_to_uninit]] = &x; (void)q; }; // expected-error {{pointer marked '[[ref_to_uninit]]' must refer to uninitialized memory under profile 'std::init'}}
    (void)p; (void)l;
  }
};

// A structured binding names the member or element it decomposes, marker
// included.
struct MarkedPair {
  int *p;
  int *q [[ref_to_uninit]];
};
void test_structured_binding_marker() {
  MarkedPair sp{&g_init, &g_uninit};
  auto [x1, y1] = sp;
  int *z1 = y1;                   // expected-error {{pointer to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}
  int *z2 [[ref_to_uninit]] = y1; // OK
  int *z3 = x1;                   // OK
  auto &[x2, y2] = sp;
  int *z4 = y2;                   // expected-error {{pointer to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}
  int *z5 [[ref_to_uninit]] = y2; // OK
  y2 = &g_uninit;                 // OK: the marked field q's own reseat
  y2 = &g_init;                   // expected-error {{pointer marked '[[ref_to_uninit]]' must refer to uninitialized memory under profile 'std::init'}}
  (void)z1; (void)z2; (void)z3; (void)z4; (void)z5;
}

// A reference to a *const* pointer, or an rvalue reference to a pointer, is a
// read-only alias bound by the pointer's value: it needs the marker exactly as
// a pointer copy does, and a materialized pointer temporary is bound by value
// too.
void take_ptr_rref(int *&&);
void take_ptr_cref(int *const &);
void take_ptr_cref_marked(int *const &r [[ref_to_uninit]]);
template <typename T> void forward_ptr(T &&);
void test_pointer_alias_read_only() {
  int *mp [[ref_to_uninit]] = &g_uninit;
  int *ip = &g_init;
  int *&&r1 = &g_uninit;                       // expected-error {{reference to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}
  const int *const &r2 = &g_uninit;            // expected-error {{reference to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}
  int *const &r3 = mp;                         // expected-error {{reference to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}
  int *const &r4 [[ref_to_uninit]] = mp;       // OK
  const int *const &r5 [[ref_to_uninit]] = mp; // OK
  int *const &r6 [[ref_to_uninit]] = ip;       // expected-error {{reference marked '[[ref_to_uninit]]' must refer to uninitialized memory under profile 'std::init'}}
  take_ptr_rref(&g_uninit);                    // expected-error {{reference to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}
  take_ptr_cref(mp);                           // expected-error {{reference to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}
  take_ptr_cref_marked(mp);                    // OK
  take_ptr_cref_marked(ip);                    // expected-error {{reference marked '[[ref_to_uninit]]' must refer to uninitialized memory under profile 'std::init'}}
  forward_ptr(&g_uninit);                      // expected-error {{reference to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}
  (void)r1; (void)r2; (void)r3; (void)r4; (void)r5; (void)r6;
}

// A reference to a *non-const* pointer is a mutable alias of the pointer
// object, whose marking it cannot carry: neither the binding nor a store
// through the alias is checked, and neither is a store through an unnamed
// lvalue.
void test_pointer_alias_mutable() {
  int *mp [[ref_to_uninit]] = &g_uninit;
  int *&rm = mp;  // OK: aliases the pointer object
  rm = &g_uninit; // OK: unknown target marking
  rm = &g_init;   // OK: unknown target marking
  int **pp = &mp; // OK: points to the pointer object
  *pp = &g_uninit; // OK: unknown target marking
  *pp = &g_init;   // OK: unknown target marking
  forward_ptr(mp); // OK: T&& deduces int *&, a mutable alias
  (void)rm; (void)pp;
}

// The GNU `a ?: b` form classifies like the equivalent plain conditional:
// the common operand doubles as the true arm. Named pointers keep the
// conditions free of always-true address-of warnings; an unmarked pointer
// parameter is a trusted Initialized source, a marked one Uninitialized.
void test_gnu_conditional_pointer(int *q, int *q2, int *up [[ref_to_uninit]]) {
  int *p1 = up ?: q;                   // expected-error {{pointer to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}
  int *p2 [[ref_to_uninit]] = up ?: q; // expected-error {{pointer marked '[[ref_to_uninit]]' must refer to uninitialized memory under profile 'std::init'}}
  int *p3 [[ref_to_uninit]] = q ?: q2; // expected-error {{pointer marked '[[ref_to_uninit]]' must refer to uninitialized memory under profile 'std::init'}}
  int *p4 = q ?: q2;                   // OK
  int *p5 = q ?: &g_uninit;            // expected-error {{pointer to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}
  (void)p1; (void)p2; (void)p3; (void)p4; (void)p5;
}

// A read through a GNU conditional over pointers fires like the plain form;
// a write through either conditional stays the top-level marker trust's
// (parity, both silent).
void test_gnu_conditional_read_write(int *q, int *p [[ref_to_uninit]], bool c) {
  int y1 = *(c ? q : p); // expected-error {{read through a '[[ref_to_uninit]]' pointer or reference accesses uninitialized memory under profile 'std::init'}}
  int y2 = *(q ?: p);    // expected-error {{read through a '[[ref_to_uninit]]' pointer or reference accesses uninitialized memory under profile 'std::init'}}
  *(c ? q : p) = 1;      // OK: top-level marker trust (write initializes the pointee)
  *(q ?: p) = 1;         // OK: same, GNU spelling
  (void)y1; (void)y2;
}

void test_comma_pointer() {
  int *p1 = (h(), &g_uninit);                    // expected-error {{pointer to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}
  int *p2 [[ref_to_uninit]] = (h(), &g_uninit);  // OK
  int *p3 [[ref_to_uninit]] = (h(), &g_init);    // expected-error {{pointer marked '[[ref_to_uninit]]' must refer to uninitialized memory under profile 'std::init'}}
  int *p4 = (h(), &g_init);                      // OK
  (void)p1; (void)p2; (void)p3; (void)p4;
}

void test_comma_reference() {
  int &r1 [[ref_to_uninit]] = (h(), g_uninit); // OK
  int &r2 = (h(), g_uninit);                    // expected-error {{reference to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}
  int &r3 [[ref_to_uninit]] = (h(), g_init);    // expected-error {{reference marked '[[ref_to_uninit]]' must refer to uninitialized memory under profile 'std::init'}}
  int &r4 = (h(), g_init);                       // OK
  (void)r1; (void)r2; (void)r3; (void)r4;
}

void test_assignment() {
  int *p [[ref_to_uninit]] = &g_uninit;
  p = &g_uninit; // OK
  p = &g_init;   // expected-error {{pointer marked '[[ref_to_uninit]]' must refer to uninitialized memory under profile 'std::init'}}
  int *q = &g_init;
  q = &g_uninit; // expected-error {{pointer to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}
  q = &g_init;   // OK
  q = nullptr;   // OK
  // no-profiles-warning@+1 {{'profiles::suppress' attribute ignored}}
  [[profiles::suppress(std::init)]] { q = &g_uninit; } // OK: suppressed
  (void)p; (void)q;
}

// Assignment through indirection: the assigned-to pointer is reached by
// dereference or subscript and names no declaration, so its marking is
// unknown and neither direction is checked.
void test_assignment_indirect() {
  int *p = nullptr;
  int **pp = &p;
  *pp = &g_uninit;   // OK: unknown target marking
  *pp = &g_init;     // OK
  (*pp) = &g_uninit; // OK: unknown target marking
  *pp = new int;     // OK: unknown target marking
  *pp = new int(0);  // OK

  int *arr[3] = {};
  arr[0] = &g_uninit; // OK: unknown target marking
  arr[1] = &g_init;   // OK
  (void)pp; (void)arr;
}

// A conditional, comma, or GNU `?:` assignment target stores to whichever
// pointer the chosen arm names: arms that agree on their marking are checked
// under it, and arms of mixed marking are accepted in both directions (the
// source must suit whichever arm is chosen; either marking answer would
// reject one legal combination).
void test_conditional_assignment_target(bool c) {
  int *p [[ref_to_uninit]] = &g_uninit;
  int *q [[ref_to_uninit]] = &g_uninit2;
  int *r = &g_init;
  int *s = &g_init2;
  (c ? p : q) = &g_uninit; // OK: both arms marked, uninitialized source
  (c ? p : q) = &g_init;   // expected-error {{pointer marked '[[ref_to_uninit]]' must refer to uninitialized memory under profile 'std::init'}}
  (c ? r : s) = &g_init;   // OK: both arms unmarked, initialized source
  (c ? r : s) = &g_uninit; // expected-error {{pointer to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}
  (c ? p : r) = &g_uninit; // OK: mixed marking
  (c ? p : r) = &g_init;   // OK: mixed marking
  (h(), p) = &g_init;      // expected-error {{pointer marked '[[ref_to_uninit]]' must refer to uninitialized memory under profile 'std::init'}}
  (q ?: p) = &g_init;      // expected-error {{pointer marked '[[ref_to_uninit]]' must refer to uninitialized memory under profile 'std::init'}}
  (void)p; (void)q; (void)r; (void)s;
}

// A store through a conditional target initializes whichever arm is chosen:
// each arm is initialized on some path, so an unmarked binding is accepted,
// and on no path definitely, so a marked binding is not forced.
void test_conditional_store_credit(bool c) {
  int u [[uninit]], u2 [[uninit]];
  (c ? u : u2) = 5;
  int *a = &u;                    // OK: the store may have initialized 'u'
  int *b [[ref_to_uninit]] = &u2; // OK: 'u2' is not initialized on every path
  (void)a; (void)b;
}

// A store whose conditional target names one pointer on every arm reseats
// it to the store's source: p refers to u2 from there on, and u keeps its
// state.
void test_conditional_reseat(bool c) {
  int u [[uninit]], u2 [[uninit]];
  int *p [[ref_to_uninit]] = &u;
  *p = 1;
  int *m0 [[ref_to_uninit]] = p; // expected-error {{pointer marked '[[ref_to_uninit]]' must refer to uninitialized memory under profile 'std::init'}}
  (c ? p : p) = &u2;
  int *m [[ref_to_uninit]] = p;  // OK: p refers to u2, which is uninitialized
  (void)m0; (void)m;
}

void test_suppress() {
  // no-profiles-warning@+1 {{'profiles::suppress' attribute ignored}}
  [[profiles::suppress(std::init, rule: "ref_to_uninit")]] int *s = &g_uninit; // OK: suppressed
  // no-profiles-warning@+1 {{'profiles::suppress' attribute ignored}}
  [[profiles::suppress(std::init)]] int *s2 [[ref_to_uninit]] = &g_init;       // OK: suppressed
  (void)s; (void)s2;
}

void take_uninit_ptr(int *p [[ref_to_uninit]]);
void take_uninit_ref(int &r [[ref_to_uninit]]);
void take_ptr(int *p);
void take_ref(const int &r);
void uninitialized_fill(int *r [[ref_to_uninit]], int val);

void test_call_arguments() {
  take_uninit_ptr(&g_uninit);    // OK
  take_uninit_ptr(&g_init);      // expected-error {{pointer marked '[[ref_to_uninit]]' must refer to uninitialized memory under profile 'std::init'}}
  take_uninit_ptr(g_uninit_arr); // OK: array-to-pointer decay
  take_uninit_ref(g_uninit);     // OK
  take_uninit_ref(g_init);       // expected-error {{reference marked '[[ref_to_uninit]]' must refer to uninitialized memory under profile 'std::init'}}

  take_ptr(&g_uninit);           // expected-error {{pointer to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}
  take_ptr(&g_init);             // OK
  take_ref(g_uninit);            // expected-error {{reference to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}
  take_ref(g_init);              // OK

  // A [[ref_to_uninit]] reference argument matches a [[ref_to_uninit]] reference
  // parameter, and is rejected for an unmarked one.
  int &ru [[ref_to_uninit]] = g_uninit;
  take_uninit_ref(ru);           // OK
  take_ref(ru);                  // expected-error {{reference to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}
  (void)ru;

  // The worked example from paper §5.
  int a1[] = {1, 2, 3};
  [[uninit]] int a2[3];
  uninitialized_fill(a1, 10); // expected-error {{pointer marked '[[ref_to_uninit]]' must refer to uninitialized memory under profile 'std::init'}}
  uninitialized_fill(a2, 10); // OK

  // no-profiles-warning@+1 {{'profiles::suppress' attribute ignored}}
  [[profiles::suppress(std::init)]] { take_ptr(&g_uninit); } // OK: suppressed
}

// A null pointer refers to no object, so it is consistent with a marked
// target -- the marker means "zero or more uninitialized objects" (paper §8)
// -- and with an unmarked one (the paper §4.3 f1(p2) example): it classifies
// as unknown storage. This covers the literal forms and a named local whose
// declaration initializer is null.
void test_null_sources() {
  take_uninit_ptr(nullptr); // OK: null literal for a marked param
  take_uninit_ptr(0);       // OK: literal zero
  take_ptr(nullptr);        // OK

  int *p2 = nullptr;
  take_uninit_ptr(p2); // OK: the paper §4.3 example
  take_ptr(p2);        // OK

  int *q [[ref_to_uninit]] = p2; // OK: null is not affirmatively initialized
  int *q2 = p2;                  // OK
  (void)q; (void)q2;

  int *z = {};            // value-initializes to null, like = nullptr
  take_uninit_ptr(z);     // OK
  int *zb [[ref_to_uninit]] = {nullptr}; // OK: braced null recurses to the literal
  (void)zb;

  // The null-init classification is by form: an unmarked pointer is not
  // flow-tracked, so a reassignment after the null declaration is not seen
  // and passing the now-initialized pointer to a marked parameter is an
  // accepted missed diagnostic.
  int *r = nullptr;
  r = &g_init;
  take_uninit_ptr(r); // accepted: missed diagnostic (an unmarked pointer is not tracked)
}

// A zero-initialized *global* null pointer stays classified initialized:
// an extern pointer may be initialized elsewhere (another translation unit),
// and keeping globals initialized preserves the marked-direction
// diagnostics. Deliberate residual strictness.
int *g_null_ptr;
void test_null_global() {
  take_uninit_ptr(g_null_ptr); // expected-error {{pointer marked '[[ref_to_uninit]]' must refer to uninitialized memory under profile 'std::init'}}
}

// A static local is excluded for the same reason as a global (not
// function-local state; hasLocalStorage is the gate).
void test_null_static_local() {
  static int *sp = nullptr;
  take_uninit_ptr(sp); // expected-error {{pointer marked '[[ref_to_uninit]]' must refer to uninitialized memory under profile 'std::init'}}
}

// A *parameter* is excluded too: a ParmVarDecl's initializer is its default
// argument, which is not the parameter's value on most calls -- a
// defaulted-null parameter may be passed any caller pointer, so it must keep
// drawing the marked-target diagnostic.
void null_default_param(int *cp = nullptr) {
  take_uninit_ptr(cp); // expected-error {{pointer marked '[[ref_to_uninit]]' must refer to uninitialized memory under profile 'std::init'}}
}

// At the *call site* an omitted defaulted argument is the null literal
// itself: fine for a marked parameter.
void null_default_marked(int *p [[ref_to_uninit]] = nullptr);
void test_null_default_marked_param() {
  null_default_marked();        // OK: the null default argument
  null_default_marked(nullptr); // OK
}

// A *marked* pointer initialized to null keeps its marker classification as
// a source: the explicit marker is respected over the null initializer.
void test_null_init_marked_decl() {
  int *m [[ref_to_uninit]] = nullptr;
  int *m2 = m; // expected-error {{pointer to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}
  (void)m2;
}

// A defaulted pointer or reference argument is judged against the parameter's
// [[ref_to_uninit]] marking where it is declared, once; a call that uses the
// default is not a binding site of its own.
void def_uninit_ptr(int *p [[ref_to_uninit]] = &g_uninit);
void def_uninit_ptr_bad(int *p [[ref_to_uninit]] = &g_init); // expected-error {{pointer marked '[[ref_to_uninit]]' must refer to uninitialized memory under profile 'std::init'}}
void def_ptr(int *p = &g_init);
void def_ptr_bad(int *p = &g_uninit); // expected-error {{pointer to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}
void def_uninit_ref(int &r [[ref_to_uninit]] = g_uninit);
void def_uninit_ref_bad(int &r [[ref_to_uninit]] = g_init); // expected-error {{reference marked '[[ref_to_uninit]]' must refer to uninitialized memory under profile 'std::init'}}
void def_ref(int &r = g_init);
void def_ref_bad(int &r = g_uninit); // expected-error {{reference to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}
// A suppression for a default argument belongs on the declaration.
// no-profiles-warning@+1 {{'profiles::suppress' attribute ignored}}
[[profiles::suppress(std::init)]] void def_ptr_bad_suppressed(int *p = &g_uninit);

void test_default_arguments() {
  def_uninit_ptr();         // OK
  def_uninit_ptr_bad();     // OK: judged at the declaration
  def_ptr();                // OK
  def_ptr_bad();            // OK: judged at the declaration
  def_uninit_ref();         // OK
  def_uninit_ref_bad();     // OK: judged at the declaration
  def_ref();                // OK
  def_ref_bad();            // OK: judged at the declaration
  def_ptr_bad_suppressed(); // OK

  // An explicit argument is a binding of its own.
  def_ptr_bad(&g_init); // OK
  def_ptr(&g_uninit);   // expected-error {{pointer to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}

  // A suppression around the call has no default-argument tokens in its
  // dominion; the call binds nothing of its own to suppress.
  // no-profiles-warning@+1 {{'profiles::suppress' attribute ignored}}
  [[profiles::suppress(std::init)]] { def_ptr_bad(); } // OK
}

// Call arguments are checked at parameter copy-initialization, which also
// covers call forms that never reach GatherArgumentsForCall: calls to objects
// of class type (functors, lambdas) and overloaded operators (member and
// non-member).
struct MarkedFunctor {
  void operator()(int *p [[ref_to_uninit]]);
};
struct UnmarkedFunctor {
  void operator()(int *p);
};

void test_functor_arguments() {
  MarkedFunctor mf;
  mf(&g_uninit); // OK
  mf(&g_init);   // expected-error {{pointer marked '[[ref_to_uninit]]' must refer to uninitialized memory under profile 'std::init'}}
  UnmarkedFunctor uf;
  uf(&g_init);   // OK
  uf(&g_uninit); // expected-error {{pointer to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}

  // no-profiles-warning@+1 {{'profiles::suppress' attribute ignored}}
  [[profiles::suppress(std::init)]] { uf(&g_uninit); } // OK: suppressed
}

void test_lambda_arguments() {
  auto l = [](int *p [[ref_to_uninit]]) {};
  l(&g_uninit); // OK
  l(&g_init);   // expected-error {{pointer marked '[[ref_to_uninit]]' must refer to uninitialized memory under profile 'std::init'}}
}

// A class-scope default argument is judged when its tokens are parsed, at the
// end of the class; call forms that never reach GatherArgumentsForCall --
// functors in both spellings, lambdas, and C++23 subscript operators -- are
// not binding sites of their own.
struct BadDefaultFunctor {
  void operator()(int *p = &g_uninit);        // expected-error {{pointer to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}
  void operator[](int i, int *p = &g_uninit); // expected-error {{pointer to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}
};
void test_defaulted_argument_call_forms(BadDefaultFunctor f) {
  f();            // OK: judged at the declaration
  f.operator()(); // OK
  f[0];           // OK
  auto l = [](int *p = &g_uninit) {}; // expected-error {{pointer to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}
  l();            // OK: judged at the declaration
}

// The enable_if machinery builds defaulted arguments under a SFINAE trap; the
// default argument was judged at its declaration, so the trap sees nothing.
void enable_if_default(int *p = &g_uninit) __attribute__((enable_if(true, ""))); // expected-error {{pointer to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}
void test_enable_if_defaulted_argument() {
  enable_if_default(); // OK: judged at the declaration
}

// A template's default argument is judged once per instantiation, at its own
// tokens, when a call first uses it.
template <class T> void def_tmpl(T *p = &g_uninit); // expected-error {{pointer to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}
void test_template_default_argument() {
  def_tmpl<int>(); // expected-note {{in instantiation of default function argument expression for 'def_tmpl<int>' required here}}
  def_tmpl<int>(); // OK: the instantiated default argument is reused
}

// A call with no declared callee (through a function pointer) has no
// parameter declaration that could carry [[ref_to_uninit]], so its arguments
// are checked as unmarked targets (paper §7.2: passing uninitialized memory
// needs an appropriately declared callee). That holds even when the pointer
// happens to point at a function whose parameter is marked -- the marker is a
// declaration property, invisible through the pointer (paper §1.3, local
// analysis); suppress at the call if the flow is intended.
void test_fnptr_call_arguments(void (*fp)(int *), void (*fr)(int &)) {
  fp(&g_init);   // OK
  fp(&g_uninit); // expected-error {{pointer to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}
  int *rtu [[ref_to_uninit]] = &g_uninit;
  fp(rtu);       // expected-error {{pointer to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}
  fr(g_init);    // OK
  fr(g_uninit);  // expected-error {{reference to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}

  void (*marked)(int *) = take_uninit_ptr;
  marked(&g_uninit); // expected-error {{pointer to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}

  // no-profiles-warning@+1 {{'profiles::suppress' attribute ignored}}
  [[profiles::suppress(std::init)]] { fp(&g_uninit); } // OK: suppressed
  (void)rtu;
}

// Decl-less like the declared-callee argument site; the dependent callee type
// keeps the call unchecked on the pattern, so it fires once, at instantiation.
template <typename T>
void template_fnptr_call_arg(void (*fp)(T *)) {
  fp(&g_uninit); // expected-error {{pointer to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}
}
template void template_fnptr_call_arg<int>(void (*)(int *)); // expected-note {{in instantiation of function template specialization 'template_fnptr_call_arg<int>' requested here}}

// A variadic (...) argument never reaches parameter copy-initialization, and
// a ... parameter cannot carry [[ref_to_uninit]], so a pointer passed through
// it is checked as an unmarked target (paper §7.2). A *value* passed through
// ... is promoted with an ordinary lvalue-to-rvalue load, so its read is the
// read-through chokepoint's, not this site's.
void vf(int, ...);

void test_variadic_arguments() {
  vf(0, &g_init);      // OK
  vf(0, &g_uninit);    // expected-error {{pointer to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}
  int *rtu [[ref_to_uninit]] = &g_uninit;
  vf(0, rtu);          // expected-error {{pointer to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}
  vf(0, g_uninit_arr); // expected-error {{pointer to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}
  vf(0, *rtu);         // expected-error {{read through a '[[ref_to_uninit]]' pointer or reference accesses uninitialized memory under profile 'std::init'}}

  // Through a variadic function pointer: the named arguments are the
  // no-declared-callee site's, the ... arguments this one's -- exactly one
  // diagnostic either way.
  void (*vfp)(int, ...) = vf;
  vfp(0, &g_uninit);   // expected-error {{pointer to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}

  // no-profiles-warning@+1 {{'profiles::suppress' attribute ignored}}
  [[profiles::suppress(std::init)]] { vf(0, &g_uninit); } // OK: suppressed
  (void)rtu;
}

// A variadic argument with a non-dependent source is reported at the
// definition and again at each instantiation, which rebuilds the call and
// re-promotes the argument.
template <typename T>
void template_variadic_arg() {
  vf(0, &g_uninit); // expected-error 2 {{pointer to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}
}
template void template_variadic_arg<int>(); // expected-note {{in instantiation of function template specialization 'template_variadic_arg<int>' requested here}}

// A call to an object of class type promotes its variadic arguments in its
// own loop (Sema::BuildCallToObjectOfClassType), distinct from
// GatherArgumentsForCall's; both are hooked, so variadic functors and
// variadic lambdas are covered too.
struct VariadicFunctor {
  void operator()(int, ...);
};

void test_variadic_functor_arguments() {
  VariadicFunctor f;
  f(0, &g_init);   // OK
  f(0, &g_uninit); // expected-error {{pointer to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}
  auto l = [](int, ...) {};
  l(0, &g_init);   // OK
  l(0, &g_uninit); // expected-error {{pointer to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}
}

// A surrogate call converts to a function pointer and calls through it, so
// its named arguments are the no-declared-callee site's.
struct Surrogate {
  using FP = void (*)(int *);
  operator FP();
};

void test_surrogate_call_arguments() {
  Surrogate s;
  s(&g_init);   // OK
  s(&g_uninit); // expected-error {{pointer to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}
}

// An init-capture is a binding: a capture cannot carry [[ref_to_uninit]], so
// capturing a pointer or reference to uninitialized memory is always the
// unmarked-direction violation.
void test_init_captures() {
  auto c1 = [p = &g_init] { (void)p; };   // OK
  auto c2 = [p = &g_uninit] { (void)p; }; // expected-error {{pointer to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}
  int *rtu [[ref_to_uninit]] = &g_uninit;
  auto c3 = [&r = *rtu] { (void)r; }; // expected-error {{reference to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}
  auto c4 = [q = rtu] { (void)q; };   // expected-error {{pointer to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}
  auto c5 = [v = g_init] { (void)v; }; // OK: a by-value int copy is not a binding
  // no-profiles-warning@+1 {{'profiles::suppress' attribute ignored}}
  [[profiles::suppress(std::init)]] {
    auto c6 = [p = &g_uninit] { (void)p; }; // OK: suppressed
    (void)c6;
  }
  (void)c1; (void)c2; (void)c3; (void)c4; (void)c5;
}

// An init-capture inside a template body defers on the pattern and fires
// once, at instantiation.
template <typename T>
void template_init_capture_bad() {
  auto c = [p = &g_uninit] { (void)p; }; // expected-error {{pointer to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}
  (void)c;
}
template void template_init_capture_bad<int>(); // expected-note {{in instantiation of function template specialization 'template_init_capture_bad<int>' requested here}}

// A by-reference capture -- explicit or via a capture-default -- is the same
// binding as an init-capture: a capture cannot carry [[ref_to_uninit]], so
// capturing an [[uninit]] variable (or a [[ref_to_uninit]] reference) by
// reference is always the unmarked-direction violation. A copy capture of an
// [[uninit]] *variable* reads it in the enclosing function's CFG, which stays
// the flow-based uninit_read pass's territory; a copy capture of a marked
// *pointer* is a pointer copy into a closure field and is checked below
// (test_copy_captures).
void test_ref_captures() {
  int x [[uninit]];
  int ok = 0;
  auto c1 = [&x] { (void)x; }; // expected-error {{capturing 'x' by reference binds a reference to uninitialized memory under profile 'std::init'}}
  auto c2 = [&] { (void)x; };  // expected-error {{capturing 'x' by reference binds a reference to uninitialized memory under profile 'std::init'}}
  auto c3 = [&ok] { ok = 1; }; // OK: initialized
  int *rtu [[ref_to_uninit]] = &g_uninit;
  auto c4 = [&rtu] { (void)rtu; }; // OK: the pointer object itself is initialized
  int &ur [[ref_to_uninit]] = *rtu;
  auto c5 = [&ur] { (void)ur; }; // expected-error {{capturing 'ur' by reference binds a reference to uninitialized memory under profile 'std::init'}}
  // no-profiles-warning@+1 {{'profiles::suppress' attribute ignored}}
  [[profiles::suppress(std::init, rule: "ref_to_uninit")]] {
    auto c6 = [&x] { (void)x; }; // OK: suppressed
    (void)c6;
  }
  (void)c1; (void)c2; (void)c3; (void)c4; (void)c5;
}

// The capture is judged by the flow state at the lambda expression: a store
// before it initializes the variable, a store inside the lambda body -- a
// separate function that may never run -- does not.
void test_ref_capture_after_store() {
  int u [[uninit]];
  u = 5;
  auto c = [&u] { (void)u; }; // OK: the store initialized u
  (void)c;
}

void test_ref_capture_body_store() {
  int u [[uninit]];
  auto L = [&] { u = 5; }; // expected-error {{capturing 'u' by reference binds a reference to uninitialized memory under profile 'std::init'}}
  int *q = &u;             // expected-error {{pointer to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}
  (void)L; (void)q;
}

// A by-reference capture of a flow-tracked variable is judged on each
// instantiation's own CFG; the pattern is never analyzed, so it is reported
// once, at the instantiation.
template <typename T>
void template_ref_capture_bad() {
  int x [[uninit]];
  auto c = [&x] { (void)x; }; // expected-error {{capturing 'x' by reference binds a reference to uninitialized memory under profile 'std::init'}}
  (void)c;
}
template void template_ref_capture_bad<int>(); // expected-note {{in instantiation of function template specialization 'template_ref_capture_bad<int>' requested here}}

// A by-copy capture of a *pointer* copies its value into a closure field,
// which can never carry [[ref_to_uninit]] (the introducer grammar has no
// attribute position) -- copying a marked pointer into one is the
// unmarked-direction rejection, exactly like `int *q = p;` on the same line.
// Remedies: capture by reference, store through the marker first, or
// suppress.
void test_copy_captures(int *p [[ref_to_uninit]]) {
  auto c1 = [p] {};            // expected-error {{pointer to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}
  auto c2 = [=] { (void)p; };  // expected-error {{pointer to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}
  auto c3 = [&p] {};           // OK: by-ref capture of the (initialized) pointer object
  // no-profiles-warning@+1 {{'profiles::suppress' attribute ignored}}
  [[profiles::suppress(std::init)]] {
    auto c4 = [p] {}; // OK: suppressed
    (void)c4;
  }
  (void)c1; (void)c2; (void)c3;
}

void test_copy_capture_after_store(int *p [[ref_to_uninit]]) {
  *p = 5;
  auto c = [p] {}; // OK: the pointee is initialized
  (void)c;
}

// A dependent-typed capture defers on the pattern and fires once, at
// instantiation.
template <typename T>
void template_copy_capture_bad(T *p [[ref_to_uninit]]) {
  auto c = [p] {}; // expected-error {{pointer to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}
  (void)c;
}
template void template_copy_capture_bad<int>(int *); // expected-note {{in instantiation of function template specialization 'template_copy_capture_bad<int>' requested here}}

struct OpTag {};
OpTag operator+(OpTag, int *p [[ref_to_uninit]]);

struct Assignable {
  Assignable &operator=(int *p [[ref_to_uninit]]);
};

void test_operator_arguments() {
  OpTag t;
  (void)(t + &g_uninit); // OK
  (void)(t + &g_init);   // expected-error {{pointer marked '[[ref_to_uninit]]' must refer to uninitialized memory under profile 'std::init'}}

  Assignable a;
  a = &g_uninit; // OK
  a = &g_init;   // expected-error {{pointer marked '[[ref_to_uninit]]' must refer to uninitialized memory under profile 'std::init'}}
}

// A non-dependent functor-call argument is reported at the definition and
// again at each instantiation, which rebuilds the call (the local functor
// forces the rebuild).
template <typename T>
void template_functor_bad() {
  MarkedFunctor mf;
  mf(&g_init); // expected-error 2 {{pointer marked '[[ref_to_uninit]]' must refer to uninitialized memory under profile 'std::init'}}
}
template void template_functor_bad<int>(); // expected-note {{in instantiation of function template specialization 'template_functor_bad<int>' requested here}}

// Pass-through sources reach the recognizer at the call-argument site too. A
// braced scalar pointer argument additionally warns (braces around scalar
// initializer), so the braced cases here use references; the pointer recognizer
// is exercised at this site by the conditional and comma forms.
void test_passthrough_call_arguments(bool c) {
  take_uninit_ref({g_uninit}); // OK
  take_uninit_ref({g_init});   // expected-error {{reference marked '[[ref_to_uninit]]' must refer to uninitialized memory under profile 'std::init'}}
  take_ref({g_uninit});        // expected-error {{reference to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}
  take_ref({g_init});          // OK

  take_uninit_ptr(c ? &g_uninit : &g_init); // expected-error {{pointer marked '[[ref_to_uninit]]' must refer to uninitialized memory under profile 'std::init'}}
  take_ptr(c ? &g_uninit : &g_init);        // expected-error {{pointer to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}
  take_uninit_ref(c ? g_uninit : g_uninit2);// OK
  take_ref(c ? g_uninit : g_init);          // expected-error {{reference to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}

  take_uninit_ptr((h(), &g_uninit)); // OK
  take_ptr((h(), &g_uninit));        // expected-error {{pointer to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}
  take_uninit_ref((h(), g_init));    // expected-error {{reference marked '[[ref_to_uninit]]' must refer to uninitialized memory under profile 'std::init'}}
  take_ref((h(), g_uninit));         // expected-error {{reference to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}
}

struct Inner { int m; };

// Member access through a [[ref_to_uninit]] pointer denotes uninitialized
// storage. Arrow access (a->m, object *a) and explicit deref ((*a).m) must
// behave identically.
void test_member_through_pointer(Inner *ptr [[ref_to_uninit]]) {
  int *q1 = &ptr->m;                   // expected-error {{pointer to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}
  int *q2 = &(*ptr).m;                 // expected-error {{pointer to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}
  int *q3 [[ref_to_uninit]] = &ptr->m; // OK
  (void)q1; (void)q2; (void)q3;
}

struct WithFields {
  int *p1 [[ref_to_uninit]] = &g_uninit; // OK
  int *p2 [[ref_to_uninit]] = &g_init;   // expected-error {{pointer marked '[[ref_to_uninit]]' must refer to uninitialized memory under profile 'std::init'}}
  int *p3 = &g_uninit;                    // expected-error {{pointer to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}
  int *p4 = &g_init;                      // OK
  int *p5 = nullptr;                      // OK
  int &r1 [[ref_to_uninit]] = g_uninit;  // OK
  int &r2 = g_uninit;                     // expected-error {{reference to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}
};

// [[profiles::suppress]] on a data member must cover its initializer's
// finalization checks, not just the initializer's parsing.
struct WithSuppressedFields {
  // no-profiles-warning@+1 {{'profiles::suppress' attribute ignored}}
  [[profiles::suppress(std::init, rule: "ref_to_uninit")]] int *p1 = &g_uninit;        // OK: rule-targeted suppress
  // no-profiles-warning@+1 {{'profiles::suppress' attribute ignored}}
  [[profiles::suppress(std::init)]] int *p2 = &g_uninit;                                // OK: whole-profile suppress
  // no-profiles-warning@+1 {{'profiles::suppress' attribute ignored}}
  [[profiles::suppress(std::init)]] int *p3 [[ref_to_uninit]] = &g_init;                // OK: suppressed (marked target, initialized source)
};

// A suppress on the enclosing record covers its members' initializers.
// no-profiles-warning@+1 {{'profiles::suppress' attribute ignored}}
struct [[profiles::suppress(std::init)]] WithClassLevelSuppress {
  int *p = &g_uninit; // OK: suppressed by the class-level attribute
};

[[ref_to_uninit]] int *ret_uninit_ptr_ok() { return &g_uninit; }      // OK
[[ref_to_uninit]] int *ret_uninit_ptr_bad() {
  return &g_init; // expected-error {{pointer marked '[[ref_to_uninit]]' must refer to uninitialized memory under profile 'std::init'}}
}
int *ret_ptr_bad() {
  return &g_uninit; // expected-error {{pointer to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}
}
int *ret_ptr_ok() { return &g_init; } // OK

[[ref_to_uninit]] int &ret_uninit_ref_ok() { return g_uninit; } // OK
int &ret_ref_bad() {
  return g_uninit; // expected-error {{reference to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}
}

// Pass-through sources at the return site mirror the variable-init behavior. A
// braced scalar pointer return warns (braces around scalar initializer), so the
// braced returns use references; the pointer recognizer is reached here by the
// conditional and comma forms.
[[ref_to_uninit]] int &ret_braced_ref_ok() { return {g_uninit}; } // OK
int &ret_braced_ref_bad() {
  return {g_uninit}; // expected-error {{reference to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}
}
[[ref_to_uninit]] int &ret_braced_ref_bad2() {
  return {g_init}; // expected-error {{reference marked '[[ref_to_uninit]]' must refer to uninitialized memory under profile 'std::init'}}
}

[[ref_to_uninit]] int *ret_cond_ptr_mixed(bool c) { return c ? &g_uninit : &g_init; } // expected-error {{pointer marked '[[ref_to_uninit]]' must refer to uninitialized memory under profile 'std::init'}}
int *ret_cond_ptr_bad(bool c) {
  return c ? &g_uninit : &g_init; // expected-error {{pointer to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}
}

// P4222R2 §4.9: a conditional source whose arms disagree -- one initialized,
// one uninitialized -- is rejected for either target; mixing requires
// suppression. Both-uninitialized arms are one uninitialized source.
extern "C" void *malloc(__SIZE_TYPE__);
int *both_arms_uninit(int x) {
  return (0 < x) ? (int *)malloc(x * sizeof(int)) : new int[x]; // expected-error {{pointer to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}
}
// A marker on a deduced pointer is honored by the binding rule
void test_deduced_marked_local() {
  auto p [[ref_to_uninit]] = (int *)malloc(4);
  int x = *p; // expected-error {{read through a '[[ref_to_uninit]]' pointer or reference accesses uninitialized memory under profile 'std::init'}}
  auto q [[ref_to_uninit]] = &g_init; // expected-error {{pointer marked '[[ref_to_uninit]]' must refer to uninitialized memory under profile 'std::init'}}
  (void)x; (void)q;
}

// A marker on a deduced local of a template is honored per instantiation
template <typename T> void deduced_marked_local() {
  auto p [[ref_to_uninit]] = (T *)malloc(sizeof(T));
  T x = *p; // expected-error {{read through a '[[ref_to_uninit]]' pointer or reference accesses uninitialized memory under profile 'std::init'}}
  (void)x;
}
template void deduced_marked_local<int>(); // expected-note {{in instantiation of function template specialization 'deduced_marked_local<int>' requested here}}

// A marker on a deduced return type is honored by the return binding
auto deduced_ret_alloc [[ref_to_uninit]] () { return (int *)malloc(4); } // OK
decltype(auto) deduced_ret_alloc2 [[ref_to_uninit]] () { return (int *)malloc(4); } // OK
auto trailing_ret_alloc [[ref_to_uninit]] () -> int * { return (int *)malloc(4); } // OK
auto deduced_ret_init [[ref_to_uninit]] () { return &g_init; } // expected-error {{pointer marked '[[ref_to_uninit]]' must refer to uninitialized memory under profile 'std::init'}}

int *mixed_arms_unmarked(bool c) {
  return c ? new int : &g_init; // expected-error {{pointer to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}
}
[[ref_to_uninit]] int *mixed_arms_marked(bool c) {
  return c ? new int : &g_init; // expected-error {{pointer marked '[[ref_to_uninit]]' must refer to uninitialized memory under profile 'std::init'}}
}
[[ref_to_uninit]] int *mixed_arms_suppressed(bool c) {
  // no-profiles-warning@+1 {{'profiles::suppress' attribute ignored}}
  [[profiles::suppress(std::init)]] { return c ? new int : &g_init; } // OK: suppressed
}

[[ref_to_uninit]] int *ret_comma_ptr_ok() { return (h(), &g_uninit); } // OK
int *ret_comma_ptr_bad() {
  return (h(), &g_uninit); // expected-error {{pointer to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}
}

int *ret_suppressed() {
  // no-profiles-warning@+1 {{'profiles::suppress' attribute ignored}}
  [[profiles::suppress(std::init)]] return &g_uninit; // OK: suppressed
}

// A return inside a lambda binds against the *lambda's own* call operator
// (paper §8.2: the function returning the value must itself be declared
// appropriately), whose [[ref_to_uninit]] marker is spelled in the C++23
// attribute position after the lambda-introducer. A deduced return type is
// resolved before the check runs, so `auto` lambdas are covered too.
// (co_return is not this hook's: it lowers to promise.return_value(e), whose
// argument funnels through the call-argument binding site.)
void test_lambda_return_unmarked() {
  auto explicit_ret = [](int *q [[ref_to_uninit]]) -> int * {
    return q; // expected-error {{pointer to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}
  };
  auto deduced_ret = [](int *q [[ref_to_uninit]]) {
    return q; // expected-error {{pointer to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}
  };
  auto ref_ret = []() -> int & {
    return g_uninit; // expected-error {{reference to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}
  };
  auto ok = []() -> int * { return &g_init; }; // OK
  (void)explicit_ret; (void)deduced_ret; (void)ref_ret; (void)ok;
}

// The marked call operator is enforced in both directions, enabling the §4.4
// get_uninit() idiom in lambda form.
void test_lambda_return_marked() {
  auto marked = [] [[ref_to_uninit]] (int *q [[ref_to_uninit]]) -> int * {
    return q; // OK: marked operator returning uninitialized memory
  };
  auto marked_bad = [] [[ref_to_uninit]] () -> int * {
    return &g_init; // expected-error {{pointer marked '[[ref_to_uninit]]' must refer to uninitialized memory under profile 'std::init'}}
  };
  (void)marked; (void)marked_bad;
}

// A marked lambda with a deduced return type is enforced in both directions
void test_lambda_deduced_return_marked() {
  auto marked = [] [[ref_to_uninit]] () { return (int *)malloc(4); }; // OK
  auto marked_bad = [] [[ref_to_uninit]] () {
    return &g_init; // expected-error {{pointer marked '[[ref_to_uninit]]' must refer to uninitialized memory under profile 'std::init'}}
  };
  (void)marked; (void)marked_bad;
}

// The enclosing function's marker never leaks into a lambda's returns (and
// vice versa): each return is attributed to its own scope's declaration.
[[ref_to_uninit]] int *marked_fn_lambda_isolated() {
  auto inner = []() -> int * {
    return &g_uninit; // expected-error {{pointer to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}
  };
  (void)inner;
  return &g_uninit; // OK: the function's own marker
}
int *unmarked_fn_marked_lambda() {
  auto inner = [] [[ref_to_uninit]] () -> int * {
    return &g_uninit; // OK: the lambda's own marker
  };
  (void)inner;
  return &g_init; // OK: the function itself is unmarked
}

// Nested lambdas: the inner return is checked against the inner operator, the
// outer return against the outer one.
void test_nested_lambda_returns() {
  auto outer = [] [[ref_to_uninit]] () -> int * {
    auto inner = []() -> int * {
      return &g_uninit; // expected-error {{pointer to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}
    };
    (void)inner;
    return &g_uninit; // OK: the outer operator is marked
  };
  (void)outer;
}

// Suppression covers a lambda return like any other site: the declaration
// statement's parse-time dominion spans the lambda body's tokens.
void test_lambda_return_suppress() {
  // no-profiles-warning@+1 {{'profiles::suppress' attribute ignored}}
  [[profiles::suppress(std::init)]] auto l = []() -> int * {
    return &g_uninit; // OK: suppressed
  };
  auto m = []() -> int * {
    // no-profiles-warning@+1 {{'profiles::suppress' attribute ignored}}
    [[profiles::suppress(std::init)]] return &g_uninit; // OK: suppressed
  };
  (void)l; (void)m;
}

// A lambda body is its own function: the variable enters it in an unknown
// state and the body's own store initializes it for the return that follows,
// while the by-reference capture in the enclosing function is judged before
// any store and rejected (an implicit capture is located at its first use).
void test_lambda_return_after_store() {
  int u [[uninit]];
  auto l = [&]() -> int * {
    u = 5; // expected-error {{capturing 'u' by reference binds a reference to uninitialized memory under profile 'std::init'}}
    return &u; // OK: initialized by the store above
  };
  (void)l;
}

// A generic lambda's call operator is a template pattern: the Decl-carrying
// return check defers via isTemplated and fires when the call operator is
// instantiated -- mirroring the variable-init site (template_nondependent_bad)
// -- so a never-invoked generic lambda's return stays undiagnosed (deferred,
// never instantiated), and an invoked one fires per instantiation.
void test_generic_lambda_return() {
  auto never = [](auto) -> int * { return &g_uninit; }; // OK: never instantiated
  auto invoked = [](auto) -> int * {
    return &g_uninit; // expected-error {{pointer to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}
  };
  invoked(0); // expected-note {{in instantiation of function template specialization}}
  (void)never;
}

// A block's return is the same capturing-scope binding with no declaration to
// carry the marker, so it is checked as an unmarked target (like a variadic
// argument), through the same null-target path.
void test_block_return() {
  int *(^b1)() = ^int *() {
    return &g_uninit; // expected-error {{pointer to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}
  };
  int *(^b2)() = ^int *() {
    return &g_init; // OK
  };
  (void)b1; (void)b2;
}

template <typename T>
void template_bad() {
  T *p = &g_uninit; // expected-error {{pointer to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}
  (void)p;
}
template void template_bad<int>(); // expected-note {{in instantiation of function template specialization 'template_bad<int>' requested here}}

// A variable initializer carries its declaration, so a *non-dependent* pointer
// bound to uninitialized memory inside a template body is reported once, at
// instantiation, never on the pattern.
template <typename T>
void template_nondependent_bad() {
  int *p = &g_uninit; // expected-error {{pointer to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}
  (void)p;
}
template void template_nondependent_bad<int>(); // expected-note {{in instantiation of function template specialization 'template_nondependent_bad<int>' requested here}}

// A dependent [[ref_to_uninit]] parameter defers marker validation to
// instantiation (the pattern is accepted); the instantiated parameter carries
// the marker and drives this rule at the call.
template <typename T>
void dependent_marked_fill(T p [[ref_to_uninit]]) { (void)p; }
void test_dependent_marked_param() {
  dependent_marked_fill<int *>(&g_uninit); // OK: marked target, uninit source
  dependent_marked_fill<int *>(&g_init); // expected-error {{pointer marked '[[ref_to_uninit]]' must refer to uninitialized memory under profile 'std::init'}}
}

// A default-initialized new-expression that leaves a scalar subobject
// indeterminate (e.g. new int, new int[n], paper §1.2 / §4.3) is a source of
// uninitialized free-store memory; new T(...), new T{...}, and a type with a
// user-provided default constructor are initialized.
namespace std { enum class byte : unsigned char {}; }

struct NewAgg { int x; };
struct NewWithCtor { NewWithCtor(); int x; };

void test_new_scalar() {
  int *n1 [[ref_to_uninit]] = new int;      // OK
  int *n2 = new int;                         // expected-error {{pointer to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}
  int *n3 = new int(5);                      // OK
  int *n4 = new int();                       // OK
  int *n5 = new int{};                       // OK
  int *n6 [[ref_to_uninit]] = new int(5);    // expected-error {{pointer marked '[[ref_to_uninit]]' must refer to uninitialized memory under profile 'std::init'}}
  int *n7 [[ref_to_uninit]] = new int();     // expected-error {{pointer marked '[[ref_to_uninit]]' must refer to uninitialized memory under profile 'std::init'}}
  (void)n1; (void)n2; (void)n3; (void)n4; (void)n5; (void)n6; (void)n7;
}

void test_new_array(int n) {
  int *a1 [[ref_to_uninit]] = new int[10];   // OK
  int *a2 = new int[10];                      // expected-error {{pointer to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}
  int *a3 [[ref_to_uninit]] = new int[n];     // OK
  int *a4 = new int[n];                       // expected-error {{pointer to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}
  (void)a1; (void)a2; (void)a3; (void)a4;
}

void test_new_class() {
  NewWithCtor *c1 = new NewWithCtor;                    // OK: user-provided default ctor trusted
  NewWithCtor *c2 [[ref_to_uninit]] = new NewWithCtor;  // expected-error {{pointer marked '[[ref_to_uninit]]' must refer to uninitialized memory under profile 'std::init'}}
  NewAgg *a1 = new NewAgg;                               // expected-error {{pointer to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}
  NewAgg *a2 [[ref_to_uninit]] = new NewAgg;            // OK
  std::byte *b1 = new std::byte;                         // OK: std::byte exemption inherited
  std::byte *b2 [[ref_to_uninit]] = new std::byte;      // expected-error {{pointer marked '[[ref_to_uninit]]' must refer to uninitialized memory under profile 'std::init'}}
  (void)c1; (void)c2; (void)a1; (void)a2; (void)b1; (void)b2;
}

// A raw new of a type whose only indeterminate member is [[uninit]] leaves it indeterminate
struct NewMarkedMember { int x [[uninit]]; int y = 0; };
void test_new_marked_member() {
  NewMarkedMember *p [[ref_to_uninit]] = new NewMarkedMember; // OK
  NewMarkedMember *q = new NewMarkedMember;                    // expected-error {{pointer to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}
  (void)p; (void)q;
}

// A record whose only member is a vector is indeterminate after default-init
// (the walk counts vector members like scalar ones), so a raw new of it is a
// source of uninitialized memory.
typedef int nv4 __attribute__((vector_size(16)));
struct NewVecAgg { nv4 v; };
void test_new_vector_member() {
  NewVecAgg *q [[ref_to_uninit]] = new NewVecAgg; // OK
  NewVecAgg *r = new NewVecAgg;                    // expected-error {{pointer to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}
  (void)q; (void)r;
}

struct NewInFields {
  int *p1 [[ref_to_uninit]] = new int; // OK
  int *p2 = new int;                    // expected-error {{pointer to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}
  int *p3 = new int(5);                 // OK
};

void test_new_assignment() {
  int *p [[ref_to_uninit]] = new int;
  p = new int;    // OK
  p = new int(5); // expected-error {{pointer marked '[[ref_to_uninit]]' must refer to uninitialized memory under profile 'std::init'}}
  int *q = new int(0);
  q = new int;    // expected-error {{pointer to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}
  q = new int(0); // OK
  (void)p; (void)q;
}

// A written initializer for an *allocated pointer* is itself a binding: the
// heap pointer object cannot carry [[ref_to_uninit]], so it must not be bound
// to uninitialized memory. Both the parenthesized and the braced form are
// checked; copying the value of a marked pointer is the same violation, as at
// variable scope.
void test_new_pointer_init() {
  int **n1 = new (int *)(&g_init);   // OK
  int **n2 = new (int *)(&g_uninit); // expected-error {{pointer to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}
  int **n3 = new (int *){&g_uninit}; // expected-error {{pointer to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}
  int *rtu [[ref_to_uninit]] = &g_uninit;
  int **n4 = new (int *)(rtu); // expected-error {{pointer to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}
  int **n5 [[ref_to_uninit]] = new (int *); // OK: no written initializer -- the
                                            // allocated pointer is indeterminate,
                                            // so the marked target accepts it
  // no-profiles-warning@+1 {{'profiles::suppress' attribute ignored}}
  [[profiles::suppress(std::init)]] {
    int **s = new (int *)(&g_uninit); // OK: suppressed
    (void)s;
  }
  (void)n1; (void)n2; (void)n3; (void)n4; (void)n5;
}

// A dependent allocated type defers on the pattern and fires once, at
// instantiation.
template <typename T>
void template_new_pointer_bad() {
  T **p = new (T *)(&g_uninit); // expected-error {{pointer to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}
  (void)p;
}
template void template_new_pointer_bad<int>(); // expected-note {{in instantiation of function template specialization 'template_new_pointer_bad<int>' requested here}}

void *operator new(__SIZE_TYPE__, void *) noexcept;
void *operator new[](__SIZE_TYPE__, void *) noexcept;
void *operator new(__SIZE_TYPE__, void *p [[ref_to_uninit]], int) noexcept;
struct PlacedT { int x; PlacedT(int); };
namespace std {
template <class T, class... A> T *construct_at(T *p, A &&...args);
template <class T> void destroy_at(T *p);
} // namespace std

// A reserved placement new constructs in uninitialized storage
void test_placement_new_uninit() {
  int u [[uninit]];
  new (&u) int(5); // OK
  alignas(PlacedT) unsigned char buf [[uninit]] [sizeof(PlacedT)];
  new (buf) PlacedT(1); // OK
  int *p [[ref_to_uninit]] = (int *)malloc(4);
  new (p) int(5); // OK
}

// A second placement new into an [[uninit]] local constructs over the first one's object
void test_placement_new_twice() {
  int u [[uninit]];
  new (&u) int(5);
  new (&u) int; // expected-error {{pointer marked '[[ref_to_uninit]]' must refer to uninitialized memory under profile 'std::init'}}
}

// A second placement new into an [[uninit]] byte buffer constructs over the first one's object
void test_placement_new_buffer_twice() {
  alignas(PlacedT) unsigned char buf [[uninit]] [sizeof(PlacedT)];
  new (buf) PlacedT(1);
  new (buf) int[2]; // expected-error {{pointer marked '[[ref_to_uninit]]' must refer to uninitialized memory under profile 'std::init'}}
}

// A placement new through a marked parameter constructs its referent
void test_placement_new_marked_param(int *p [[ref_to_uninit]]) {
  new (p) int(5); // OK
}

// A placement new into stored storage constructs over a live object
void test_placement_new_stored() {
  int u [[uninit]];
  u = 1;
  new (&u) int(5); // expected-error {{pointer marked '[[ref_to_uninit]]' must refer to uninitialized memory under profile 'std::init'}}
  int *p [[ref_to_uninit]] = (int *)malloc(4);
  *p = 1;
  new (p) int(5); // expected-error {{pointer marked '[[ref_to_uninit]]' must refer to uninitialized memory under profile 'std::init'}}
}

struct IndetT { int x; };

// A default-initializing placement new of a class with an indeterminate member initializes nothing
int test_placement_new_default_init() {
  IndetT q [[uninit]];
  new (&q) IndetT;
  return q.x; // expected-error {{read of a subobject of an '[[uninit]]' object accesses uninitialized memory under profile 'std::init'}}
}

// A value-initializing placement new initializes its object
int test_placement_new_value_init() {
  IndetT q [[uninit]];
  new (&q) IndetT{};
  return q.x; // OK
}

// A placement new into an [[uninit]] local after std::construct_at constructs over a live object
void test_placement_new_after_construct_at() {
  int u [[uninit]];
  std::construct_at(&u, 1);
  new (&u) int(2); // expected-error {{pointer marked '[[ref_to_uninit]]' must refer to uninitialized memory under profile 'std::init'}}
}

// A marked placement parameter of an allocation function that is not reserved accepts uninitialized storage and rejects initialized storage
void test_placement_new_marked_operator() {
  int u [[uninit]];
  new (&u, 0) int(5); // OK
  int v [[uninit]];
  v = 1;
  new (&v, 0) int(5); // expected-error {{pointer marked '[[ref_to_uninit]]' must refer to uninitialized memory under profile 'std::init'}}
  int i = 0;
  new (&i, 0) int(5); // expected-error {{pointer marked '[[ref_to_uninit]]' must refer to uninitialized memory under profile 'std::init'}}
}

// The allocation function runs before the initializer, and a reserved placement new constructs after it
[[now_init]] void *operator new(__SIZE_TYPE__, int *p [[ref_to_uninit]], int, int) noexcept;
void test_placement_new_order() {
  int *p [[ref_to_uninit]] = (int *)malloc(4);
  int *q = new (p, 0, 0) int(*p); // OK: the allocation function initialized *p
  int u [[uninit]];
  new (&u) int(u = 1); // OK: u is uninitialized where its address is bound
  (void)q;
}

struct LiveStr { LiveStr(const char *); ~LiveStr(); };

// A placement new over a live local constructs over a live object
void test_placement_new_live_local() {
  LiveStr s("a");
  new (&s) LiveStr("b"); // expected-error {{pointer marked '[[ref_to_uninit]]' must refer to uninitialized memory under profile 'std::init'}}
}

// A placement new over a by-value parameter constructs over a live object
void test_placement_new_parameter(LiveStr s) {
  new (&s) LiveStr("b"); // expected-error {{pointer marked '[[ref_to_uninit]]' must refer to uninitialized memory under profile 'std::init'}}
}

// A placement new over a live array constructs over live objects
void test_placement_new_live_array() {
  LiveStr a[2] = {"a", "b"};
  new (a) LiveStr[2]{"c", "d"}; // expected-error {{pointer marked '[[ref_to_uninit]]' must refer to uninitialized memory under profile 'std::init'}}
  new (&a[1]) LiveStr("e");     // expected-error {{pointer marked '[[ref_to_uninit]]' must refer to uninitialized memory under profile 'std::init'}}
}

struct PlacedHolder {
  LiveStr s;
  void reset_member();
  void reset_self();
  void rebuild_self();
};

// A placement new over a member in a member function constructs over a live object
void PlacedHolder::reset_member() {
  new (&s) LiveStr("b"); // expected-error {{pointer marked '[[ref_to_uninit]]' must refer to uninitialized memory under profile 'std::init'}}
}

// A placement new over the current object constructs over a live object
void PlacedHolder::reset_self() {
  new (this) PlacedHolder{LiveStr("b")}; // expected-error {{pointer marked '[[ref_to_uninit]]' must refer to uninitialized memory under profile 'std::init'}}
}

// A placement new over the current object after destroying it is accepted
void PlacedHolder::rebuild_self() {
  std::destroy_at(this);
  new (this) PlacedHolder{LiveStr("b")}; // OK
}

struct PlaceIt { LiveStr &operator*() const; };
LiveStr *place_target();

// A placement new through an unmarked pointer, an iterator, or a call's result is not judged
void test_placement_new_unknown_address(LiveStr *p, PlaceIt it) {
  new (p) LiveStr("b");              // OK
  new (&*it) LiveStr("b");           // OK
  new (place_target()) LiveStr("b"); // OK
}

// A placement new into an unmarked byte buffer is not judged
void test_placement_new_raw_buffer() {
  alignas(LiveStr) std::byte raw[sizeof(LiveStr)];
  new (raw) LiveStr("a");
  new (raw) LiveStr("b"); // OK
}

union PlaceUnion { int i; float f; };

// A placement new into a union member is not judged
void test_placement_new_union_member() {
  PlaceUnion pu{1};
  new (&pu.f) float(2.0f); // OK
}

// A placement fill loop through a marked pointer constructs each element
void test_placement_new_fill_loop(LiveStr *f [[ref_to_uninit]], LiveStr *l) {
  for (; f != l; ++f)
    ::new ((void *)f) LiveStr("a"); // OK
}

// Suppression covers the placement argument
void test_placement_new_suppressed() {
  int u [[uninit]];
  // no-profiles-warning@+1 {{'profiles::suppress' attribute ignored}}
  [[profiles::suppress(std::init)]] new (&u) int(5); // OK: suppressed
}

void test_new_call_arguments() {
  take_uninit_ptr(new int);    // OK
  take_uninit_ptr(new int(5)); // expected-error {{pointer marked '[[ref_to_uninit]]' must refer to uninitialized memory under profile 'std::init'}}
  take_ptr(new int);           // expected-error {{pointer to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}
  take_ptr(new int(5));        // OK
}

[[ref_to_uninit]] int *ret_new_uninit_ok() { return new int; } // OK
[[ref_to_uninit]] int *ret_new_uninit_bad() {
  return new int(5); // expected-error {{pointer marked '[[ref_to_uninit]]' must refer to uninitialized memory under profile 'std::init'}}
}
int *ret_new_ptr_bad() {
  return new int; // expected-error {{pointer to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}
}
int *ret_new_ptr_ok() { return new int(0); } // OK

void test_new_suppress() {
  // no-profiles-warning@+1 {{'profiles::suppress' attribute ignored}}
  [[profiles::suppress(std::init, rule: "ref_to_uninit")]] int *s = new int; // OK: suppressed
  (void)s;
}

template <typename T>
void template_new_bad() {
  T *p = new T; // expected-error {{pointer to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}
  (void)p;
}
template void template_new_bad<int>(); // expected-note {{in instantiation of function template specialization 'template_new_bad<int>' requested here}}

// The call-argument, pointer-assignment, and return sites are expression
// checks (unlike the variable-init site, template_nondependent_bad above): a
// non-dependent source is reported at the definition and again at each
// instantiation that rebuilds the construct -- a call is always rebuilt (the
// callee's implicit cast is stripped), the local p is remapped, and a return
// statement always rebuilds.
template <typename T>
void template_call_arg_unmarked() {
  take_ptr(&g_uninit); // expected-error 2 {{pointer to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}
}
template void template_call_arg_unmarked<int>(); // expected-note {{in instantiation of function template specialization 'template_call_arg_unmarked<int>' requested here}}

template <typename T>
void template_call_arg_marked() {
  take_uninit_ptr(&g_init); // expected-error 2 {{pointer marked '[[ref_to_uninit]]' must refer to uninitialized memory under profile 'std::init'}}
}
template void template_call_arg_marked<int>(); // expected-note {{in instantiation of function template specialization 'template_call_arg_marked<int>' requested here}}

template <typename T>
void template_assignment_bad() {
  int *p = nullptr;
  p = &g_uninit; // expected-error 2 {{pointer to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}
  (void)p;
}
template void template_assignment_bad<int>(); // expected-note {{in instantiation of function template specialization 'template_assignment_bad<int>' requested here}}

template <typename T>
int *template_return_bad() {
  return &g_uninit; // expected-error 2 {{pointer to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}
}
template int *template_return_bad<int>(); // expected-note {{in instantiation of function template specialization 'template_return_bad<int>' requested here}}

// The definition-time fire repeats once per instantiation that rebuilds the
// construct: two explicit instantiations pin the exact counts (one pattern
// fire plus one per specialization).
template <typename T>
void template_assignment_repeats() {
  int *p = nullptr;
  p = &g_uninit; // expected-error 3 {{pointer to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}
  (void)p;
}
template void template_assignment_repeats<int>();  // expected-note {{in instantiation of function template specialization 'template_assignment_repeats<int>' requested here}}
template void template_assignment_repeats<long>(); // expected-note {{in instantiation of function template specialization 'template_assignment_repeats<long>' requested here}}

template <typename T>
int *template_return_repeats() {
  return &g_uninit; // expected-error 3 {{pointer to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}
}
template int *template_return_repeats<int>();  // expected-note {{in instantiation of function template specialization 'template_return_repeats<int>' requested here}}
template int *template_return_repeats<long>(); // expected-note {{in instantiation of function template specialization 'template_return_repeats<long>' requested here}}

// An instantiation-dependent source is not checkable on the pattern: no
// definition-time fire. The construct is rebuilt at every instantiation, so
// each violating specialization diagnoses once, with its note chain.
template <typename T>
void template_dependent_per_spec() {
  T *p = nullptr;
  p = (T *)&g_uninit; // expected-error 2 {{pointer to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}
  (void)p;
}
template void template_dependent_per_spec<int>();  // expected-note {{in instantiation of function template specialization 'template_dependent_per_spec<int>' requested here}}
template void template_dependent_per_spec<long>(); // expected-note {{in instantiation of function template specialization 'template_dependent_per_spec<long>' requested here}}

// Fully non-dependent constructs whose operands transform to themselves are
// *reused* by TreeTransform at instantiation -- their Build* never re-runs --
// so they are reported at the definition only: exactly one error, on the
// pattern, with no instantiation note.
int *g_ptr_sink = nullptr;
int **g_pp_sink = nullptr;

template <typename T>
void template_allglobal_bad() {
  g_ptr_sink = &g_uninit;             // expected-error {{pointer to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}
  throw &g_uninit;                    // expected-error {{pointer to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}
  g_pp_sink = new (int *)(&g_uninit); // expected-error {{pointer to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}
}
template void template_allglobal_bad<int>();

// The same shapes are reported in a never-instantiated template: an
// expression check with a non-dependent operand fires on the pattern.
template <typename T>
void template_allglobal_never_instantiated() {
  g_ptr_sink = &g_uninit;             // expected-error {{pointer to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}
  throw &g_uninit;                    // expected-error {{pointer to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}
  g_pp_sink = new (int *)(&g_uninit); // expected-error {{pointer to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}
}

// A never-instantiated template diagnoses its non-dependent violations at
// definition time; only instantiation-dependent constructs (the (T *) cast)
// stay silent without an instantiation.
template <typename T>
void template_never_instantiated() {
  take_ptr(&g_uninit); // expected-error {{pointer to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}
  int *p = nullptr;
  p = &g_uninit; // expected-error {{pointer to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}
  p = (T *)&g_uninit;
  (void)p;
}

// A value-dependent if-constexpr condition is not yet known discarded at the
// pattern, so the branch is live at parse and its non-dependent violations
// diagnose at definition time. The f<int> instantiation discards the branch
// (never rebuilding its statements), so nothing repeats.
template <typename T>
void template_discarded_branch() {
  if constexpr (sizeof(T) > 1000) {
    take_ptr(&g_uninit); // expected-error {{pointer to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}
    int *p = nullptr;
    p = &g_uninit; // expected-error {{pointer to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}
    (void)p;
  }
}
template void template_discarded_branch<int>();

// A generic lambda's body is a template pattern even in a non-template
// function: a non-dependent violation diagnoses at definition time whether or
// not the lambda is ever invoked, and an all-global shape is reused (not
// rebuilt) when the call operator is instantiated, so invoking does not
// repeat it.
void generic_lambda_never_invoked() {
  auto l = [](auto x) { g_ptr_sink = &g_uninit; }; // expected-error {{pointer to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}
  (void)l;
}

void generic_lambda_invoked() {
  auto l = [](auto x) { g_ptr_sink = &g_uninit; }; // expected-error {{pointer to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}
  l(1);
}

// A late-parsed inline member of a class template is a pattern too: a
// non-dependent violation diagnoses when its body is parsed. Suppression on
// the method or on the class covers the definition-time fire like any other.
template <typename T>
struct LateParsedMember {
  void m() { g_ptr_sink = &g_uninit; } // expected-error {{pointer to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}
};

template <typename T>
struct LateParsedSuppressMethod {
  // no-profiles-warning@+1 {{'profiles::suppress' attribute ignored}}
  [[profiles::suppress(std::init)]] void m() { g_ptr_sink = &g_uninit; } // OK: suppressed
};

template <typename T>
// no-profiles-warning@+1 {{'profiles::suppress' attribute ignored}}
struct [[profiles::suppress(std::init)]] LateParsedSuppressClass {
  void m() { g_ptr_sink = &g_uninit; } // OK: suppressed
};

// std::init / uninit_read (paper §4.5): a read *through* a [[ref_to_uninit]]
// pointer or reference yields an uninitialized value, diagnosed at the
// lvalue-to-rvalue conversion (Sema::DefaultLvalueConversion). These reads fire
// only under -fprofiles; the no-profiles run stays clean. A direct read of a
// named [[uninit]] object is left to the flow-based uninit_read pass and is not
// retested here.
void take_value(int v);

int test_read_through_pointer(int *p [[ref_to_uninit]], int i) {
  int y1 = *p;     // expected-error {{read through a '[[ref_to_uninit]]' pointer or reference accesses uninitialized memory under profile 'std::init'}}
  int y2 = p[i];   // expected-error {{read through a '[[ref_to_uninit]]' pointer or reference accesses uninitialized memory under profile 'std::init'}}
  int y3 = *p + 1; // expected-error {{read through a '[[ref_to_uninit]]' pointer or reference accesses uninitialized memory under profile 'std::init'}}
  take_value(*p);  // expected-error {{read through a '[[ref_to_uninit]]' pointer or reference accesses uninitialized memory under profile 'std::init'}}
  if (*p)          // expected-error {{read through a '[[ref_to_uninit]]' pointer or reference accesses uninitialized memory under profile 'std::init'}}
    h();
  (void)y1; (void)y2; (void)y3;
  return *p;       // expected-error {{read through a '[[ref_to_uninit]]' pointer or reference accesses uninitialized memory under profile 'std::init'}}
}

void test_read_through_reference(int &r [[ref_to_uninit]], Inner *ptr [[ref_to_uninit]],
                                 void *vp [[ref_to_uninit]]) {
  int y1 = r;                // expected-error {{read through a '[[ref_to_uninit]]' pointer or reference accesses uninitialized memory under profile 'std::init'}}
  int y2 = ptr->m;           // expected-error {{read through a '[[ref_to_uninit]]' pointer or reference accesses uninitialized memory under profile 'std::init'}}
  int y3 = (*ptr).m;         // expected-error {{read through a '[[ref_to_uninit]]' pointer or reference accesses uninitialized memory under profile 'std::init'}}
  int y4 = *(int *)vp;       // expected-error {{read through a '[[ref_to_uninit]]' pointer or reference accesses uninitialized memory under profile 'std::init'}}
  int y5 = get_uninit_ref(); // expected-error {{read through a '[[ref_to_uninit]]' pointer or reference accesses uninitialized memory under profile 'std::init'}}
  (void)y1; (void)y2; (void)y3; (void)y4; (void)y5;
}

// Paper §4.5: reading an uninitialized std::byte is permitted, so a read
// through a [[ref_to_uninit]] std::byte pointer/reference is not diagnosed.
void test_read_byte_exempt(std::byte *bp [[ref_to_uninit]], std::byte &br [[ref_to_uninit]]) {
  std::byte b1 = *bp; // OK
  std::byte b2 = br;  // OK
  (void)b1; (void)b2;
}

void test_read_suppress(int *p [[ref_to_uninit]]) {
  // no-profiles-warning@+1 {{'profiles::suppress' attribute ignored}}
  [[profiles::suppress(std::init)]] { take_value(*p); }                      // OK: whole-profile suppress
  // no-profiles-warning@+1 {{'profiles::suppress' attribute ignored}}
  [[profiles::suppress(std::init, rule: "uninit_read")]] { take_value(*p); } // OK: rule-targeted suppress
}

// The suppression dominion of a member declaration includes its initializer
// tokens (P3589R2 s2.4p3). The read-through check fires from
// ActOnFinishCXXInClassMemberInitializer during the late parse of an NSDMI,
// so a suppression on the field (or, via the lexical parent walk, on the
// class) must cover it; a sibling member's suppression must not leak.
int *nsdmi_rtu [[ref_to_uninit]] = &g_uninit;

struct NsdmiReadSuppress {
  // no-profiles-warning@+1 {{'profiles::suppress' attribute ignored}}
  [[profiles::suppress(std::init)]] int x = *nsdmi_rtu; // OK: field suppress
  // no-profiles-warning@+1 {{'profiles::suppress' attribute ignored}}
  [[profiles::suppress(std::init, rule: "uninit_read")]] int y = *nsdmi_rtu; // OK: rule-targeted
  int z = *nsdmi_rtu; // expected-error {{read through a '[[ref_to_uninit]]' pointer or reference accesses uninitialized memory under profile 'std::init'}}
};

// no-profiles-warning@+1 {{'profiles::suppress' attribute ignored}}
struct [[profiles::suppress(std::init)]] NsdmiClassReadSuppress {
  int x = *nsdmi_rtu; // OK: class-level suppression via the lexical parent walk
};

// None of these is a read through the marker: a discarded-value expression and
// an address-of apply no lvalue-to-rvalue conversion, a write targets the
// glvalue without loading it, a reference binding is not a load, and copying
// the pointer value reads the (initialized) pointer object rather than through
// it.
void test_read_negatives(int *p [[ref_to_uninit]], int &r [[ref_to_uninit]],
                         Inner *ptr [[ref_to_uninit]], int *base [[ref_to_uninit]]) {
  (void)r;                         // OK: discarded value
  (void)*p;                        // OK: discarded value
  int *ap [[ref_to_uninit]] = &*p; // OK: address-of is not a read
  int &r2 [[ref_to_uninit]] = *p;  // OK: reference binding, not a read
  *p = 5;                          // OK: write, not a read (and it
                                   // initializes p's pointee, so it stays
                                   // after the marked bindings above)
  // A subobject write is not a read either -- the error below is
  // uninit_write's (the piecemeal ban), not uninit_read's.
  ptr->m = 5;                      // expected-error {{writing a member of uninitialized storage reached through a '[[ref_to_uninit]]' pointer or reference does not initialize it under profile 'std::init'; initialize the whole object ('construct_at()' for a class object)}}
  int *q [[ref_to_uninit]] = base; // OK: reads the pointer value, not through it
  (void)ap; (void)q; (void)r2;
}

// A subobject read of a named [[uninit]] object loads an uninitialized value,
// exactly like a read through a [[ref_to_uninit]] pointer: member-wise delayed
// initialization of an [[uninit]] object is banned (paper §5.4), so no
// assignment could have given the member a value. Only the *whole-object*
// direct read of a named [[uninit]] entity is left to the flow-based
// uninit_read pass (which tracks assignments).
struct Pair { int x; int y; };
struct PairHolder { Pair p; };

void test_member_read_of_uninit_object() {
  Pair s [[uninit]];
  int y1 = s.x;    // expected-error {{read of a subobject of an '[[uninit]]' object accesses uninitialized memory under profile 'std::init'}}
  take_value(s.y); // expected-error {{read of a subobject of an '[[uninit]]' object accesses uninitialized memory under profile 'std::init'}}
  PairHolder o [[uninit]];
  int y2 = o.p.x;  // expected-error {{read of a subobject of an '[[uninit]]' object accesses uninitialized memory under profile 'std::init'}}
  int y3 = (&s)->x; // expected-error {{read of a subobject of an '[[uninit]]' object accesses uninitialized memory under profile 'std::init'}}
  (void)y1; (void)y2; (void)y3;
}

// Discarded values and address-taking apply no lvalue-to-rvalue conversion
// and are not reads; taking the member's address is the binding checks'
// territory (unchanged behavior, retested as a regression guard). A write is
// not a read either, but a subobject store of an [[uninit]] object is itself
// banned as delayed initialization (uninit_write; full coverage in
// safety-profile-init-write.cpp).
void test_member_read_negatives() {
  Pair s [[uninit]];
  s.x = 1;                         // expected-error {{writing a member of an '[[uninit]]' object does not initialize it under profile 'std::init'; initialize the whole object}}
  (void)s.x;                       // OK: discarded value
  int *p = &s.x;                   // expected-error {{pointer to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}
  int *q [[ref_to_uninit]] = &s.x; // OK: binding checked by ref_to_uninit
  (void)p; (void)q;
}

// A non-field member reached through an [[uninit]] object is not a subobject
// of it: a static data member is zero-initialized static storage, so its
// address is initialized memory regardless of the base object's state -- an
// unmarked binding is fine and a marked one is rejected, exactly as if the
// member were named via the class (`&S::sm` parity). A marked static
// *reference* member still classifies by its own marker (its referent is the
// uninitialized memory), and copying a marked static *pointer* member is an
// ordinary marked-pointer copy.
struct WithStaticMembers {
  static int sm;
  [[ref_to_uninit]] static int &sr;
  [[ref_to_uninit]] static int *sp;
  int x;
};
void test_static_member_address_of_uninit_object() {
  WithStaticMembers s [[uninit]];
  int *p1 = &s.sm;                               // OK: static storage, not a subobject
  int *p2 [[ref_to_uninit]] = &s.sm;             // expected-error {{pointer marked '[[ref_to_uninit]]' must refer to uninitialized memory under profile 'std::init'}}
  int *p3 = &WithStaticMembers::sm;              // OK: same classification as &s.sm
  int *p4 [[ref_to_uninit]] = &WithStaticMembers::sm; // expected-error {{pointer marked '[[ref_to_uninit]]' must refer to uninitialized memory under profile 'std::init'}}
  int *p5 [[ref_to_uninit]] = &s.sr;             // OK: the marked reference's referent is uninitialized
  int *p6 = &s.sr;                               // expected-error {{pointer to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}
  int *p7 [[ref_to_uninit]] = s.sp;              // OK: copy of a marked pointer
  int *p8 = s.sp;                                // expected-error {{pointer to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}
  (void)p1; (void)p3; (void)p5; (void)p7;
}

void test_member_read_suppress() {
  Pair s [[uninit]];
  // no-profiles-warning@+1 {{'profiles::suppress' attribute ignored}}
  [[profiles::suppress(std::init, rule: "uninit_read")]] { take_value(s.x); } // OK
}

// std::byte members stay exempt (paper §4.5).
struct WithByte { std::byte b; int i; };
void test_member_read_byte_exempt() {
  WithByte s [[uninit]];
  std::byte b = s.b; // OK
  (void)b;
}

// A whole-record copy from *pp reads the uninitialized pointee (paper
// abstract: an object marked [[ref_to_uninit]] cannot be read through), but
// class types never reach the lvalue-to-rvalue chokepoint. The copy is caught
// all the same, by the binding rule at the copy constructor's reference
// parameter -- so the diagnostic is the binding one, not the read-through
// one. This holds for copy-, direct-, braced-, argument-, and return-copies
// alike.
void take_pair(Pair v);

Pair test_record_copy_through(Pair *pp [[ref_to_uninit]]) {
  Pair v = *pp;   // expected-error {{reference to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}
  Pair w(*pp);    // expected-error {{reference to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}
  Pair b = {*pp}; // expected-error {{reference to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}
  take_pair(*pp); // expected-error {{reference to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}
  (void)v; (void)w; (void)b;
  return *pp;     // expected-error {{reference to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}
}

// The escape is the paper's own (§7.2): a copy constructor declared with a
// [[ref_to_uninit]] parameter accepts the uninitialized source -- and then,
// symmetrically, rejects an initialized one.
struct MarkedCopy {
  int x;
  MarkedCopy();
  MarkedCopy(const MarkedCopy &q [[ref_to_uninit]]);
};

void test_record_copy_marked_ctor(MarkedCopy *mp [[ref_to_uninit]],
                                  const MarkedCopy &init) {
  MarkedCopy v = *mp;  // OK: the marked parameter accepts the uninit pointee
  MarkedCopy w = init; // expected-error {{reference marked '[[ref_to_uninit]]' must refer to uninitialized memory under profile 'std::init'}}
  (void)v; (void)w;
}

// A record *containing* std::byte members is not std::byte, so the §4.5 read
// exemption does not extend to the whole-record binding.
struct ByteBox { std::byte b; };
void test_record_copy_byte_member(ByteBox *bp [[ref_to_uninit]]) {
  ByteBox v = *bp; // expected-error {{reference to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}
  (void)v;
}

// An element read of a named [[uninit]] array is a subobject read exactly like
// s.x: neither flow pass tracks array elements (and element-wise delayed
// initialization is banned, paper §5.5), so the marker counts below the
// element access even for a read. *a denotes the same element as a[0].
void test_element_read_of_uninit_array(int i) {
  [[uninit]] int a[2];
  int y1 = a[0];    // expected-error {{read of a subobject of an '[[uninit]]' object accesses uninitialized memory under profile 'std::init'}}
  take_value(a[i]); // expected-error {{read of a subobject of an '[[uninit]]' object accesses uninitialized memory under profile 'std::init'}}
  int y2 = *a;      // expected-error {{read of a subobject of an '[[uninit]]' object accesses uninitialized memory under profile 'std::init'}}
  [[uninit]] int m[2][2];
  int y3 = m[1][0]; // expected-error {{read of a subobject of an '[[uninit]]' object accesses uninitialized memory under profile 'std::init'}}
  (void)y1; (void)y2; (void)y3;
}

// An [[uninit]] array *member*'s element read on the current object is
// trusted outside a constructor, like the class-type member in HasAggMember
// below.
struct WithArrMember {
  [[uninit]] int a[2];
  int get() { return a[0]; } // OK: trusted
};

// Discarded values and address-taking apply no lvalue-to-rvalue conversion
// and are not reads; bindings to the array or its elements stay the
// ref_to_uninit checks' territory (regression guards, unchanged behavior). An
// element store is not a read either, but is itself banned as delayed
// initialization (uninit_write; full coverage in
// safety-profile-init-write.cpp).
void test_element_read_negatives(int i) {
  [[uninit]] int a[2];
  a[0] = 1;                         // expected-error {{writing an element of an '[[uninit]]' object does not initialize it under profile 'std::init'; initialize the whole object}}
  (void)a[0];                       // OK: discarded value
  int *p [[ref_to_uninit]] = &a[0]; // OK: address-of is not a read; binding checked by ref_to_uninit
  int *q [[ref_to_uninit]] = a;     // OK: array decay is a binding, not a read
  // no-profiles-warning@+1 {{'profiles::suppress' attribute ignored}}
  [[profiles::suppress(std::init, rule: "uninit_read")]] { take_value(a[i]); } // OK: rule-targeted suppress
  (void)p; (void)q;
}

// std::byte arrays stay exempt (paper §4.5).
void test_element_read_byte_exempt() {
  [[uninit]] std::byte b[2];
  std::byte v = b[0]; // OK
  (void)v;
}

// A read of a flow-tracked subobject is judged on the instantiation's own
// CFG: once, at instantiation.
template <typename T>
void template_element_read_bad() {
  [[uninit]] T a[2];
  int y = a[0]; // expected-error {{read of a subobject of an '[[uninit]]' object accesses uninitialized memory under profile 'std::init'}}
  (void)y;
}
template void template_element_read_bad<int>(); // expected-note {{in instantiation of function template specialization 'template_element_read_bad<int>' requested here}}

// The §5.2 trust pattern is preserved: a scalar [[uninit]] *member* of the
// current object may be assigned in the constructor body (flow-checked by the
// ctor-body pass), so a member-function read of it is not flagged here.
struct BodyInit {
  int m [[uninit]];
  BodyInit() { m = 1; }
  int get() { return m; } // OK: trusted, assigned in the constructor body
};

// A subobject read of a *class-type* [[uninit]] member of the current object
// is trusted the same way outside a constructor.
struct HasAggMember {
  Pair agg [[uninit]];
  int get() { return agg.x; } // OK: trusted
};

// A member read of a flow-tracked local is judged on the instantiation's own
// CFG, dependent or not: once, at instantiation.
template <typename T>
void template_member_read_bad() {
  Pair s [[uninit]];
  int y = s.x; // expected-error {{read of a subobject of an '[[uninit]]' object accesses uninitialized memory under profile 'std::init'}}
  (void)y;
}
template void template_member_read_bad<int>(); // expected-note {{in instantiation of function template specialization 'template_member_read_bad<int>' requested here}}

// A read through a [[ref_to_uninit]] parameter inside a template body is
// judged on each instantiation's own CFG, whether its operand depends on the
// template's parameters or not: once per instantiation.
template <typename T>
void template_read_nondependent_bad(int *p [[ref_to_uninit]]) {
  int y = *p; // expected-error {{read through a '[[ref_to_uninit]]' pointer or reference accesses uninitialized memory under profile 'std::init'}}
  (void)y;
}
template void template_read_nondependent_bad<int>(int *); // expected-note {{in instantiation of function template specialization 'template_read_nondependent_bad<int>' requested here}}

template <typename T>
T template_read_dependent_bad(T *p [[ref_to_uninit]]) {
  return *p; // expected-error {{read through a '[[ref_to_uninit]]' pointer or reference accesses uninitialized memory under profile 'std::init'}}
}
template int template_read_dependent_bad<int>(int *); // expected-note {{in instantiation of function template specialization 'template_read_dependent_bad<int>' requested here}}

// A never-instantiated pattern's read of flow-tracked storage is not
// diagnosed: the pattern's body is never analyzed.
template <typename T>
void template_read_never_instantiated(int *p [[ref_to_uninit]]) {
  int y = *p; // not diagnosed: never instantiated
  (void)y;
}

// An all-global read is not flow-tracked: it is judged once, at the
// definition, although the instantiation rebuilds the initialization of y.
// no-profiles-warning@+1 {{'profiles::suppress' attribute ignored}}
[[profiles::suppress(std::init, rule: "static_marker")]] [[uninit]] Pair g_uninit_pair;

template <typename T>
void template_global_read_bad() {
  int y = g_uninit_pair.x; // expected-error {{read of a subobject of an '[[uninit]]' object accesses uninitialized memory under profile 'std::init'}}
  (void)y;
}
template void template_global_read_bad<int>();

// A read through a global marked pointer in a template is judged once too
extern int *g_marked_ptr [[ref_to_uninit]];
template <typename T> int template_global_marked_read() {
  return *g_marked_ptr; // expected-error {{read through a '[[ref_to_uninit]]' pointer or reference accesses uninitialized memory under profile 'std::init'}}
}
template int template_global_marked_read<int>();

template <typename T>
void template_global_read_never_instantiated() {
  int y = g_uninit_pair.x; // expected-error {{read of a subobject of an '[[uninit]]' object accesses uninitialized memory under profile 'std::init'}}
  (void)y;
}

// A compound assignment and a built-in ++/-- read the old value before
// storing, but build no lvalue-to-rvalue node for the operand, so the
// operator sites check the load directly. Every compound form through a
// [[ref_to_uninit]] pointer or reference is diagnosed; the shift forms load
// through their LHS promotion instead and must fire exactly once. Reading an
// unmarked pointer's pointee is trusted, and ++ on the marked pointer itself
// reads the (initialized) pointer object, not through it. Each form gets a
// fresh marker: a compound form both reads (the error) and stores, and the
// store initializes the pointee for the paths after it (see
// test_pointee_store_credit) -- except through an element access, which is
// never initialized (p[i] below, after *p's store; paper §5.4).
void test_compound_read_through(int *p [[ref_to_uninit]], int *q,
                                int &r [[ref_to_uninit]],
                                Inner *ptr [[ref_to_uninit]], int i,
                                int *p2 [[ref_to_uninit]],
                                int *p3 [[ref_to_uninit]],
                                int &r2 [[ref_to_uninit]],
                                int *p4 [[ref_to_uninit]]) {
  *p += 1;     // expected-error {{read through a '[[ref_to_uninit]]' pointer or reference accesses uninitialized memory under profile 'std::init'}}
  p[i] -= 1;   // expected-error {{read through a '[[ref_to_uninit]]' pointer or reference accesses uninitialized memory under profile 'std::init'}}
  r *= 2;      // expected-error {{read through a '[[ref_to_uninit]]' pointer or reference accesses uninitialized memory under profile 'std::init'}}
  ptr->m |= 1; // expected-error {{read through a '[[ref_to_uninit]]' pointer or reference accesses uninitialized memory under profile 'std::init'}} \
               // expected-error {{writing a member of uninitialized storage reached through a '[[ref_to_uninit]]' pointer or reference does not initialize it under profile 'std::init'; initialize the whole object ('construct_at()' for a class object)}}
  ++*p2;       // expected-error {{read through a '[[ref_to_uninit]]' pointer or reference accesses uninitialized memory under profile 'std::init'}}
  (*p3)--;     // expected-error {{read through a '[[ref_to_uninit]]' pointer or reference accesses uninitialized memory under profile 'std::init'}}
  ++r2;        // expected-error {{read through a '[[ref_to_uninit]]' pointer or reference accesses uninitialized memory under profile 'std::init'}}
  *p4 <<= 1;   // expected-error {{read through a '[[ref_to_uninit]]' pointer or reference accesses uninitialized memory under profile 'std::init'}}
  *q += 1;     // OK: an unmarked pointer is trusted initialized
  ++p;         // OK: reads the pointer object itself, not through it
}

void test_compound_read_suppress(int *p [[ref_to_uninit]]) {
  // no-profiles-warning@+1 {{'profiles::suppress' attribute ignored}}
  [[profiles::suppress(std::init, rule: "uninit_read")]] { *p += 1; } // OK: rule-targeted suppress
}

// A compound read through a flow-tracked pointer is judged on the
// instantiation's own CFG: once, at instantiation.
template <typename T>
void template_compound_read_bad(int *p [[ref_to_uninit]]) {
  *p += 1; // expected-error {{read through a '[[ref_to_uninit]]' pointer or reference accesses uninitialized memory under profile 'std::init'}}
}
template void template_compound_read_bad<int>(int *); // expected-note {{in instantiation of function template specialization 'template_compound_read_bad<int>' requested here}}

// A whole-`*p` store through a [[ref_to_uninit]] pointer is the pointee's
// initialization (paper §4.3/§4.5): whole-`*p` reads after it are legal, and
// the paper's reverse direction applies to bindings: the pointer now refers
// to initialized memory and REQUIRES an unmarked target. Element accesses
// are never initialized by it (§5.4's random-access ban), and after a reseat
// `*p` names the new referent.
void test_pointee_store_credit(int *p [[ref_to_uninit]]) {
  *p = 5;      // OK: the write initializes the pointee
  *p = 7;      // OK: further whole-entity stores stay legal
  int x = *p;  // OK: initialized (rejected before the store)
  int *r2 [[ref_to_uninit]] = p; // expected-error {{pointer marked '[[ref_to_uninit]]' must refer to uninitialized memory under profile 'std::init'}}
  (void)x; (void)r2;
}

void test_pointee_read_before_store(int *p [[ref_to_uninit]]) {
  int x = *p; // expected-error {{read through a '[[ref_to_uninit]]' pointer or reference accesses uninitialized memory under profile 'std::init'}}
  *p = 5;
  (void)x;
}

// A read through a marker after a store on one path only is rejected
void test_pointee_store_one_path(int *p [[ref_to_uninit]], bool c) {
  if (c)
    *p = 5;
  int x = *p; // expected-error {{read through a '[[ref_to_uninit]]' pointer or reference accesses uninitialized memory under profile 'std::init'}}
  (void)x;
}

// A read through a marker after a store on every path is accepted
void test_pointee_store_every_path(int *p [[ref_to_uninit]], bool c) {
  if (c)
    *p = 5;
  else
    *p = 6;
  int x = *p; // OK
  (void)x;
}

// A loop body's read through a marker precedes the first iteration's store
int test_pointee_store_after_read_in_loop(int *p [[ref_to_uninit]], bool c) {
  int s = 0;
  while (c) {
    s += *p; // expected-error {{read through a '[[ref_to_uninit]]' pointer or reference accesses uninitialized memory under profile 'std::init'}}
    *p = 1;
  }
  return s;
}

// The RHS load precedes the store in the CFG, so a self-assignment's RHS
// read is judged before its own store initializes the pointee.
void test_pointee_no_self_credit(int *p [[ref_to_uninit]]) {
  *p = *p; // expected-error {{read through a '[[ref_to_uninit]]' pointer or reference accesses uninitialized memory under profile 'std::init'}}
}

// Element stores neither initialize nor invalidate (§5.4/§5.5: element-wise
// state is untrackable by design)...
void test_subscript_store_no_credit(int *p [[ref_to_uninit]]) {
  p[0] = 1;
  int x = *p; // expected-error {{read through a '[[ref_to_uninit]]' pointer or reference accesses uninitialized memory under profile 'std::init'}}
  (void)x;
}

// A store through *p initializes p[0], the object *p names, and no other element
void test_subscript_read_not_credited(int *p [[ref_to_uninit]], int i) {
  *p = 5;
  int x = p[i]; // expected-error {{read through a '[[ref_to_uninit]]' pointer or reference accesses uninitialized memory under profile 'std::init'}}
  int y = p[0];
  int z = p[1]; // expected-error {{read through a '[[ref_to_uninit]]' pointer or reference accesses uninitialized memory under profile 'std::init'}}
  (void)x; (void)y; (void)z;
}

// Reseating the pointer -- plain assignment, compound arithmetic, or ++ --
// makes `*p` name the new referent: another marked pointer's never-stored
// referent, or anonymous storage the marker asserts uninitialized.
void test_reseat_clears_credit(int *p [[ref_to_uninit]],
                               int *q [[ref_to_uninit]], int n) {
  *p = 5;
  p = q;
  int x = *p; // expected-error {{read through a '[[ref_to_uninit]]' pointer or reference accesses uninitialized memory under profile 'std::init'}}
  *p = 5;
  p += n;
  int y = *p; // expected-error {{read through a '[[ref_to_uninit]]' pointer or reference accesses uninitialized memory under profile 'std::init'}}
  *p = 5;
  p++;
  int z = *p; // expected-error {{read through a '[[ref_to_uninit]]' pointer or reference accesses uninitialized memory under profile 'std::init'}}
  (void)x; (void)y; (void)z;
}

// A store through a transparent cast initializes (and reseats) exactly like
// its uncast form, symmetric with the recognizers' cast pass-through (§4.3):
// a cast does not launder the store any more than it launders the marking.
void test_cast_store_credits_whole() {
  int u [[uninit]];
  (int &)u = 5;
  int *q = &u; // OK: the cast store initialized u whole
  (void)q;
}
void test_cast_store_fires_reverse() {
  int u [[uninit]];
  (int &)u = 5;
  int *m [[ref_to_uninit]] = &u; // expected-error {{pointer marked '[[ref_to_uninit]]' must refer to uninitialized memory under profile 'std::init'}}
  (void)m;
}
void test_cast_deref_store_credits_pointee(int *p [[ref_to_uninit]]) {
  *(int *)p = 5;
  int v = *p; // OK: the cast deref store initialized the pointee
  (void)v;
}
void test_cast_reseat_clears(int *p [[ref_to_uninit]],
                             int *q [[ref_to_uninit]]) {
  *p = 5;
  (int *&)p = q; // OK both sides: p's own reseat, judged by p's marker
  int v = *p; // expected-error {{read through a '[[ref_to_uninit]]' pointer or reference accesses uninitialized memory under profile 'std::init'}}
  (void)v;
}

// Handing out a *mutable alias* of the marked pointer object (T*& or T**)
// lets the holder reseat it, so after the escape the referent is neither
// definitely initialized (a marked binding is not forced) nor definitely
// uninitialized (an unmarked binding stays accepted: the callee may equally
// leave the pointer alone).
void alias_by_ref(int *&);
void alias_by_ptr(int **);
void alias_by_const_ref(int *const &);
void test_alias_escape_by_reference(int *p [[ref_to_uninit]]) {
  *p = 5;
  alias_by_ref(p);
  int *u2 = p;                  // OK: the referent may still be initialized
  int *m [[ref_to_uninit]] = p; // OK: the callee may have reseated p; asserts the referent uninitialized from here
  (void)m; (void)u2;
}
void test_alias_escape_by_pointer(int *p [[ref_to_uninit]]) {
  *p = 5;
  alias_by_ptr(&p);
  int *m [[ref_to_uninit]] = p; // OK: the callee may have reseated p
  (void)m;
}
void test_const_alias_does_not_withdraw(int *p [[ref_to_uninit]]) {
  *p = 5;
  alias_by_const_ref(p);
  int *m [[ref_to_uninit]] = p; // expected-error {{pointer marked '[[ref_to_uninit]]' must refer to uninitialized memory under profile 'std::init'}}
  (void)m;
}
void test_alias_escape_declaration_form(int *p [[ref_to_uninit]]) {
  *p = 5;
  int **pp = &p;
  int *m [[ref_to_uninit]] = p; // OK: pp can reseat p
  (void)pp; (void)m;
}
// A ternary-wrapped alias source escapes per named arm.
void test_alias_escape_ternary_source(int *p [[ref_to_uninit]], bool c) {
  *p = 5;
  int **pp = (c ? &p : &p);
  int *m [[ref_to_uninit]] = p; // OK: whichever arm escaped can reseat p
  (void)pp; (void)m;
}

// A variadic, thrown, or new-initializer binding of &p hands out a mutable
// alias of the marked pointer like any other binding.
void reseat_va(int, ...);
void test_alias_escape_variadic(int *p [[ref_to_uninit]]) {
  *p = 5;
  reseat_va(0, &p);
  int *m [[ref_to_uninit]] = p; // OK: the callee may have reseated p
  (void)m;
}
void test_alias_escape_new_paren(int *p [[ref_to_uninit]]) {
  *p = 5;
  int ***hp = new (int **)(&p);
  alias_by_ptr(*hp);
  int *m [[ref_to_uninit]] = p; // OK: the callee may have reseated p
  (void)m;
}
void test_alias_escape_new_brace(int *p [[ref_to_uninit]]) {
  *p = 5;
  int ***hp = new int **{&p};
  alias_by_ptr(*hp);
  int *m [[ref_to_uninit]] = p; // OK: the callee may have reseated p
  (void)m;
}
void test_alias_escape_throw(int *p [[ref_to_uninit]]) {
  *p = 5;
  try {
    throw &p;
  } catch (int **pp) {
    alias_by_ptr(pp);
  }
  int *m [[ref_to_uninit]] = p; // OK: the handler may have reseated p
  (void)m;
}

// A lambda capturing the marked pointer by reference holds the same mutable
// alias as `pp = &p` above and escapes the pointer the same way.
void test_alias_escape_by_ref_capture(int *p [[ref_to_uninit]]) {
  *p = 5;
  auto c = [&p] {};
  int *u2 = p;                  // OK: the referent may still be initialized
  int *m [[ref_to_uninit]] = p; // OK: the closure may have reseated p; asserts the referent uninitialized from here
  (void)c; (void)m; (void)u2;
}
void test_alias_escape_by_ref_capture_default(int *p [[ref_to_uninit]]) {
  *p = 5;
  auto c = [&] { (void)p; };
  int *m [[ref_to_uninit]] = p; // OK: the closure may have reseated p
  (void)c; (void)m;
}
// A const-qualified pointer cannot be reseated: no escape (mirror of
// test_const_alias_does_not_withdraw).
void test_const_capture_does_not_withdraw(int *const cp [[ref_to_uninit]]) {
  *cp = 5;
  auto c = [&cp] {};
  int *m [[ref_to_uninit]] = cp; // expected-error {{pointer marked '[[ref_to_uninit]]' must refer to uninitialized memory under profile 'std::init'}}
  (void)c; (void)m;
}
// A by-ref capture of a marked *reference* is unchanged: references cannot
// be reseated, so the referent stays definitely initialized through the
// capture.
void test_marked_reference_capture_keeps_credit(int &r [[ref_to_uninit]]) {
  r = 5;
  auto c = [&r] { (void)r; };
  int *m [[ref_to_uninit]] = &r; // expected-error {{pointer marked '[[ref_to_uninit]]' must refer to uninitialized memory under profile 'std::init'}}
  (void)c; (void)m;
}

// Only a local marked pointer's pointee is flow-tracked, so a
// [[ref_to_uninit]] *member* pointer's read keeps failing even after a store
// through the exact same lvalue: pointee aliasing is per-value, not
// per-object (a copy of the object shares the pointee), so tracking `(w, p)`
// would be unsound the moment w is copied.
struct WithMarkedPtrField {
  int *p [[ref_to_uninit]] = &g_uninit;
};
void test_member_pointer_never_credited(WithMarkedPtrField w) {
  *w.p = 5;
  int x = *w.p; // expected-error {{read through a '[[ref_to_uninit]]' pointer or reference accesses uninitialized memory under profile 'std::init'}}
  (void)x;
}

// A member store through a marked class-typed pointer is a subobject store:
// rejected by uninit_write (the piecemeal ban; whole-object construct_at is
// the remedy) and initializing nothing, so the member read after it still
// fails.
void test_member_store_never_credits(Inner *ptr [[ref_to_uninit]]) {
  ptr->m = 5; // expected-error {{writing a member of uninitialized storage reached through a '[[ref_to_uninit]]' pointer or reference does not initialize it under profile 'std::init'; initialize the whole object ('construct_at()' for a class object)}}
  int y = ptr->m; // expected-error {{read through a '[[ref_to_uninit]]' pointer or reference accesses uninitialized memory under profile 'std::init'}}
  (void)y;
}

// Whole-pointee assignment of a CLASS pointee never reaches the built-in
// assignment funnel: it resolves to the member operator=, whose implicit
// object parameter binds the uninitialized pointee -- the object-argument
// rule's rejection, for the element form too. The sanctioned class-pointee
// initialization is construct_at.
void test_class_pointee_assignment(Pair *p [[ref_to_uninit]]) {
  *p = Pair{1, 2}; // expected-error {{calling member function 'operator=' binds its implicit object parameter to uninitialized memory under profile 'std::init'}}
}
void test_class_element_assignment(Pair *p [[ref_to_uninit]]) {
  p[2] = Pair{1, 2}; // expected-error {{calling member function 'operator=' binds its implicit object parameter to uninitialized memory under profile 'std::init'}}
}
// An explicit-object (deducing-this) operator= declares its object as
// parameter 0, so the same shape is rejected by the parameter-binding
// funnel instead: the unmarked `this EPair &self` parameter must not bind
// uninitialized memory.
struct EPair {
  int x;
  int y;
  EPair &operator=(this EPair &self, const EPair &o);
};
void test_explicit_object_assignment(EPair *p [[ref_to_uninit]]) {
  *p = EPair{1, 2}; // expected-error {{reference to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}
}

// A whole-member store initializes exactly that member of that object (paper
// §4.2: "After initialization, the object is no longer [[uninit]]"; §6:
// ordinary assignment initializes a built-in): `a.m = 5` on a directly named
// local, or `this->m = 5` on the current object, makes a later binding of
// that member through the same base legal, judged by the flow state of the
// enclosing body; unrelated objects and other function bodies share nothing.
struct MemberCredit { int m [[uninit]]; }; // expected-note {{member 'm' declared here}}
void mc_sink_ptr(int *);
void mc_sink_ref(const int &);
void mc_fill(int *p [[ref_to_uninit]]);

void test_member_store_credit() {
  MemberCredit a;
  mc_sink_ref(a.m); // expected-error {{reference to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}
  mc_sink_ptr(&a.m); // expected-error {{pointer to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}
  a.m = 5;
  mc_sink_ref(a.m);  // OK: initialized
  mc_sink_ptr(&a.m); // OK: initialized
  int *q = &a.m;     // OK: initialized
  (void)q;
}

// The reverse direction applies too (mirroring test_assign_credited_to_marked):
// an initialized member requires an unmarked target.
void test_member_credit_reverse_direction() {
  MemberCredit a;
  a.m = 5;
  mc_fill(&a.m); // expected-error {{pointer marked '[[ref_to_uninit]]' must refer to uninitialized memory under profile 'std::init'}}
}

// The state is per object: a store to one local's member says nothing about
// another local of the same type (and per §5.2, nothing about a copy).
void test_member_credit_per_object() {
  MemberCredit a1, a2;
  a1.m = 5;
  mc_sink_ref(a1.m); // OK: initialized
  mc_sink_ref(a2.m); // expected-error {{reference to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}
}

// Current-object members are tracked per body: `m = 5` in one member
// function says nothing about a binding in another, `this->m` / `m` /
// `(*this).m` name the same member within one body, and a this-capturing
// lambda's body is its own function (its stores and the enclosing function's
// do not mix, in either direction).
struct ThisMemberCredit {
  int m [[uninit]];
  void store_then_bind() {
    this->m = 5;
    mc_sink_ref(m);          // OK: initialized (the same member as this->m)
    mc_sink_ptr(&(*this).m); // OK: initialized
  }
  void bind_without_store() {
    mc_sink_ref(m); // expected-error {{reference to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}
  }
  void lambda_store_isolated() {
    auto l = [this] { m = 5; }; // a store in the lambda's own body
    mc_sink_ptr(&m); // expected-error {{pointer to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}
    (void)l;
  }
  void lambda_bind_isolated() {
    m = 5; // a store in this body only
    auto l = [this] {
      mc_sink_ptr(&m); // expected-error {{pointer to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}
    };
    (void)l;
  }
};

// In a constructor body the same flow state judges bindings and governs
// reads (safety-profile-init-ctor-body.cpp).
struct CtorMemberCredit {
  int m [[uninit]];
  CtorMemberCredit() {
    m = 5;
    mc_sink_ptr(&m); // OK: initialized by the store above
  }
  CtorMemberCredit(int) {
    mc_sink_ptr(&m); // expected-error {{pointer to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}
    m = 5;
  }
};

// Compound assignment and ++/-- read and then write: the read of the
// unassigned member is rejected, and the write initializes it for later
// bindings.
void test_member_credit_compound() {
  MemberCredit a;
  a.m += 1; // expected-error {{member 'm' is read before initialization under profile 'std::init'}}
  mc_sink_ref(a.m); // OK: the compound store initialized a.m
}

// Only a scalar member directly on a named object is flow-tracked. A store
// below a marked class-type member (x.agg.m) is itself the banned piecemeal
// initialization (uninit_write, §5.4) and initializes nothing -- the later
// binding still sees agg's marker below top level. A whole-member `x.agg =
// ...` cannot initialize either: a class-typed assignment is a member
// operator= call on uninitialized storage, rejected outright.
struct AggMemberCredit { MemberCredit agg [[uninit]]; };
void test_member_credit_single_level() {
  AggMemberCredit x;
  x.agg.m = 5; // expected-error {{writing a member of an '[[uninit]]' object does not initialize it under profile 'std::init'; initialize the whole object}}
  mc_sink_ptr(&x.agg.m); // expected-error {{pointer to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}
  x.agg = MemberCredit(); // expected-error {{calling member function 'operator=' binds its implicit object parameter to uninitialized memory under profile 'std::init'}}
}

// A member of an object reached through a reference or pointer parameter is
// not flow-tracked: the store is trusted as a write, but the binding through
// that alias is judged by its form and stays strict.
void test_member_credit_alias_boundary(MemberCredit &r, MemberCredit *p) {
  r.m = 5;
  mc_sink_ref(r.m); // expected-error {{reference to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}
  p->m = 5;
  mc_sink_ptr(&p->m); // expected-error {{pointer to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}
}

// A flow-tracked binding inside a template is judged on the instantiation's
// own CFG, so the store-then-bind sequence holds in templates too.
template <typename T>
struct TmplMemberCredit {
  int m [[uninit]];
  void f() {
    this->m = 5;
    mc_sink_ref(this->m); // OK: judged at instantiation
  }
};
template struct TmplMemberCredit<int>;

// TreeTransform hands a fully non-dependent statement back *unchanged* when
// instantiating a body, so `m = 5` inside a generic lambda is the pattern's
// node in every instantiation's CFG; the CFG analyzes a reused node like a
// rebuilt one, so each instantiated call operator sees the store.
struct GenericLambdaMemberCredit {
  int m [[uninit]];
  void go() {
    auto l = [this](auto) {
      m = 5;
      mc_sink_ref(m);  // OK: initialized in each instantiation's CFG
      mc_sink_ptr(&m); // OK
    };
    l(1);
    l(2L);
  }
};

// The same statement reuse through a non-generic lambda in a member function
// template.
struct LambdaInMemberTemplateCredit {
  int m [[uninit]];
  template <class T> void go() {
    auto l = [this] { m = 5; mc_sink_ref(m); }; // OK
    l();
  }
};
template void LambdaInMemberTemplateCredit::go<int>();

// [[now_init]] (P4222R2 §6.2): binding an entity to a [[ref_to_uninit]]
// parameter of a [[now_init]] function initializes it exactly like the
// equivalent direct store -- the callee initializes the storage it was
// handed. A plain (non-[[now_init]]) callee initializes nothing (the paper
// reserves callee-initialization for exactly this annotation).
[[now_init]] void now_init_fill(int *p [[ref_to_uninit]]);
[[now_init]] void now_init_fill_ref(int &r [[ref_to_uninit]]);
[[now_init]] void now_init_variadic(int *p [[ref_to_uninit]], ...);
void ni_sink(int *);
void ni_cref(const int &);

void test_now_init_whole_local() {
  int u [[uninit]];
  ni_sink(&u);       // expected-error {{pointer to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}
  now_init_fill(&u); // OK: marked target, uninitialized source
  ni_sink(&u);       // OK: the callee initialized u
  ni_cref(u);        // OK
  now_init_fill(&u); // expected-error {{pointer marked '[[ref_to_uninit]]' must refer to uninitialized memory under profile 'std::init'}}
}

// A plain callee taking the same marked parameter initializes nothing: the
// binding after it stays the strict error.
void plain_fill(int *p [[ref_to_uninit]]);
void test_plain_callee_no_credit() {
  int u [[uninit]];
  plain_fill(&u);
  ni_sink(&u); // expected-error {{pointer to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}
}

// Passing the marked pointer's *value* is §6.2's initialize2(p) example
// verbatim: the callee initializes the pointee, so whole-`*p` accesses after
// the call are legal -- until the pointer is reseated.
void test_now_init_pointee(int *p [[ref_to_uninit]]) {
  int before = *p; // expected-error {{read through a '[[ref_to_uninit]]' pointer or reference accesses uninitialized memory under profile 'std::init'}}
  now_init_fill(p); // OK: marked-to-marked binding
  int v = *p;       // OK: the callee initialized the pointee
  ni_sink(p);       // OK: p now refers to initialized memory
  (void)before; (void)v;
}

void test_now_init_reseat(int *p [[ref_to_uninit]], int *q [[ref_to_uninit]]) {
  now_init_fill(p);
  p = q;      // p refers to q's referent, never stored through
  int x = *p; // expected-error {{read through a '[[ref_to_uninit]]' pointer or reference accesses uninitialized memory under profile 'std::init'}}
  (void)x;
}

void test_now_init_reference(int &r [[ref_to_uninit]]) {
  now_init_fill_ref(r); // OK: marked reference onward to a marked parameter
  int v = r;            // OK: the referent is initialized (never lapses)
  (void)v;
}

// A ternary-wrapped [[now_init]] argument may construct either arm: an unmarked binding of one is accepted, a marked binding rejected
void test_now_init_ternary_arms(bool c) {
  int u [[uninit]], v [[uninit]];
  now_init_fill(c ? &u : &v);
  int *w = &u;                   // OK: 'u' may be initialized
  int *m [[ref_to_uninit]] = &u; // expected-error {{pointer marked '[[ref_to_uninit]]' must refer to uninitialized memory under profile 'std::init'}}
  (void)w;
  (void)m;
}

// A [[now_init]] argument whose arms name one storage initializes it
void test_now_init_ternary_one_storage(bool c) {
  int u [[uninit]];
  now_init_fill(c ? &u : &u);
  int *w = &u;                   // OK
  int *m [[ref_to_uninit]] = &u; // expected-error {{pointer marked '[[ref_to_uninit]]' must refer to uninitialized memory under profile 'std::init'}}
  (void)w;
  (void)m;
}

// A member is initialized as by a direct member store, with the same
// boundaries: a member of a parameter-reached object is not flow-tracked.
void test_now_init_member() {
  MemberCredit a;
  now_init_fill(&a.m); // OK
  mc_sink_ptr(&a.m);   // OK: a.m initialized by the callee
  mc_sink_ref(a.m);    // OK
}
void test_now_init_member_boundary(MemberCredit &r) {
  now_init_fill(&r.m); // OK: marked target, uninitialized source
  mc_sink_ptr(&r.m);   // expected-error {{pointer to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}
}

// A marked local pointer or reference refers to the storage its latest
// binding names, so a store, a [[now_init]] call, or a binding through
// either name sees one state.
void test_referent_now_init_through_pointer() {
  int u [[uninit]];
  int *p [[ref_to_uninit]] = &u;
  now_init_fill(p);
  ni_sink(&u);                   // OK: the callee initialized u through p
  int *m [[ref_to_uninit]] = &u; // expected-error {{pointer marked '[[ref_to_uninit]]' must refer to uninitialized memory under profile 'std::init'}}
  (void)m;
}
void test_referent_store_through_pointer() {
  int u [[uninit]];
  int *p [[ref_to_uninit]] = &u;
  *p = 1;
  int *q = &u;                   // OK: initialized through p
  int *m [[ref_to_uninit]] = &u; // expected-error {{pointer marked '[[ref_to_uninit]]' must refer to uninitialized memory under profile 'std::init'}}
  (void)q; (void)m;
}
void test_referent_store_to_local() {
  int u [[uninit]];
  int *p [[ref_to_uninit]] = &u;
  u = 5;
  int v = *p;                   // OK: u is initialized
  int *m [[ref_to_uninit]] = p; // expected-error {{pointer marked '[[ref_to_uninit]]' must refer to uninitialized memory under profile 'std::init'}}
  (void)v; (void)m;
}
void test_referent_marked_reference() {
  int u [[uninit]];
  int &r [[ref_to_uninit]] = u;
  r = 5;
  int *q = &u;                    // OK: initialized through r
  int *pr [[ref_to_uninit]] = &r; // expected-error {{pointer marked '[[ref_to_uninit]]' must refer to uninitialized memory under profile 'std::init'}}
  (void)q; (void)pr;
}
void test_referent_tracked_member() {
  MemberCredit a;
  int *p [[ref_to_uninit]] = &a.m;
  *p = 1;
  mc_sink_ptr(&a.m); // OK: initialized through p
}

// The referent is resolved at each program point: a reseat changes what the
// pointer refers to from there on and keeps what it credited before.
void test_referent_reseat_keeps_credit() {
  int u [[uninit]], v [[uninit]];
  int *p [[ref_to_uninit]] = &u;
  *p = 1;
  int *q = &u; // OK: initialized through p
  p = &v;
  *p = 2;
  int *w = &v;                   // OK: initialized through p
  int *m [[ref_to_uninit]] = &u; // expected-error {{pointer marked '[[ref_to_uninit]]' must refer to uninitialized memory under profile 'std::init'}}
  (void)q; (void)w; (void)m;
}

// Handing out a mutable alias of the pointer gives it an anonymous referent
// of unknown state; the local it referred to keeps its state.
void test_referent_alias_escape() {
  int u [[uninit]];
  int *p [[ref_to_uninit]] = &u;
  *p = 1;
  alias_by_ref(p);
  int *w = &u;                  // OK: u stays initialized
  int *m [[ref_to_uninit]] = p; // OK: unknown state
  (void)w; (void)m;
}

// A copy of a marked pointer refers to the same anonymous referent; once the
// source is reseated to an untracked source, nothing describes that
// referent, so nothing fires through the copy.
void test_referent_copy_then_source_reseat(int *q [[ref_to_uninit]]) {
  int *p2 [[ref_to_uninit]] = q;
  *p2 = 1;
  q = &g_uninit;
  int v = *p2;                   // OK: unknown referent
  int *m [[ref_to_uninit]] = p2; // OK: unknown referent
  (void)v; (void)m;
}

// A store whose target names several pointers leaves each referent
// unidentified.
void test_referent_conditional_store_target(bool c) {
  int u [[uninit]], v [[uninit]];
  int *p [[ref_to_uninit]] = &v;
  int *q [[ref_to_uninit]] = &v;
  (c ? p : q) = &u;
  int x = *p; // OK: unknown referent
  (void)x; (void)q;
}

// A pointer declared in a loop body refers to its initializer's storage on
// every iteration.
[[now_uninit]] void nu_wipe_in_loop(int *p);
void test_referent_in_loop(bool c) {
  int u [[uninit]];
  while (c) {
    int *p [[ref_to_uninit]] = &u;
    now_init_fill(p);
    ni_sink(&u);         // OK: initialized through p
    nu_wipe_in_loop(&u); // OK: initialized storage is destroyed
  }
}

// Each iteration's declaration begins a new, unassigned object
void test_loop_local_redeclared(int n) {
  for (int i = 0; i < n; ++i) {
    int u [[uninit]];
    ni_sink(&u); // expected-error {{pointer to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}
    u = i;
    MemberCredit a;
    mc_sink_ptr(&a.m); // expected-error {{pointer to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}
    a.m = i;
  }
}

// A loop body's destroy before any store finds the new object unassigned
void test_loop_local_redeclared_destroy(int n) {
  while (n--) {
    int u [[uninit]];
    nu_wipe_in_loop(&u); // expected-error {{uninitialized storage is destroyed by a '[[now_uninit]]' function under profile 'std::init'}}
    u = n;
  }
}

// A backward goto across a tracked local's declaration begins a new object
void test_backward_goto_redeclares(bool c) {
again:
  MemberCredit a;
  mc_sink_ptr(&a.m); // expected-error {{pointer to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}
  a.m = 1;
  if (c)
    goto again;
}

// A copy of a captured marked pointer refers to what the capture refers to:
// the enclosing body decides its state until the copy's marker asserts it
// uninitialized.
void test_referent_copy_of_capture(int *q [[ref_to_uninit]]) {
  auto l = [&q] {
    int *p [[ref_to_uninit]] = q; // OK: unknown state
    int v = *p; // expected-error {{read through a '[[ref_to_uninit]]' pointer or reference accesses uninitialized memory under profile 'std::init'}}
    *p = 1;
    int *m [[ref_to_uninit]] = q; // expected-error {{pointer marked '[[ref_to_uninit]]' must refer to uninitialized memory under profile 'std::init'}}
    (void)v; (void)m;
  };
  (void)l;
}

// A __block marked pointer can be reseated by a block body the analysis does
// not see, so it never refers to named storage.
void test_referent_block_pointer() {
  int u [[uninit]];
  __block int *p [[ref_to_uninit]] = &u;
  *p = 1;
  int *w = &u; // expected-error {{pointer to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}
  (void)w;
}

// A store whose target names a marked pointer on only some of its arms
// leaves that pointer's referent unidentified: no binding is judged for
// such a target, and the pointer may not have been reseated at all.
void test_referent_mixed_marking_store_target(bool c, int *r) {
  int u [[uninit]];
  u = 1;
  int *p [[ref_to_uninit]] = &g_uninit;
  (c ? p : r) = &u;
  int *m [[ref_to_uninit]] = p; // OK: unknown referent
  int *w = &u;                  // OK: u keeps its state
  (void)m; (void)w;
}

// A marked binding asserts its referent uninitialized from there on, under
// every name that reaches the storage.
void test_assert_copy_of_escaped(int *q [[ref_to_uninit]]) {
  alias_by_ref(q);
  int *p [[ref_to_uninit]] = q; // OK: unknown state
  int *w = p;  // expected-error {{pointer to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}
  int x = *p;  // expected-error {{read through a '[[ref_to_uninit]]' pointer or reference accesses uninitialized memory under profile 'std::init'}}
  int *w2 = q; // expected-error {{pointer to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}
  (void)w; (void)x; (void)w2;
}
void test_assert_may_initialized_local(bool c) {
  int u [[uninit]];
  if (c)
    u = 1;
  int *p [[ref_to_uninit]] = &u; // OK: not initialized on every path
  int y = *p;  // expected-error {{read through a '[[ref_to_uninit]]' pointer or reference accesses uninitialized memory under profile 'std::init'}}
  int *w = &u; // expected-error {{pointer to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}
  *p = 1;
  int *w2 = &u; // OK: stored through p
  (void)y; (void)w; (void)w2;
}
void test_assert_marked_reference(bool c) {
  int u [[uninit]];
  if (c)
    u = 1;
  int &r [[ref_to_uninit]] = u;
  int *w = &u; // expected-error {{pointer to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}
  (void)r; (void)w;
}

// The assertion holds after a rejected marked binding too.
void test_assert_after_rejected_binding() {
  int u [[uninit]];
  u = 1;
  int *p [[ref_to_uninit]] = &u; // expected-error {{pointer marked '[[ref_to_uninit]]' must refer to uninitialized memory under profile 'std::init'}}
  int *w = &u;                   // expected-error {{pointer to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}
  (void)p; (void)w;
}

// A binding to a marked parameter asserts nothing after the call.
void test_assert_not_by_parameter_binding(int *p [[ref_to_uninit]]) {
  alias_by_ref(p);
  take_uninit_ptr(p);
  int *u2 = p; // OK: the referent may still be initialized
  (void)u2;
}

// A read through a marker accepts a path past a mutable alias of the pointer
void test_read_after_alias_escape_one_path(int *p [[ref_to_uninit]], bool c) {
  *p = 5;
  if (c)
    alias_by_ptr(&p);
  int x = *p; // OK: initialized or of unknown state on every path
  (void)x;
}

// A read through a captured marker accepts the lambda body's entry state
void test_read_through_capture_one_path_store(int *q [[ref_to_uninit]], bool c) {
  auto l = [&q, c] {
    if (c)
      *q = 2;
    return *q; // OK: of unknown state on the other path
  };
  (void)l;
}

// A captured marker reseated to fresh storage on one path rejects the read
void test_read_through_capture_one_path_reseat(int *q [[ref_to_uninit]], bool c) {
  auto l = [&q, c] {
    if (c)
      q = &g_uninit;
    return *q; // expected-error {{read through a '[[ref_to_uninit]]' pointer or reference accesses uninitialized memory under profile 'std::init'}}
  };
  (void)l;
}

// The callee's initialization survives statement reuse in instantiated
// lambda bodies exactly like a direct store (see GenericLambdaMemberCredit
// above).
struct GenericLambdaNowInitMemberCredit {
  int m [[uninit]];
  void go() {
    auto l = [this](auto) {
      now_init_fill(&m);
      mc_sink_ptr(&m); // OK: initialized in each instantiation's CFG
    };
    l(1);
  }
};

// A variadic argument reaches no declared parameter, so a [[now_init]]
// callee initializes nothing through it (and it is checked as an unmarked
// target).
void test_now_init_variadic_no_credit() {
  int u [[uninit]];
  int w [[uninit]];
  now_init_variadic(&u, &w); // expected-error {{pointer to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}
  ni_sink(&u); // OK: the marked parameter initialized u
  ni_sink(&w); // expected-error {{pointer to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}
}

// [[now_init]] on a function template: a call to a concrete or a dependent
// [[now_init]] callee initializes its argument in each instantiation's CFG.
template <typename T>
[[now_init]] void now_init_tmpl(T *p [[ref_to_uninit]]);

template <typename T>
void template_now_init_nondependent() {
  int u [[uninit]];
  now_init_fill(&u);
  ni_sink(&u); // OK: judged at instantiation
}
template void template_now_init_nondependent<int>();

template <typename T>
void template_now_init_dependent() {
  T u [[uninit]];
  now_init_tmpl(&u);
  T *s = &u; // OK per instantiation: the call initializes first
  (void)s;
}
template void template_now_init_dependent<int>();

// R2 §4.4's now_init() library function works by form once its parameter
// carries the marker: its unmarked return classifies as initialized
// (trusted, §4.3), so the returned pointer launders the storage -- the
// paper's "cast in disguise" (its `return p;` definition is written once,
// under suppression). Clang supplies the marker for the library's
// std::now_init itself (safety-profile-init-std-lifecycle.cpp). What the
// declaration cannot do is legalize the *original name* after the call;
// that is exactly what the §6.2 [[now_init]] attribute adds when placed on
// the same declaration.
template <class T> T *now_init(T *p [[ref_to_uninit]]);
template <class T> [[now_init]] T *now_init_annotated(T *p [[ref_to_uninit]]);

void test_now_init_library_pattern() {
  int m [[uninit]];
  int v = *now_init(&m); // OK: the unmarked return is trusted
  int *s = now_init(&m); // OK: unmarked pointer from an unmarked return
  ni_cref(m); // expected-error {{reference to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}
  (void)v; (void)s;
}
void test_now_init_library_pattern_annotated() {
  int m [[uninit]];
  int *s = now_init_annotated(&m); // OK
  ni_cref(m); // OK: the attribute legalizes the original name
  (void)s;
}

// R2 §4.5's requested library annotation, verbatim: construct_at takes a
// [[ref_to_uninit]] pointer and returns a pointer to an initialized object.
// As a [[now_init]]-annotated declaration the lifecycle *start* works: the
// argument's whole object is initialized and a repeated construct_at is
// even caught by the reverse-direction rule (an initialized source no longer
// refers to uninitialized memory).
template <class T, class... A>
[[now_init]] T *construct_at(T *p [[ref_to_uninit]], A &&...args);

struct CtorAtPayload { int x; int y; };
void test_construct_at_bridge() {
  CtorAtPayload s [[uninit]];
  construct_at(&s, 1, 2);
  int v = s.x; // OK: construct_at initialized the whole object
  construct_at(&s, 3, 4); // expected-error {{pointer marked '[[ref_to_uninit]]' must refer to uninitialized memory under profile 'std::init'}}
  CtorAtPayload t [[uninit]];
  int w = t.x; // expected-error {{read of a subobject of an '[[uninit]]' object accesses uninitialized memory under profile 'std::init'}}
  (void)v; (void)w;
}

// The §4.5 lifecycle *end*, via [[now_uninit]] -- the recording §4.4 wishes
// for ("the object subjected to destroy_at() should be considered
// uninitialized, but there is no way of recording that in the code"): a
// call to a [[now_uninit]] function makes the storage bound to each
// pointer/reference parameter uninitialized again. Re-construction becomes
// legal, binding the storage to an unmarked target is the ordinary
// unmarked-direction violation, and a second destruction is the dedicated
// double_destroy violation: the callee's own parameters take initialized
// storage -- destroying storage that is still or again uninitialized is the
// dedicated destroy_uninit violation, while raw-release callees (free) keep
// any-state acceptance.
template <class T>
[[now_uninit]] void destroy_at(T *p);
[[now_uninit]] void nu_wipe(int *p);
[[now_uninit]] void nu_wipe_ref(int &r);
[[now_uninit]] void nu_wipe2(int *p, int *q);

void test_destroy_at_lifecycle() {
  CtorAtPayload s [[uninit]];
  construct_at(&s, 1, 2);
  destroy_at(&s);         // OK: destroys initialized storage
  construct_at(&s, 3, 4); // OK: uninitialized again (the bridge's error above)
  int v = s.x;            // OK: reinitialized
  destroy_at(&s);         // OK: re-destroy after re-construction
  (void)v;
}

void test_double_destroy() {
  int u [[uninit]];
  now_init_fill(&u);
  nu_wipe(&u); // OK
  nu_wipe(&u); // expected-error {{storage already destroyed is destroyed again by a '[[now_uninit]]' function under profile 'std::init'}}
}

// A marked binding keeps its referent's destroyed state: a destroy through the pointer is a double destroy
void test_assert_keeps_destroyed() {
  int u [[uninit]];
  u = 1;
  nu_wipe(&u);
  int *p [[ref_to_uninit]] = &u; // OK: destroyed storage is uninitialized
  nu_wipe(p); // expected-error {{storage already destroyed is destroyed again by a '[[now_uninit]]' function under profile 'std::init'}}
}
void test_assert_conditional_destroy(bool c) {
  int u [[uninit]];
  u = 1;
  if (c)
    nu_wipe(&u);
  int *p [[ref_to_uninit]] = &u; // OK: destroyed on one path
  nu_wipe(p); // expected-error {{storage already destroyed is destroyed again by a '[[now_uninit]]' function under profile 'std::init'}}
}

// Destroying storage that was never initialized is rejected: destruction
// makes an object uninitialized, so a first destroy of never-constructed
// storage is as much an access to raw memory as a second one ("Lifetimes",
// p4222r2.md:922-927 -- "it is an error to uninitialize an object twice").
// Raw-release callees (free) keep any-state acceptance: taking storage
// that may never have been constructed is their contract.
void test_destroy_never_initialized() {
  int u [[uninit]];
  nu_wipe(&u); // expected-error {{uninitialized storage is destroyed by a '[[now_uninit]]' function under profile 'std::init'}}
  int *r [[ref_to_uninit]] = &u; // OK: still uninitialized
  (void)r;
}

// A whole-entity store retires the destroyed state -- a write to a built-in
// is its (re)initialization -- so a later destroy is not a double destroy.
void test_store_retires_destroyed() {
  int u [[uninit]];
  u = 5;
  nu_wipe(&u);
  u = 7;
  nu_wipe(&u); // OK
}

// The destroyed state is per entity.
void test_double_destroy_pointee(int *p [[ref_to_uninit]]) {
  *p = 5;
  nu_wipe(p);
  nu_wipe(p); // expected-error {{storage already destroyed is destroyed again by a '[[now_uninit]]' function under profile 'std::init'}}
}
void test_double_destroy_member() {
  struct M { int m [[uninit]]; } a;
  a.m = 5;
  nu_wipe(&a.m);
  nu_wipe(&a.m); // expected-error {{storage already destroyed is destroyed again by a '[[now_uninit]]' function under profile 'std::init'}}
}

// After a reseat the pointer refers to q's referent, whose state is its own:
// the destroy after the reseat fires destroy_uninit (q's referent is
// uninitialized marked storage), not double_destroy.
void test_reseat_clears_destroyed(int *p [[ref_to_uninit]],
                                  int *q [[ref_to_uninit]]) {
  *p = 5;
  nu_wipe(p);
  p = q;
  nu_wipe(p); // expected-error {{uninitialized storage is destroyed by a '[[now_uninit]]' function under profile 'std::init'}}
}

// A ternary-wrapped destroy may have destroyed either arm: the pointee is no
// longer definitely initialized (the marked binding is legal again) nor
// definitely uninitialized (the unmarked binding stays accepted), and no
// destroyed state is recorded.
void test_destroy_ternary_arm(int *p [[ref_to_uninit]],
                              int *q [[ref_to_uninit]], bool c) {
  *p = 1;
  *q = 1;
  nu_wipe(c ? p : q);
  take_uninit_ptr(p); // OK: the pointee is no longer definitely initialized
  int *u2 = p;        // OK: the pointee may still be initialized
  (void)u2;
}

// A ternary-wrapped destroy whose arms name one pointer destroys its pointee
void test_destroy_ternary_one_pointer(int *p [[ref_to_uninit]], bool c) {
  *p = 1;
  nu_wipe(c ? p : p);
  take_uninit_ptr(p); // OK
  int *u2 = p; // expected-error {{pointer to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}
  nu_wipe(p); // expected-error {{storage already destroyed is destroyed again by a '[[now_uninit]]' function under profile 'std::init'}}
  (void)u2;
}

// The exact comma shape names one storage: it is destroyed and uninitialized
// again, so a second destroy is double_destroy.
void test_destroy_comma(int *p [[ref_to_uninit]]) {
  *p = 1;
  nu_wipe(((void)0, p));
  take_uninit_ptr(p); // OK: uninitialized again
  nu_wipe(p); // expected-error {{storage already destroyed is destroyed again by a '[[now_uninit]]' function under profile 'std::init'}}
}

// double_destroy stays definite by construction: a two-leaf destroy fires it
// only when every leaf is destroyed. With only p's arm destroyed the binding
// direction rejects the destroy of the uninitialized arm instead, and neither
// arm is definitely initialized afterwards.
void test_destroy_ternary_mixed_arms(int *p [[ref_to_uninit]],
                                     int *q [[ref_to_uninit]], bool c) {
  *p = 1;
  *q = 1;
  nu_wipe(p);
  nu_wipe(c ? p : q); // expected-error {{uninitialized storage is destroyed by a '[[now_uninit]]' function under profile 'std::init'}}
  int *mq [[ref_to_uninit]] = q; // OK: 'q' is no longer definitely initialized
  (void)mq;
}

// Destroying through a marked pointer with no prior store is rejected: the
// marker asserts an uninitialized referent at entry. A deliberate
// strictness -- if a helper filled the referent, mark the helper
// [[now_init]], store through the marker first, or suppress
// (ProfilesFrameworkInternals.rst, "Known Gaps (std::init)").
void test_destroy_marked_no_store(int *p [[ref_to_uninit]]) {
  nu_wipe(p); // expected-error {{uninitialized storage is destroyed by a '[[now_uninit]]' function under profile 'std::init'}}
}

// The by-reference parameter dispatches the glvalue recognizer: a fresh
// referent is rejected like the pointer form.
void test_destroy_by_reference_never_stored() {
  int u [[uninit]];
  nu_wipe_ref(u); // expected-error {{uninitialized storage is destroyed by a '[[now_uninit]]' function under profile 'std::init'}}
}

// The escape-strictness shape: a plain callee taking the marked parameter
// initializes nothing (only [[now_init]] does), so the destroy after it is
// rejected even if the callee did fill the storage -- the same strictness
// and remedies as test_plain_callee_no_credit above.
void test_destroy_after_plain_fill() {
  int u [[uninit]];
  plain_fill(&u);
  nu_wipe(&u); // expected-error {{uninitialized storage is destroyed by a '[[now_uninit]]' function under profile 'std::init'}}
}
void test_destroy_after_now_init_fill() {
  int u [[uninit]];
  now_init_fill(&u);
  nu_wipe(&u); // OK: the [[now_init]] callee initialized the storage
}

// A destroy-role callee may declare a parameter [[ref_to_uninit]]: the
// marker is the author's contract that the parameter takes
// possibly-uninitialized storage -- the annotation spelling for an
// unrecognized storage-release function (ProfilesFrameworkInternals.rst,
// "Known Gaps (std::init)") -- so destroy_uninit yields to it. Per parameter,
// unlike the reinitializer's call-wide exemption: a sibling unmarked parameter
// still fires.
[[now_uninit]] void nu_release(int *p [[ref_to_uninit]]);
[[now_uninit]] void nu_release2(int *p [[ref_to_uninit]], int *q);
void test_marked_param_destroy_exempt() {
  int u [[uninit]];
  nu_release(&u); // OK: the marked parameter accepts uninitialized storage
}
void test_marked_param_exemption_is_per_parameter() {
  int u [[uninit]], v [[uninit]];
  nu_release2(&u, &v); // expected-error {{uninitialized storage is destroyed by a '[[now_uninit]]' function under profile 'std::init'}}
}

// A conditional store leaves the storage initialized on some path, which
// accepts the destroy although one path destroys never-stored storage -- a
// missed diagnostic relative to the paper's "for acceptance all alternatives
// must provide the desired solution" ("Guarantees", p4222r2.md:1982-1985),
// the same lenient reading as the unmarked binding direction.
void test_conditional_store_then_destroy(bool c) {
  int u [[uninit]];
  if (c)
    u = 5;
  nu_wipe(&u); // OK: initialized on some path
}

// destroy_uninit and double_destroy are mutually exclusive by state: on
// never-stored storage the first destroy fires destroy_uninit -- and still
// records the destroyed state -- so the second fires double_destroy.
void test_destroy_uninit_then_double_destroy() {
  int u [[uninit]];
  nu_wipe(&u); // expected-error {{uninitialized storage is destroyed by a '[[now_uninit]]' function under profile 'std::init'}}
  nu_wipe(&u); // expected-error {{storage already destroyed is destroyed again by a '[[now_uninit]]' function under profile 'std::init'}}
}

// Each rule suppresses under its own name...
void test_suppress_destroy_uninit() {
  int u [[uninit]];
  // no-profiles-warning@+1 {{'profiles::suppress' attribute ignored}}
  [[profiles::suppress(std::init, rule: "destroy_uninit")]]
  nu_wipe(&u); // OK: suppressed
}
// ...and a suppressed double destroy yields silence, not a swapped
// destroy_uninit error: the branch keys on the state (destroyed), not on
// whether the double_destroy diagnostic was emitted.
void test_suppress_double_destroy_stays_silent() {
  int u [[uninit]];
  u = 1;
  nu_wipe(&u); // OK: destroying initialized storage
  // no-profiles-warning@+1 {{'profiles::suppress' attribute ignored}}
  [[profiles::suppress(std::init, rule: "double_destroy")]]
  nu_wipe(&u); // OK: suppressed, and no destroy_uninit in its place
}

// A dependent source defers to instantiation, exactly like the sibling
// binding checks.
template <class T>
void template_destroy_dependent() {
  T u [[uninit]];
  nu_wipe(&u); // expected-error {{uninitialized storage is destroyed by a '[[now_uninit]]' function under profile 'std::init'}}
}
template void template_destroy_dependent<int>(); // expected-note {{in instantiation of function template specialization 'template_destroy_dependent<int>' requested here}}

// Ctor-body twins: a destroy of a never-assigned [[uninit]] member fires
// while an assigned one is clean.
struct DestroyInCtor {
  int m [[uninit]];
  DestroyInCtor() {
    nu_wipe(&m); // expected-error {{uninitialized storage is destroyed by a '[[now_uninit]]' function under profile 'std::init'}}
  }
  DestroyInCtor(int) {
    m = 1;
    nu_wipe(&m); // OK: assigned above
  }
};

// A decayed-array argument initializes the [[uninit]] array whole, exactly
// the storage the dedicated acceptance arm already binds (§6's
// uninitialized_fill(arr, ...) shape).
void test_now_init_array_decay_credit() {
  [[uninit]] int arr[8];
  now_init_fill(arr); // OK: marked target, uninitialized source
  ni_sink(arr);       // OK: the callee initialized the array whole
  int x = arr[0];     // OK: initialized
  (void)x;
}
void test_now_init_array_decay_reverse() {
  [[uninit]] int arr[8];
  now_init_fill(arr);
  now_init_fill(arr); // expected-error {{pointer marked '[[ref_to_uninit]]' must refer to uninitialized memory under profile 'std::init'}}
}
// An element credit initializes that element alone: a read of it is accepted, and an unmarked binding of the array or a read of another element is not
void test_now_init_array_element_no_credit() {
  [[uninit]] int arr[8];
  now_init_fill(&arr[0]);
  ni_sink(arr); // expected-error {{pointer to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}
  int v = arr[0];
  int w = arr[1]; // expected-error {{read of a subobject of an '[[uninit]]' object accesses uninitialized memory under profile 'std::init'}}
  (void)v; (void)w;
}
// A file-scope [[uninit]] array is not flow-tracked, so the call initializes nothing
void test_now_init_array_static_no_credit() {
  now_init_fill(g_uninit_arr);
  int *q = g_uninit_arr; // expected-error {{pointer to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}
  (void)q;
}
// A decayed-array [[now_uninit]] argument destroys the whole array again.
void test_now_uninit_array_decay_withdrawal() {
  [[uninit]] int arr[4];
  now_init_fill(arr);
  ni_sink(arr); // OK: initialized
  nu_wipe(arr);
  ni_sink(arr); // expected-error {{pointer to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}
}

// A destroy after a destroy on one path destroys twice on that path
void test_destroy_after_conditional_destroy(bool c) {
  int u [[uninit]];
  u = 5;
  if (c)
    nu_wipe(&u);
  nu_wipe(&u); // expected-error {{storage already destroyed is destroyed again by a '[[now_uninit]]' function under profile 'std::init'}}
}

void test_use_after_destroy_binding() {
  int u [[uninit]];
  now_init_fill(&u);
  nu_wipe(&u);
  int *q = &u; // expected-error {{pointer to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}
  int *r [[ref_to_uninit]] = &u; // OK: uninitialized again
  (void)q; (void)r;
}

// Destroying through the marked pointer makes its pointee uninitialized
// again, so a later read through it is the read-through violation again.
void test_destroy_pointee(int *p [[ref_to_uninit]]) {
  *p = 5;
  int x = *p; // OK: initialized
  nu_wipe(p);
  int y = *p; // expected-error {{read through a '[[ref_to_uninit]]' pointer or reference accesses uninitialized memory under profile 'std::init'}}
  (void)x; (void)y;
}

// A by-reference [[now_uninit]] parameter destroys its referent, a marked
// reference's referent included.
void test_destroy_by_reference() {
  int u [[uninit]];
  u = 5;
  nu_wipe_ref(u);
  int *q = &u; // expected-error {{pointer to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}
  (void)q;
}
void test_destroy_marked_reference(int &r [[ref_to_uninit]]) {
  r = 5;
  nu_wipe(&r);
  int x = r; // expected-error {{read through a '[[ref_to_uninit]]' pointer or reference accesses uninitialized memory under profile 'std::init'}}
  (void)x;
}

// A member is destroyed per object: destroying a1's member leaves a2's
// intact.
struct NuMember { int m [[uninit]]; };
void test_destroy_member_per_object() {
  NuMember a1, a2;
  a1.m = 5;
  a2.m = 5;
  nu_wipe(&a1.m);
  int *q1 = &a1.m; // expected-error {{pointer to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}
  int *q2 = &a2.m; // OK: a2's member is untouched
  (void)q1; (void)q2;
}

// A multi-parameter [[now_uninit]] function destroys every pointer
// argument's storage (the attribute's contract covers all of them).
void test_destroy_multi_param() {
  int u [[uninit]], v [[uninit]];
  u = 1;
  v = 2;
  nu_wipe2(&u, &v);
  int *q = &u; // expected-error {{pointer to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}
  int *r = &v; // expected-error {{pointer to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}
  (void)q; (void)r;
}

// A destroy in a never-executed context destroys nothing: an unevaluated
// operand is not in the body's CFG.
void test_destroy_never_executed() {
  int u [[uninit]];
  u = 5;
  using X = decltype(nu_wipe(&u));
  int *q = &u; // OK: the unevaluated destroy destroyed nothing
  (void)q;
}

// A suppressed destroy still destroys, exactly as a suppressed store still
// initializes: suppression gates the diagnostics, not the flow state.
void test_suppressed_destroy_withdraws() {
  int u [[uninit]];
  u = 5;
  // no-profiles-warning@+1 {{'profiles::suppress' attribute ignored}}
  [[profiles::suppress(std::init)]]
  nu_wipe(&u);
  int *q = &u; // expected-error {{pointer to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}
  (void)q;
}

// A destroy through a function pointer presents no ParmVarDecl, so it
// destroys nothing -- a known missed diagnostic (the same boundary as a
// [[now_init]] call through one).
void test_destroy_through_function_pointer() {
  int u [[uninit]];
  u = 5;
  void (*fp)(int *) = nu_wipe;
  fp(&u);
  int *q = &u; // OK: known gap -- the marker is invisible through the pointer
  (void)q;
}

// After a destroy on one path an unmarked binding is accepted, and a marked one is rejected: the other path keeps the constructed object
void test_conditional_destroy(bool c) {
  int u [[uninit]];
  now_init_fill(&u);
  if (c)
    nu_wipe(&u);
  int *q = &u;                   // OK: initialized on some path
  int *r [[ref_to_uninit]] = &u; // expected-error {{pointer marked '[[ref_to_uninit]]' must refer to uninitialized memory under profile 'std::init'}}
  (void)q; (void)r;
}

// A callee carrying both markers is a reinitializer: it destroys and then
// constructs its argument's storage, so the net post-call state is
// initialized (the destroy precedes the construct). Fresh never-stored
// storage is its canonical input -- destroy-then-construct legalizes it --
// so a reinitializer is exempt from destroy_uninit (the two calls below
// on fresh storage are the exemption's canaries).
[[now_init]] [[now_uninit]] void nu_reinit(int *p [[ref_to_uninit]]);
void test_reinit_nets_initialized() {
  int u [[uninit]];
  nu_reinit(&u);
  int *q = &u; // OK: net state is initialized
  nu_wipe(&u); // OK: destroying initialized storage
  (void)q;
}
void test_reinit_reverse_direction() {
  int u [[uninit]];
  nu_reinit(&u);
  int *r [[ref_to_uninit]] = &u; // expected-error {{pointer marked '[[ref_to_uninit]]' must refer to uninitialized memory under profile 'std::init'}}
  (void)r;
}

// A reinitializer called on *initialized* storage is exactly what a
// reinitializer exists for: the [[now_uninit]] half makes its parameter
// accept storage in any live state, so the marked parameter's
// requires-uninit direction must not reject it.
void test_reinit_on_initialized() {
  int u [[uninit]];
  u = 5;
  nu_reinit(&u); // OK
  int *q = &u;   // OK: net state is initialized
  (void)q;
}

// ...but its destroy half is as invalid on *destroyed* storage as anyone
// else's; construct_at (a plain [[now_init]] function) is the sanctioned
// recovery path.
void test_reinit_on_destroyed() {
  int u [[uninit]];
  u = 5;
  nu_wipe(&u);
  nu_reinit(&u); // expected-error {{storage already destroyed is destroyed again by a '[[now_uninit]]' function under profile 'std::init'}}
}

// The reinitializer exemption is call-wide: a dual-attributed callee's
// *unmarked* destroy-only pointer parameters -- whose storage the paper
// requires live -- are exempt from destroy_uninit too. A missed
// diagnostic, not a rule (ProfilesFrameworkInternals.rst,
// "Known Gaps (std::init)"); the marked parameter is what positively legalizes
// fresh storage.
[[now_init]] [[now_uninit]] void nu_reinit2(int *p [[ref_to_uninit]], int *q);
void test_reinit_exemption_is_call_wide() {
  int u [[uninit]], v [[uninit]];
  nu_reinit2(&u, &v); // OK: &v (never stored, unmarked parameter) is exempt
}

// A destroy inside a member function template or a generic lambda is judged
// on each instantiation's own CFG, after that body's own store; a comma-
// wrapped argument names the same storage.
[[now_uninit]] void nu_wipe_n(int *p, unsigned n);
struct DestroyInTemplateBody {
  int m [[uninit]];
  template <class T> void f() {
    m = 1;
    nu_wipe_n(&m, sizeof(T)); // OK
  }
  void g() {
    auto l = [this](auto x) {
      m = 1;
      nu_wipe_n(&m, sizeof(x)); // OK
    };
    l(0);
    l(0L);
  }
  template <class T> void h() {
    m = 1;
    nu_wipe_n(((void)0, &m), sizeof(T)); // OK
  }
};
void test_destroy_in_template_bodies() {
  DestroyInTemplateBody s;
  s.f<int>();
  s.f<long>();
  s.g();
  s.h<int>();
}

// Handing out a mutable alias of the marked pointer (T**, T*&, or a
// by-reference capture) gives it an anonymous referent of unknown state:
// the holder may have reseated the pointer, so a later destroy is neither a
// double destroy nor a destroy of uninitialized storage (a direct reseat
// keeps destroy_uninit, test_reseat_clears_destroyed).
void test_escape_retires_destroyed_by_pointer(int *p [[ref_to_uninit]]) {
  *p = 1;
  nu_wipe(p);
  alias_by_ptr(&p);
  nu_wipe(p); // OK
}
void test_escape_retires_destroyed_by_reference(int *p [[ref_to_uninit]]) {
  *p = 1;
  nu_wipe(p);
  alias_by_ref(p);
  nu_wipe(p); // OK
}
void test_escape_retires_destroyed_by_capture(int *p [[ref_to_uninit]]) {
  *p = 1;
  nu_wipe(p);
  auto l = [&p] { alias_by_ptr(&p); };
  l();
  nu_wipe(p); // OK
}

// The reverse direction applies through the assignment funnel too: a marked
// pointer whose pointee is initialized refers to initialized memory, so
// assigning it to
// another marked pointer is the requires-uninit error -- while an unmarked
// target now accepts it (paper §4.3: "p no longer refers to uninitialized
// memory").
void test_assign_credited_to_marked(int *p [[ref_to_uninit]],
                                    int *q [[ref_to_uninit]]) {
  *p = 5;
  q = p; // expected-error {{pointer marked '[[ref_to_uninit]]' must refer to uninitialized memory under profile 'std::init'}}
}
void test_credited_to_unmarked(int *p [[ref_to_uninit]]) {
  *p = 5;
  int *s = p; // OK: the pointee is initialized
  (void)s;
}

// A store through a marked *reference* initializes its referent; a reference
// cannot be reseated, so the referent stays initialized.
void test_marked_ref_store_credit(int &r [[ref_to_uninit]]) {
  r = 5;
  int x = r; // OK: the store initialized the referent
  (void)x;
}

// ...and the reference gets the reverse direction too: after the store its
// referent is initialized, so a marked reference can no longer bind to it.
void test_marked_ref_reverse_direction(int &r [[ref_to_uninit]]) {
  r = 5;
  int &r3 [[ref_to_uninit]] = r; // expected-error {{reference marked '[[ref_to_uninit]]' must refer to uninitialized memory under profile 'std::init'}}
  (void)r3;
}

void test_marked_ref_read_before_store(int &r [[ref_to_uninit]]) {
  int x = r; // expected-error {{read through a '[[ref_to_uninit]]' pointer or reference accesses uninitialized memory under profile 'std::init'}}
  r = 5;
  (void)x;
}

// A marked binding is forced only when the storage is initialized on every
// path reaching it: a store under an if, a loop, a switch, &&/||/?:, or
// inside a lambda body may not have executed on the path reaching the
// binding, so a marked binding after it stays legal -- rejecting it would be
// a false positive on the untaken path. An unmarked binding is accepted when
// the storage is initialized on some path: the same conditional store still
// accepts it.
void test_conditional_store_if(bool c) {
  int u [[uninit]];
  if (c)
    u = 5;
  int *q = &u;                   // OK: initialized on some path
  int *r [[ref_to_uninit]] = &u; // OK: the store may not have run
  (void)r; (void)q;
}
void test_conditional_store_else(bool c) {
  int u [[uninit]];
  if (c)
    ;
  else
    u = 5;
  int *r [[ref_to_uninit]] = &u; // OK
  (void)r;
}
void test_conditional_store_while(bool c) {
  int u [[uninit]];
  while (c)
    u = 5;
  int *r [[ref_to_uninit]] = &u; // OK
  (void)r;
}
void test_conditional_store_for(int n) {
  int u [[uninit]];
  for (int i = 0; i < n; ++i)
    u = 5;
  int *r [[ref_to_uninit]] = &u; // OK
  (void)r;
}
// A do-body store always runs, so the marked binding after it is rejected.
void test_conditional_store_do(bool c) {
  int u [[uninit]];
  do
    u = 5;
  while (c);
  int *r [[ref_to_uninit]] = &u; // expected-error {{pointer marked '[[ref_to_uninit]]' must refer to uninitialized memory under profile 'std::init'}}
  (void)r;
}
void test_conditional_store_switch(int n) {
  int u [[uninit]];
  switch (n) {
  case 0:
    u = 5;
    break;
  default:
    break;
  }
  int *r [[ref_to_uninit]] = &u; // OK
  (void)r;
}
// A store in a try block runs on every path when nothing before it can
// throw; a store in a handler runs on the throwing path only.
void test_conditional_store_try() {
  int u [[uninit]];
  try {
    u = 5;
  } catch (...) {
  }
  int *r [[ref_to_uninit]] = &u; // expected-error {{pointer marked '[[ref_to_uninit]]' must refer to uninitialized memory under profile 'std::init'}}
  (void)r;
}
void test_conditional_store_catch() {
  int u [[uninit]];
  try {
  } catch (...) {
    u = 5;
  }
  int *r [[ref_to_uninit]] = &u; // OK
  (void)r;
}
void test_conditional_store_logical_and(bool c) {
  int u [[uninit]];
  (void)(c && (u = 5));
  int *r [[ref_to_uninit]] = &u; // OK: the RHS of && is conditional
  (void)r;
}
void test_conditional_store_logical_or(bool c) {
  int u [[uninit]];
  (void)(c || (u = 5));
  int *r [[ref_to_uninit]] = &u; // OK: the RHS of || is conditional
  (void)r;
}
void test_conditional_store_ternary(bool c) {
  int u [[uninit]];
  int v [[uninit]];
  (void)(c ? (u = 5) : 0);
  (void)(c ? 0 : (v = 5));
  int *ru [[ref_to_uninit]] = &u; // OK: the ?-arm is conditional
  int *rv [[ref_to_uninit]] = &v; // OK: the :-arm is conditional
  (void)ru; (void)rv;
}
void test_conditional_store_gnu_ternary(int c) {
  int u [[uninit]];
  (void)(c ?: (u = 5));
  int *q = &u;                   // OK: initialized on some path
  int *r [[ref_to_uninit]] = &u; // OK: the :-arm is conditional
  (void)r; (void)q;
}
// A lambda body is a separate function that may never run: its store
// initializes nothing for the enclosing body, and the by-reference capture
// of the still-uninitialized variable is rejected.
void test_lambda_body_store_conditional() {
  int u [[uninit]];
  auto f = [&] { u = 5; }; // expected-error {{capturing 'u' by reference binds a reference to uninitialized memory under profile 'std::init'}}
  (void)f;
  int *r [[ref_to_uninit]] = &u; // OK: the lambda may never run
  (void)r;
}
// A block body is a lambda body's twin: a separate function that may never
// run, so its store initializes nothing for the enclosing body.
void test_block_body_store_conditional(bool c) {
  __block int u [[uninit]];
  void (^b)() = ^{ u = 5; };
  if (c)
    b();
  int *r [[ref_to_uninit]] = &u; // OK: the block may never run
  int *q = &u;                   // expected-error {{pointer to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}
  (void)r; (void)q;
}
// A destroy inside a block body is likewise merely possible: it revokes
// the firing strength only and records no destroyed state.
void test_block_body_destroy_conditional(bool c) {
  __block int u [[uninit]];
  u = 5;
  void (^b)() = ^{ nu_wipe(&u); };
  if (c)
    b();
  int *q = &u; // OK: initialized; the block body's destroy is its own function's
  nu_wipe(&u); // OK: no destroyed state was recorded by the block's destroy
  (void)q;
}
// A store in a plain nested { } block runs on every path, so the marked
// binding is rejected.
void test_plain_block_store_still_fires() {
  int u [[uninit]];
  {
    u = 5;
  }
  int *r [[ref_to_uninit]] = &u; // expected-error {{pointer marked '[[ref_to_uninit]]' must refer to uninitialized memory under profile 'std::init'}}
  (void)r;
}
// A store and a marked binding both at the top level of one lambda body: the
// body is analyzed as its own function, so the store is on every path and
// the marked binding is rejected.
void test_lambda_toplevel_store_still_fires() {
  auto f = [] {
    int u [[uninit]];
    u = 5;
    int *r [[ref_to_uninit]] = &u; // expected-error {{pointer marked '[[ref_to_uninit]]' must refer to uninitialized memory under profile 'std::init'}}
    (void)r;
  };
  f();
}
// A store in a control-statement *condition* runs on every path: the marked
// binding after it is rejected.
void test_store_in_condition_suppresses_only(bool c) {
  int u [[uninit]];
  if ((u = 5))
    ;
  int *q = &u;                   // OK: initialized
  int *r [[ref_to_uninit]] = &u; // expected-error {{pointer marked '[[ref_to_uninit]]' must refer to uninitialized memory under profile 'std::init'}}
  (void)r; (void)q;
}
// A goto can skip a later store, which is then initialized on some path
// only: the marked binding is not forced and the unmarked one is accepted...
void test_store_after_goto(bool c) {
  int u [[uninit]];
  if (c)
    goto skip;
  u = 5;
skip:;
  int *q = &u;                   // OK: initialized on some path
  int *r [[ref_to_uninit]] = &u; // OK: the goto path skips the store
  (void)r; (void)q;
}
// ...while a store *before* the goto is on every path that reaches the
// binding, so the marked binding is rejected.
void test_store_before_goto(bool c) {
  int u [[uninit]];
  u = 5;
  if (c)
    goto skip;
skip:;
  int *r [[ref_to_uninit]] = &u; // expected-error {{pointer marked '[[ref_to_uninit]]' must refer to uninitialized memory under profile 'std::init'}}
  (void)r;
}
// A destroy after a destroy a goto may skip destroys twice on the other path
void test_destroy_after_goto(bool c) {
  int u [[uninit]];
  u = 5;
  if (c)
    goto skip;
  nu_wipe(&u);
skip:;
  nu_wipe(&u); // expected-error {{storage already destroyed is destroyed again by a '[[now_uninit]]' function under profile 'std::init'}}
}
// A switch cannot skip a later store: the store is on every path and the
// marked binding is rejected.
void test_store_after_switch(int n) {
  int u [[uninit]];
  switch (n) {
  default:
    break;
  }
  u = 5;
  int *r [[ref_to_uninit]] = &u; // expected-error {{pointer marked '[[ref_to_uninit]]' must refer to uninitialized memory under profile 'std::init'}}
  (void)r;
}
// A store in the taken branch of an if constexpr, in a for init-statement,
// or before a label a later goto jumps back to is on every path reaching the
// binding, so the marked binding is rejected.
void test_store_in_if_constexpr_fires() {
  int u [[uninit]];
  if constexpr (true) {
    u = 5;
  }
  int *r [[ref_to_uninit]] = &u; // expected-error {{pointer marked '[[ref_to_uninit]]' must refer to uninitialized memory under profile 'std::init'}}
  (void)r;
}
void test_store_in_for_init_fires(bool c) {
  int u [[uninit]];
  for (u = 5; c; c = false) {
  }
  int *r [[ref_to_uninit]] = &u; // expected-error {{pointer marked '[[ref_to_uninit]]' must refer to uninitialized memory under profile 'std::init'}}
  (void)r;
}
void test_store_before_backward_goto_fires(bool c) {
  int u [[uninit]];
again:
  u = 5;
  int *r [[ref_to_uninit]] = &u; // expected-error {{pointer marked '[[ref_to_uninit]]' must refer to uninitialized memory under profile 'std::init'}}
  (void)r;
  if (c)
    goto again;
}
// A store in an operand that is never evaluated -- __builtin_constant_p's, an
// assumption's -- is not in the body's CFG and initializes nothing.
void test_store_in_never_evaluated_operand() {
  int u [[uninit]];
  (void)__builtin_constant_p(u = 5);
  int *r [[ref_to_uninit]] = &u; // OK: the operand never runs
  int v [[uninit]];
  [[assume((v = 5))]]; // expected-warning {{assumption is ignored because it contains (potential) side-effects}} \
                       // no-profiles-warning {{assumption is ignored because it contains (potential) side-effects}}
  int *s [[ref_to_uninit]] = &v; // OK: the operand never runs
  (void)r; (void)s;
}
// The parse-time funnel and the CFG pass split bindings by whether a leaf
// names flow-tracked storage: a local's address is judged by flow, a
// global's by its form alone, in the same body; a conditional mixing the two
// combines both answers (P4222R2 §4.9).
void test_tracked_and_untracked_sources(bool c) {
  int u [[uninit]];
  u = 5;
  int *r1 [[ref_to_uninit]] = c ? &u : &g_uninit; // expected-error {{pointer marked '[[ref_to_uninit]]' must refer to uninitialized memory under profile 'std::init'}}
  int *r2 [[ref_to_uninit]] = &u;       // expected-error {{pointer marked '[[ref_to_uninit]]' must refer to uninitialized memory under profile 'std::init'}}
  int *r3 [[ref_to_uninit]] = &g_init;  // expected-error {{pointer marked '[[ref_to_uninit]]' must refer to uninitialized memory under profile 'std::init'}}
  int *r4 [[ref_to_uninit]] = &g_uninit; // OK
  (void)r1; (void)r2; (void)r3; (void)r4;
}

// A conditional or comma below an indirection names each arm's referent
void test_nested_conditional_read(int *p [[ref_to_uninit]],
                                  int *q [[ref_to_uninit]], bool c) {
  *p = 1;
  int a = *(c ? p : p);      // OK
  int b = *((void)0, p);     // OK
  int &r = *(c ? p : p);     // OK
  int d = *(c ? p : q);      // expected-error {{read through a '[[ref_to_uninit]]' pointer or reference accesses uninitialized memory under profile 'std::init'}}
  int e = *(c ? p : &g_init); // OK
  *q = 1;
  int f = *(c ? p : q);      // OK
  (void)a; (void)b; (void)r; (void)d; (void)e; (void)f;
}

// A nested conditional with an untracked arm combines the arm's form state
void test_nested_conditional_untracked_arm(int *p [[ref_to_uninit]], bool c) {
  int x = *(c ? p : &g_init); // expected-error {{read through a '[[ref_to_uninit]]' pointer or reference accesses uninitialized memory under profile 'std::init'}}
  (void)x;
}

// A conditional below an address-of names each arm's storage
void test_nested_conditional_address(bool c) {
  int u [[uninit]], v [[uninit]];
  int *m [[ref_to_uninit]] = &(c ? u : v); // OK
  u = 1;
  int *q = &(c ? u : u);                   // OK
  int *w [[ref_to_uninit]] = &(c ? u : v); // expected-error {{pointer marked '[[ref_to_uninit]]' must refer to uninitialized memory under profile 'std::init'}}
  int &r = ((void)0, u);                   // OK
  (void)m; (void)q; (void)w; (void)r;
}

// A conditional below a member access names each arm's member
void test_nested_conditional_member(bool c) {
  MemberCredit a, b;
  a.m = 1;
  int *q = &(c ? a : a).m; // OK
  int *r = &(c ? a : b).m; // expected-error {{pointer to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}
  (void)q; (void)r;
}

// A store through a nested conditional writes the one storage its arms name
void test_nested_conditional_store(int *p [[ref_to_uninit]],
                                   int *q [[ref_to_uninit]], bool c) {
  *(c ? p : p) = 1;
  int *m [[ref_to_uninit]] = p; // expected-error {{pointer marked '[[ref_to_uninit]]' must refer to uninitialized memory under profile 'std::init'}}
  *(c ? p : q) = 2;
  int *n [[ref_to_uninit]] = q; // OK: q's referent is stored on some path
  (void)m; (void)n;
}

namespace std {
template <class T> struct remove_reference { using type = T; };
template <class T> struct remove_reference<T &> { using type = T; };
template <class T> struct remove_reference<T &&> { using type = T; };
template <class T> typename remove_reference<T>::type &&move(T &&t) noexcept;
template <class T> T &&forward(typename remove_reference<T>::type &t) noexcept;
template <class T> const T &as_const(T &t) noexcept;
template <class T> T *addressof(T &r) noexcept;
} // namespace std

// A read through an identity call of a marked pointer reads its referent
int test_identity_read(int *p [[ref_to_uninit]], int &r [[ref_to_uninit]]) {
  int a = *std::move(p);              // expected-error {{read through a '[[ref_to_uninit]]' pointer or reference accesses uninitialized memory under profile 'std::init'}}
  int b = *std::forward<int *&>(p);   // expected-error {{read through a '[[ref_to_uninit]]' pointer or reference accesses uninitialized memory under profile 'std::init'}}
  int d = std::as_const(r);           // expected-error {{read through a '[[ref_to_uninit]]' pointer or reference accesses uninitialized memory under profile 'std::init'}}
  *p = 1;
  r = 1;
  int e = *std::move(p) + std::move(r); // OK
  return a + b + d + e;
}

// An identity call's result binds what its argument binds
void test_identity_binding(int *p [[ref_to_uninit]]) {
  int *q = std::move(p);                    // expected-error {{pointer to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}
  int *m [[ref_to_uninit]] = std::move(p);  // OK
  int *n [[ref_to_uninit]] = std::move(std::move(p)); // OK
  int *const &rp = std::move(p);            // expected-error {{reference to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}
  *p = 1;
  int *w = std::move(p);                    // OK
  (void)q; (void)m; (void)n; (void)rp; (void)w;
}

// An identity call is not a mutable alias of its argument
void test_identity_no_alias(int *p [[ref_to_uninit]]) {
  (void)std::forward<int *&>(p);
  int *q = p; // expected-error {{pointer to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}
  (void)q;
}

// An identity call's lvalue result reseats the pointer it names
int test_identity_reseat(int *p [[ref_to_uninit]], int *q [[ref_to_uninit]]) {
  *p = 1;
  std::forward<int *&>(p) = q;
  int *w = p; // expected-error {{pointer to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}
  *q = 1;
  (void)w;
  return *p; // OK: p refers to q's referent
}

// std::addressof binds like the address-of operator
void test_addressof_binding() {
  int u [[uninit]];
  int *m [[ref_to_uninit]] = std::addressof(u); // OK
  int *q = std::addressof(u);                   // expected-error {{pointer to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}
  int *b = __builtin_addressof(u);              // expected-error {{pointer to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}
  take_uninit_ptr(std::addressof(u));           // OK
  u = 1;
  int *w = std::addressof(u);                   // OK
  (void)m; (void)q; (void)b; (void)w;
}

// An indirection through an address-of step reads the object itself
int test_addressof_read(int *p [[ref_to_uninit]]) {
  int x = *std::addressof(*p); // expected-error {{read through a '[[ref_to_uninit]]' pointer or reference accesses uninitialized memory under profile 'std::init'}}
  *p = 1;
  int y = *std::addressof(*p); // OK
  int z = *&*p;                // OK
  return x + y + z;
}

// A statement expression binds its result, a pointer compound literal its initializer
void test_stmt_expr_and_compound_literal() {
  int u [[uninit]];
  int *a = ({ &u; });                         // expected-error {{pointer to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}
  int *b = (int *){&u};                       // expected-error {{pointer to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}
  int *m [[ref_to_uninit]] = ({ &u; });       // OK
  take_uninit_ptr((int *){&u});               // OK
  int *n [[ref_to_uninit]] = ({ &g_init; });  // expected-error {{pointer marked '[[ref_to_uninit]]' must refer to uninitialized memory under profile 'std::init'}}
  u = 1;
  int *c = ({ &u; });                         // OK
  (void)a; (void)b; (void)m; (void)n; (void)c;
}

// An array copy reads each element of its source
void test_array_copy_reads() {
  int arr [[uninit]] [2];
  auto l = [arr] { return arr[0]; }; // expected-error {{read of a subobject of an '[[uninit]]' object accesses uninitialized memory under profile 'std::init'}}
  auto [e0, e1] = arr;               // expected-error {{read of a subobject of an '[[uninit]]' object accesses uninitialized memory under profile 'std::init'}}
  int ok [[uninit]] [2];
  now_init_fill(ok);
  auto m = [ok] { return ok[0]; };   // OK
  (void)l; (void)e0; (void)e1; (void)m;
}

// A lambda body's array copy names the enclosing array
void test_lambda_array_copy() {
  int arr [[uninit]] [2];
  now_init_fill(arr);
  auto l = [&] { auto [x, y] = arr; return x + y; }; // OK
  (void)l;
}

struct PropHolder {
  int v;
  int get() const;
  void put(int x);
  __declspec(property(get = get, put = put)) int prop;
};
struct PtrPropHolder {
  void put(int *x);
  __declspec(property(put = put)) int *pq;
};

// A property access calls its accessor on the object
void test_declspec_property(PropHolder *p [[ref_to_uninit]],
                            PtrPropHolder &t) {
  p->prop = 1;       // expected-error {{calling member function 'put' binds its implicit object parameter to uninitialized memory under profile 'std::init'}}
  PropHolder s [[uninit]];
  int x = s.prop;    // expected-error {{calling member function 'get' binds its implicit object parameter to uninitialized memory under profile 'std::init'}}
  int u [[uninit]];
  t.pq = &u;         // expected-error {{pointer to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}
  (void)x;
}
// A flow-tracked binding inside a function template is judged on each
// instantiation's own CFG, with the instantiation note; a never-instantiated
// template's is not diagnosed.
template <class T>
void template_var_binding_after_store() {
  int u [[uninit]];
  u = 5;
  int *r [[ref_to_uninit]] = &u; // expected-error {{pointer marked '[[ref_to_uninit]]' must refer to uninitialized memory under profile 'std::init'}}
  (void)r;
}
template void template_var_binding_after_store<int>(); // expected-note {{in instantiation of function template specialization 'template_var_binding_after_store<int>' requested here}}
template <class T>
void template_var_binding_never_instantiated() {
  int u [[uninit]];
  u = 5;
  int *r [[ref_to_uninit]] = &u; // not diagnosed: never instantiated
  (void)r;
}

// A store-then-read of flow-tracked storage inside a template is judged on
// the instantiation's own CFG, where the store precedes the read.
template <typename T>
void template_store_then_read(int *p [[ref_to_uninit]]) {
  *p = 5;
  int x = *p; // OK: judged at instantiation
  (void)x;
}
template void template_store_then_read<int>(int *);

// A store in a discarded if-constexpr branch is not instantiated, so that
// instantiation's CFG has no store before the read.
template <bool B>
void template_discarded_store(int *p [[ref_to_uninit]]) {
  if constexpr (B)
    *p = 5;
  int x = *p; // expected-error {{read through a '[[ref_to_uninit]]' pointer or reference accesses uninitialized memory under profile 'std::init'}}
  (void)x;
}
template void template_discarded_store<true>(int *);  // OK: store instantiated
template void template_discarded_store<false>(int *); // expected-note {{in instantiation of function template specialization 'template_discarded_store<false>' requested here}}

// A store with a *type-dependent RHS* is an ordinary store in the
// instantiation's CFG, where it precedes the read; the pattern is never
// analyzed, so nothing fires.
template <typename T>
void template_dependent_rhs_store(int *p [[ref_to_uninit]], T t) {
  *p = t;
  int x = *p; // OK: judged at instantiation
  (void)x;
}
template void template_dependent_rhs_store<int>(int *, int);

// std::init / ref_to_uninit (paper §5): a pointer/reference member given a
// *written* constructor member-initializer is checked with the enclosing
// constructor as the Decl, so a class-template pattern defers and fires once at
// instantiation, mirroring ctor_uninit_member. Both the parenthesized and the
// braced member-initializer forms reach the same recognizer.
struct CtorMemberPtrBad {
  int *p1;
  int *p2 [[ref_to_uninit]];
  CtorMemberPtrBad() : p1(&g_uninit), p2(&g_init) {}
  // expected-error@-1 {{pointer to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}
  // expected-error@-2 {{pointer marked '[[ref_to_uninit]]' must refer to uninitialized memory under profile 'std::init'}}
};

struct CtorMemberPtrOK {
  int *p;
  int *q [[ref_to_uninit]];
  CtorMemberPtrOK() : p(&g_init), q(&g_uninit) {} // OK
};

struct CtorMemberRefBad {
  int &r;
  int &s [[ref_to_uninit]];
  CtorMemberRefBad() : r(g_uninit), s(g_init) {}
  // expected-error@-1 {{reference to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}
  // expected-error@-2 {{reference marked '[[ref_to_uninit]]' must refer to uninitialized memory under profile 'std::init'}}
};

struct CtorMemberRefOK {
  int &r;
  int &s [[ref_to_uninit]];
  CtorMemberRefOK() : r(g_init), s(g_uninit) {} // OK
};

// A member of an anonymous struct/union reaches the member-initializer site as
// an IndirectFieldDecl; the [[ref_to_uninit]] marking lives on the underlying
// field and is read from there.
struct CtorAnonStructMarkedOK {
  struct {
    int *p [[ref_to_uninit]];
  };
  CtorAnonStructMarkedOK() : p(&g_uninit) {} // OK: marked target, uninit source
};

struct CtorAnonStructMarkedBad {
  struct {
    int *p [[ref_to_uninit]];
  };
  CtorAnonStructMarkedBad() : p(&g_init) {} // expected-error {{pointer marked '[[ref_to_uninit]]' must refer to uninitialized memory under profile 'std::init'}}
};

struct CtorAnonStructUnmarkedBad {
  struct {
    int *p;
  };
  CtorAnonStructUnmarkedBad() : p(&g_uninit) {} // expected-error {{pointer to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}
};

struct CtorAnonUnionMarkedOK {
  union {
    int *p [[ref_to_uninit]];
    long *q;
  };
  CtorAnonUnionMarkedOK() : p(&g_uninit) {} // OK: marked target, uninit source
};

// A braced member-initializer is looked through to its single element, exactly
// like the variable-init site.
struct CtorBracedPtr {
  int *p;
  CtorBracedPtr() : p{&g_uninit} {} // expected-error {{pointer to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}
};

struct CtorBracedRef {
  int &r;
  CtorBracedRef() : r{g_uninit} {} // expected-error {{reference to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}
};

// An out-of-line constructor definition is checked where it is defined; the
// enclosing constructor is still the CurContext there.
struct CtorOutOfLine {
  int *p;
  CtorOutOfLine();
};
CtorOutOfLine::CtorOutOfLine() : p(&g_uninit) {} // expected-error {{pointer to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}

// Cast and call sources reach the recognizer at the member-init site too: a
// cast of a [[ref_to_uninit]]-returning call propagates the marking.
struct CtorCastSource {
  int *p;
  CtorCastSource() : p((int *)alloc_void()) {} // expected-error {{pointer to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}
};

struct CtorSuppressWhole {
  int *p;
  // no-profiles-warning@+1 {{'profiles::suppress' attribute ignored}}
  [[profiles::suppress(std::init)]] CtorSuppressWhole() : p(&g_uninit) {} // OK: suppressed
};

struct CtorSuppressRule {
  int *p;
  // no-profiles-warning@+1 {{'profiles::suppress' attribute ignored}}
  [[profiles::suppress(std::init, rule: "ref_to_uninit")]] CtorSuppressRule() : p(&g_uninit) {} // OK: suppressed
};

template <typename T>
struct CtorTmpl {
  int *p;
  CtorTmpl() : p(&g_uninit) {} // expected-error {{pointer to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}
};
template struct CtorTmpl<int>; // expected-note {{in instantiation of member function 'CtorTmpl<int>::CtorTmpl' requested here}}

// A never-instantiated class template stays silent: the deferred check never
// runs on the pattern.
template <typename T>
struct CtorTmplNever {
  int *p;
  CtorTmplNever() : p(&g_uninit) {}
};

// A written pointer member-initializer that binds to uninitialized memory
// yields exactly one ref_to_uninit error; the member is written, so
// ctor_uninit_member does not also fire.
struct NoDoubleFire {
  int *p;
  NoDoubleFire() : p(&g_uninit) {} // expected-error {{pointer to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}
};

// A pointer member left uninitialized is not a ref_to_uninit binding (there is
// no written initializer) and yields only the ctor_uninit_member error.
struct UninitMemberOnly {
  int *p; // expected-note {{member 'p' declared here}}
  UninitMemberOnly() {} // expected-error {{constructor does not initialize member 'p' under profile 'std::init'}}
};

// std::init / ref_to_uninit (paper §5): a pointer/reference field initialized
// by an enclosing aggregate's init list is checked Decl-less, scoped to the
// field subobject, so the enclosing variable/argument/return is left to its own
// site (the variable site is not a pointer/reference here) and there is no
// double diagnostic.
struct AggPtr { int *p; };
struct AggPtrMarked { int *p [[ref_to_uninit]]; };
struct AggRef { int &r; };
struct AggRefMarked { int &r [[ref_to_uninit]]; };

void test_aggregate_pointer() {
  AggPtr a1{&g_uninit};       // expected-error {{pointer to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}
  AggPtr a2{&g_init};          // OK
  AggPtr a3 = {&g_uninit};     // expected-error {{pointer to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}
  AggPtrMarked m1{&g_init};    // expected-error {{pointer marked '[[ref_to_uninit]]' must refer to uninitialized memory under profile 'std::init'}}
  AggPtrMarked m2{&g_uninit};  // OK
  (void)a1; (void)a2; (void)a3; (void)m1; (void)m2;
}

void test_aggregate_reference() {
  AggRef a1{g_uninit};         // expected-error {{reference to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}
  AggRef a2{g_init};            // OK
  AggRefMarked m1{g_init};      // expected-error {{reference marked '[[ref_to_uninit]]' must refer to uninitialized memory under profile 'std::init'}}
  AggRefMarked m2{g_uninit};    // OK
  (void)a1; (void)a2; (void)m1; (void)m2;
}

void test_aggregate_designated() {
  AggPtr a{.p = &g_uninit}; // expected-error {{pointer to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}
  AggPtr b{.p = &g_init};    // OK
  (void)a; (void)b;
}

struct AggNested { AggPtr inner; };

void test_aggregate_nested() {
  AggNested a{{&g_uninit}}; // expected-error {{pointer to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}
  AggNested b{{&g_init}};    // OK
  (void)a; (void)b;
}

// A pointer *element* of an array is a binding position with no declaration to
// carry the marker (like a variadic argument), so it is checked as an unmarked
// target and paper §4.3's rules apply per pointer element. The enclosing array
// variable's own site no-ops (an array is not a pointer/reference), so each
// violating element fires exactly once.
void test_array_element_pointer() {
  int *a1[2] = {&g_uninit, &g_init}; // expected-error {{pointer to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}
  int *a2[2] = {&g_init, &g_init};   // OK
  int *base [[ref_to_uninit]] = &g_uninit;
  int *a3[1] = {base};        // expected-error {{pointer to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}
  int *a4[1] = {allocate(3)}; // expected-error {{pointer to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}
  // Null sources stay accepted: {} value-initializes the elements to null and
  // nullptr is a null source, consistent with an unmarked target (paper §4.3).
  int *a5[2] = {};                 // OK
  int *a6[2] = {nullptr, &g_init}; // OK
  (void)a1; (void)a2; (void)base; (void)a3; (void)a4; (void)a5; (void)a6;
}

// Flow state applies to element sources like any other binding: after the
// whole-entity store, &u refers to initialized memory.
void test_array_element_store_credit() {
  int u [[uninit]];
  u = 5;
  int *a[1] = {&u}; // OK: initialized by the store above
  (void)a;
}

// Composition with nested aggregates: an array-of-struct element recurses back
// into the member gate (the field's own marker governs), and a struct's array
// member reaches the element gate.
struct WithPtrArray { int *a[2]; };

void test_array_element_nested() {
  AggPtr arr1[1] = {{&g_uninit}};        // expected-error {{pointer to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}
  AggPtrMarked arr2[1] = {{&g_uninit}};  // OK: the field carries the marker
  AggPtrMarked arr3[1] = {{&g_init}};    // expected-error {{pointer marked '[[ref_to_uninit]]' must refer to uninitialized memory under profile 'std::init'}}
  WithPtrArray w = {{&g_uninit, &g_init}}; // expected-error {{pointer to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}
  (void)arr1; (void)arr2; (void)arr3; (void)w;
}

// A designated array element (a C99 extension in C++) is the same element
// binding.
void test_array_element_designated() {
  // expected-warning@+2 {{array designators are a C99 extension}} no-profiles-warning@+2 {{array designators are a C99 extension}}
  // expected-error@+1 {{pointer to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}
  int *d[3] = {[1] = &g_uninit};
  (void)d;
}

// A dependent element source defers on the pattern and is rebuilt at
// instantiation, where the Decl-less check fires per specialization (like
// template_throw_bad).
template <typename T>
void template_array_element_bad() {
  T *a[1] = {(T *)&g_uninit}; // expected-error {{pointer to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}
  (void)a;
}
template void template_array_element_bad<int>(); // expected-note {{in instantiation of function template specialization 'template_array_element_bad<int>' requested here}}

// An aggregate temporary built from an init list is checked the same way
// wherever it appears -- as a call argument, a return value, or a new-expression
// initializer. The enclosing pointer (the parameter, the return type, the
// new-expression result) is not a pointer/reference to the field's storage, so
// only the field binding is diagnosed.
void take_agg_ptr(AggPtr a);
AggPtr make_agg_bad() { return {&g_uninit}; } // expected-error {{pointer to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}
AggPtr make_agg_ok() { return {&g_init}; }     // OK

void test_aggregate_temporary() {
  take_agg_ptr(AggPtr{&g_uninit});   // expected-error {{pointer to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}
  take_agg_ptr(AggPtr{&g_init});      // OK
  AggPtr *h = new AggPtr{&g_uninit}; // expected-error {{pointer to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}
  delete h;
}

void test_aggregate_suppress() {
  // no-profiles-warning@+1 {{'profiles::suppress' attribute ignored}}
  [[profiles::suppress(std::init)]] AggPtr a{&g_uninit};                        // OK: whole-profile suppress
  // no-profiles-warning@+1 {{'profiles::suppress' attribute ignored}}
  [[profiles::suppress(std::init, rule: "ref_to_uninit")]] AggPtr b{&g_uninit}; // OK: rule-targeted suppress
  (void)a; (void)b;
}

// Aggregate field init inside a template body is non-dependent here, so it
// fires at definition time and repeats when the local variable's
// initialization is rebuilt at instantiation; a never-instantiated template
// diagnoses at definition, once.
template <typename T>
void template_aggregate_bad() {
  AggPtr a{&g_uninit}; // expected-error 2 {{pointer to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}
  (void)a;
}
template void template_aggregate_bad<int>(); // expected-note {{in instantiation of function template specialization 'template_aggregate_bad<int>' requested here}}

template <typename T>
void template_aggregate_never() {
  AggPtr a{&g_uninit}; // expected-error {{pointer to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}
  (void)a;
}

// A thrown pointer copy-initializes the exception object, which cannot carry
// [[ref_to_uninit]], so it must not point to uninitialized memory. A read
// like `throw *p` is the read-through check's territory instead.
void throw_ptr_ok() { throw &g_init; } // OK
void throw_ptr_bad() { throw &g_uninit; } // expected-error {{pointer to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}
void throw_marked_ptr_bad(int *p [[ref_to_uninit]]) { throw p; } // expected-error {{pointer to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}
void throw_ptr_suppressed() {
  // no-profiles-warning@+1 {{'profiles::suppress' attribute ignored}}
  [[profiles::suppress(std::init)]] { throw &g_uninit; } // OK: suppressed
}

// A dependent thrown operand defers on the pattern and is rebuilt at
// instantiation, where the check fires per specialization. A fully
// non-dependent throw fires at definition time instead (see
// template_allglobal_bad): TreeTransform reuses it unchanged, so deferring
// would lose the diagnostic.
template <typename T>
void template_throw_bad() {
  throw (T *)&g_uninit; // expected-error {{pointer to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}
}
template void template_throw_bad<int>(); // expected-note {{in instantiation of function template specialization 'template_throw_bad<int>' requested here}}

template <typename T>
void template_throw_nondependent_bad() {
  throw &g_uninit; // expected-error {{pointer to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}
}
template void template_throw_nondependent_bad<int>();

// C++20 parenthesized aggregate initialization performs the same per-field
// bindings as the braced form and is checked identically.
void test_aggregate_paren() {
  AggPtr a1(&g_uninit);      // expected-error {{pointer to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}
  AggPtr a2(&g_init);        // OK
  AggPtrMarked m1(&g_init);  // expected-error {{pointer marked '[[ref_to_uninit]]' must refer to uninitialized memory under profile 'std::init'}}
  AggPtrMarked m2(&g_uninit); // OK
  AggRef r1(g_uninit);       // expected-error {{reference to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}
  AggRefMarked r2(g_init);   // expected-error {{reference marked '[[ref_to_uninit]]' must refer to uninitialized memory under profile 'std::init'}}
  AggNested n1((AggPtr(&g_uninit))); // expected-error {{pointer to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}
  // no-profiles-warning@+1 {{'profiles::suppress' attribute ignored}}
  [[profiles::suppress(std::init)]] AggPtr s(&g_uninit); // OK: suppressed
  (void)a1; (void)a2; (void)m1; (void)m2; (void)r1; (void)r2; (void)n1; (void)s;
}

template <typename T>
void template_aggregate_paren_bad() {
  AggPtr a(&g_uninit); // expected-error 2 {{pointer to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}
  (void)a;
}
template void template_aggregate_paren_bad<int>(); // expected-note {{in instantiation of function template specialization 'template_aggregate_paren_bad<int>' requested here}}

// A parenthesized aggregate's array elements are the same unmarked element
// bindings as the braced form; the hook runs only in the build phase, so the
// verify pass adds no second diagnostic.
void test_array_element_paren() {
  int *pa[2](&g_uninit, &g_init); // expected-error {{pointer to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}
  int *pb[2](&g_init, nullptr);   // OK
  (void)pa; (void)pb;
}

// A plain pointer *variable* with a braced initializer is checked once at its
// own variable site (EK_Variable); the aggregate field hooks are scoped to a
// member subobject, so this fires exactly once with no new duplicate.
void test_variable_braced_once() {
  int *p{&g_uninit}; // expected-error {{pointer to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}
  (void)p;
}

// An array new-expression's pointer elements are the same unmarked element
// bindings, for constant and variable bounds alike. The scalar
// new-initializer check stays out of array news -- a lone initializer (a
// one-element braced list, peeled by the single-element pass-through, or a
// single C++20 paren argument) binds the first *element*, already checked by
// the element hooks -- so each violation fires exactly once. Scalar
// allocations keep their single variable-like check.
void test_array_new_element(int n) {
  (void)new int *[2]{&g_uninit, &g_init}; // expected-error {{pointer to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}
  (void)new int *[2]{&g_uninit};          // expected-error {{pointer to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}
  (void)new int *[1](&g_uninit);          // expected-error {{pointer to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}
  (void)new int *[n]{&g_uninit};          // expected-error {{pointer to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}
  (void)new int *[n](&g_uninit);          // expected-error {{pointer to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}
  (void)new int *[2]{};                   // OK: value-initialized null elements
  (void)new int *(&g_uninit);             // expected-error {{pointer to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}
  (void)new int *{&g_uninit};             // expected-error {{pointer to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}
}

// std::init / ref_to_uninit (paper §5): a source whose syntactic form the
// recognizer does not model -- pointer arithmetic, an integer-to-pointer cast,
// or a call through a function pointer -- is unknown, not initialized. A marked
// target binds from such a source without error (it cannot be proven
// initialized, so rejecting it would be a false positive); an unmarked target
// also binds without error (a documented missed diagnostic). Neither run
// diagnoses these.
void test_unknown_pointer_arithmetic() {
  int *base [[ref_to_uninit]] = &g_uninit;
  int *p1 [[ref_to_uninit]] = base + 1; // OK
  int *p2 = base + 1;                    // OK
  (void)p1; (void)p2;
}

void test_unknown_int_to_ptr(long n) {
  int *p1 [[ref_to_uninit]] = reinterpret_cast<int *>(n); // OK
  int *p2 = reinterpret_cast<int *>(n);                    // OK
  (void)p1; (void)p2;
}

void test_unknown_fnptr_call(int *(*fp)()) {
  int *p1 [[ref_to_uninit]] = fp(); // OK
  int *p2 = fp();                    // OK
  (void)p1; (void)p2;
}

// The unknown classification propagates through the pass-through forms.
void test_unknown_passthrough(bool c) {
  int *base [[ref_to_uninit]] = &g_uninit;
  int *p1 [[ref_to_uninit]] = c ? base + 1 : &g_init; // OK: an unknown arm keeps the whole unknown
  int *p2 [[ref_to_uninit]] = (h(), base + 1);        // OK
  int *p3 [[ref_to_uninit]] = {base + 1};             // OK
  (void)p1; (void)p2; (void)p3;
}

// The unknown classification reaches the assignment, call-argument, and return
// sites unchanged.
void test_unknown_assignment(long n) {
  int *base [[ref_to_uninit]] = &g_uninit;
  int *p [[ref_to_uninit]] = &g_uninit;
  p = base + 1;                   // OK
  p = reinterpret_cast<int *>(n); // OK
  int *q = &g_init;
  q = base + 1;                   // OK
  (void)p; (void)q;
}

void test_unknown_call_argument(long n) {
  int *base [[ref_to_uninit]] = &g_uninit;
  take_uninit_ptr(base + 1);                   // OK
  take_uninit_ptr(reinterpret_cast<int *>(n)); // OK
  take_ptr(base + 1);                          // OK
}

[[ref_to_uninit]] int *ret_unknown_marked() {
  int *base [[ref_to_uninit]] = &g_uninit;
  return base + 1; // OK
}
int *ret_unknown_unmarked() {
  int *base [[ref_to_uninit]] = &g_uninit;
  return base + 1; // OK
}

// Regression guard: the fix narrows only the unknown case. A marked target
// bound from an affirmatively initialized source is still rejected, and an
// unmarked target from an affirmatively uninitialized source is still rejected.
void test_unknown_regression_guard() {
  int *m1 [[ref_to_uninit]] = &g_init;    // expected-error {{pointer marked '[[ref_to_uninit]]' must refer to uninitialized memory under profile 'std::init'}}
  int *m2 [[ref_to_uninit]] = new int(5); // expected-error {{pointer marked '[[ref_to_uninit]]' must refer to uninitialized memory under profile 'std::init'}}
  int *u1 = &g_uninit;                    // expected-error {{pointer to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}
  (void)m1; (void)m2; (void)u1;
}

// A member call binds its implicit object parameter to the object argument
// (paper §7.2), and that parameter can never carry [[ref_to_uninit]], so a
// call on an object recognized as uninitialized storage is always the
// unmarked-direction violation. Every member-call flavor converts its object
// argument through the same funnel: dot and arrow calls, member operators,
// functor operator(), operator->, and conversion operators.
struct Callee {
  int m;
  int f() { return m; }
  static int sf() { return 0; }
  Callee &operator=(const Callee &);
  bool operator==(const Callee &) const;
  operator int() const;
  int *operator->();
  int operator()(int);
  int &operator[](int);
};

void test_member_call_on_uninit_object() {
  Callee s [[uninit]];
  s.f();     // expected-error {{calling member function 'f' binds its implicit object parameter to uninitialized memory under profile 'std::init'}}
  (&s)->f(); // expected-error {{calling member function 'f' binds its implicit object parameter to uninitialized memory under profile 'std::init'}}
}

void test_member_call_through_marked_pointer(Callee *p [[ref_to_uninit]]) {
  p->f();   // expected-error {{calling member function 'f' binds its implicit object parameter to uninitialized memory under profile 'std::init'}}
  (*p).f(); // expected-error {{calling member function 'f' binds its implicit object parameter to uninitialized memory under profile 'std::init'}}
}

// Member operators bind the same implicit object parameter, so whole-object
// assignment to an [[uninit]] class object -- previously unchecked through
// the overloaded operator= path -- is caught here too.
void test_member_operators_on_uninit_object() {
  Callee s [[uninit]];
  Callee t{};
  s = t;          // expected-error {{calling member function 'operator=' binds its implicit object parameter to uninitialized memory under profile 'std::init'}}
  (void)(s == t); // expected-error {{calling member function 'operator==' binds its implicit object parameter to uninitialized memory under profile 'std::init'}}
  int v = s;      // expected-error {{calling member function 'operator int' binds its implicit object parameter to uninitialized memory under profile 'std::init'}}
  s(1);           // expected-error {{calling member function 'operator()' binds its implicit object parameter to uninitialized memory under profile 'std::init'}}
  s[0] = 1;       // expected-error {{calling member function 'operator[]' binds its implicit object parameter to uninitialized memory under profile 'std::init'}}
  (void)v;
}

void test_member_arrow_on_uninit_object() {
  Callee s [[uninit]];
  (void)*(s.operator->()); // expected-error {{calling member function 'operator->' binds its implicit object parameter to uninitialized memory under profile 'std::init'}}
}

// A [[ref_to_uninit]]-returning reference function yields an uninitialized
// referent; calling a member function on it is the same violation.
[[ref_to_uninit]] Callee &get_uninit_callee();
void test_member_call_on_marked_call_result() {
  get_uninit_callee().f(); // expected-error {{calling member function 'f' binds its implicit object parameter to uninitialized memory under profile 'std::init'}}
}

Callee make_callee();
struct WithDtor {
  int m;
  void g();
  ~WithDtor();
};

// A static call operator has no implicit object parameter; the object
// argument is evaluated but its value never used, exactly like a static
// member function named through an object.
struct StaticCall {
  int m;
  static int operator()(int x) { return x; }
};

void test_member_call_silent_forms() {
  Callee s [[uninit]];
  s.sf();                 // OK: a static member uses no object argument
  (void)sizeof(s.f());    // OK: unevaluated
  using Unevaluated = decltype(s.f()); // OK: unevaluated
  (void)Unevaluated{};
  Callee t{};
  t.f();                  // OK: initialized object
  Callee{}.f();           // OK: a prvalue object is not uninitialized storage
  make_callee().f();      // OK: unmarked call result is trusted initialized
  StaticCall c [[uninit]];
  c(1);                   // OK: a static call operator uses no object argument
}

// An explicit destructor call destroys its object, and the scope-exit destructor destroys it again
void test_destructor_call_destroys() {
  WithDtor d [[uninit]]; // expected-note {{'d' is destroyed at the end of its scope}}
  d.~WithDtor(); // expected-error {{uninitialized storage is destroyed by a destructor call under profile 'std::init'}}
} // expected-error {{storage already destroyed is destroyed again by its scope-exit destructor under profile 'std::init'}}

// A call through a pointer-to-member resolves no method at the call and
// bypasses the object-argument conversion -- the pointer-to-member analog of
// the call-through-function-pointer gap (a known gap, not an endorsement).
void test_member_call_through_pointer_to_member() {
  Callee s [[uninit]];
  int (Callee::*pmf)() = &Callee::f;
  (s.*pmf)(); // OK: known gap
}

// The object itself being unmarked keeps the trust decision: a class whose
// *member* is [[uninit]] may still have its member functions called (its
// constructor body may have assigned the member, paper §5.1/§5.2).
struct MemberOnlyUninit {
  int m [[uninit]];
  MemberOnlyUninit() { m = 1; }
  int get() { return m; }
};
void test_member_call_unmarked_object_trusted(MemberOnlyUninit &r) {
  MemberOnlyUninit o;
  o.get(); // OK
  r.get(); // OK: unknown-state reference parameter is not affirmatively uninit
}

// An explicit object member function initializes its object as an ordinary
// parameter, so the existing parameter binding check owns it (and its
// parameter *could* carry the marker).
struct ExplicitObj {
  int m;
  void f(this ExplicitObj &self);
};
void test_member_call_explicit_object() {
  ExplicitObj x [[uninit]];
  x.f(); // expected-error {{reference to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}
}

// A member with enable_if converts availability-check arguments under a
// SFINAE trap; the real call still diagnoses exactly once.
struct WithEnableIf {
  int m;
  void f() __attribute__((enable_if(true, "")));
};
void test_member_call_enable_if() {
  WithEnableIf s [[uninit]];
  s.f(); // expected-error {{calling member function 'f' binds its implicit object parameter to uninitialized memory under profile 'std::init'}}
}

void test_member_call_suppressed() {
  Callee s [[uninit]];
  // no-profiles-warning@+1 {{'profiles::suppress' attribute ignored}}
  [[profiles::suppress(std::init)]] { s.f(); }         // OK: suppressed
  // no-profiles-warning@+1 {{'profiles::suppress' attribute ignored}}
  [[profiles::suppress(std::init, rule: "ref_to_uninit")]] { s.f(); } // OK
}

// An object argument that names flow-tracked storage (an [[uninit]] local,
// dependent or not) is judged on the instantiation's own CFG and reported
// once, with the instantiation note.
template <typename T>
void template_member_call_dependent_bad() {
  T s [[uninit]];
  s.f(); // expected-error {{calling member function 'f' binds its implicit object parameter to uninitialized memory under profile 'std::init'}}
}
template void template_member_call_dependent_bad<Callee>(); // expected-note {{in instantiation of function template specialization 'template_member_call_dependent_bad<Callee>' requested here}}

template <typename T>
void template_member_call_nondependent_bad() {
  Callee s [[uninit]];
  s.f(); // expected-error {{calling member function 'f' binds its implicit object parameter to uninitialized memory under profile 'std::init'}}
}
template void template_member_call_nondependent_bad<int>(); // expected-note {{in instantiation of function template specialization 'template_member_call_nondependent_bad<int>' requested here}}

// Redeclaration (§7.2 header/source split): a parameter's [[ref_to_uninit]]
// written on any declaration is inherited by the parameter's later
// redeclarations, so the definition keeps read-through checking and call
// sites after the redeclaration still see the marker.
void redecl_fill(int *p [[ref_to_uninit]]);
void redecl_fill(int *p) {
  int v = *p; // expected-error {{read through a '[[ref_to_uninit]]' pointer or reference accesses uninitialized memory under profile 'std::init'}}
  (void)v;
  *p = 0;
}

void test_call_after_redecl() {
  int u [[uninit]];
  int i = 0;
  redecl_fill(&u); // OK: the redeclared parameter inherited the marker
  redecl_fill(&i); // expected-error {{pointer marked '[[ref_to_uninit]]' must refer to uninitialized memory under profile 'std::init'}}
}

// A [[now_init]] call initializes across the redeclaration: the call site
// resolves to the latest declaration, whose parameter carries the inherited
// marker.
[[now_init]] void redecl_now_init_fill(int *p [[ref_to_uninit]]);
void redecl_now_init_fill(int *p);
void test_now_init_credit_after_redecl() {
  int u [[uninit]];
  redecl_now_init_fill(&u); // OK: marked target, uninitialized source
  ni_sink(&u);              // OK: the [[now_init]] callee initialized u
}

// A call through a using-declaration made before a redeclaration sees the redeclaration's markers
extern "C" int snprintf(char *s, decltype(sizeof 0) n, const char *f, ...);
namespace std { using ::snprintf; }
extern "C" int snprintf(char *s [[ref_to_uninit]], decltype(sizeof 0) n, const char *f, ...);
void test_using_before_marked_redecl() {
  char buf [[uninit]] [8];
  std::snprintf(buf, sizeof buf, "%d", 1); // OK: marked target, uninitialized source
}

struct RedeclAgg { int a; int b; };
void redecl_must_init_fill(RedeclAgg *p);
namespace redecl { using ::redecl_must_init_fill; }
void redecl_must_init_fill(RedeclAgg *p [[must_init]]);
int test_using_before_must_init_redecl() {
  RedeclAgg g [[uninit]];
  redecl::redecl_must_init_fill(&g); // OK: marked target, uninitialized source
  return g.a;                        // OK: the [[must_init]] callee initialized g
}

void redecl_now_init_late(RedeclAgg *p [[ref_to_uninit]]);
namespace redecl { using ::redecl_now_init_late; }
[[now_init]] void redecl_now_init_late(RedeclAgg *p);
int test_using_before_now_init_redecl() {
  RedeclAgg g [[uninit]];
  redecl::redecl_now_init_late(&g);
  return g.a; // OK: the [[now_init]] callee initialized g
}

// A call through a pointer to member function binds its unmarked parameters
struct PmfTarget { void take(int *); };
void test_pointer_to_member_call(PmfTarget s, void (PmfTarget::*pm)(int *)) {
  int u [[uninit]];
  (s.*pm)(&u); // expected-error {{pointer to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}
  u = 1;
  (s.*pm)(&u); // OK
}

// A rejected constructor attribute credits nothing
struct RejectedFiller {
  [[now_init]] RejectedFiller(int *p [[ref_to_uninit]]); // expected-error {{'now_init' attribute cannot be applied to a constructor}} \
                                                         // no-profiles-error {{'now_init' attribute cannot be applied to a constructor}}
  [[now_init]] static RejectedFiller make(int *p [[ref_to_uninit]]);
};
void test_rejected_ctor_credit() {
  int *p [[ref_to_uninit]] = (int *)malloc(4);
  RejectedFiller f [[ref_to_uninit]](p);
  int x = *p; // expected-error {{read through a '[[ref_to_uninit]]' pointer or reference accesses uninitialized memory under profile 'std::init'}}
  int *q [[ref_to_uninit]] = (int *)malloc(4);
  RejectedFiller{q};
  int y = *q; // expected-error {{read through a '[[ref_to_uninit]]' pointer or reference accesses uninitialized memory under profile 'std::init'}}
  (void)x; (void)y;
}

// A [[now_init]] static member function is the construction-site spelling
void test_static_make_credit() {
  int *p [[ref_to_uninit]] = (int *)malloc(4);
  RejectedFiller::make(p);
  int x = *p; // OK
  (void)x;
}

// A marked function's [[ref_to_uninit]] describes its *return value*: the
// function's own decayed pointer value is not uninitialized memory, so
// binding it to an (unmarkable) function pointer -- or casting it to void*
// -- is accepted, while a *call* to it stays a marked source.
[[ref_to_uninit]] int *fnval_alloc();
void test_function_value_not_uninit() {
  int *(*fp1)() = fnval_alloc;  // OK: the function value, not its return
  int *(*fp2)() = &fnval_alloc; // OK: same through the address-of arm
  fp1 = fnval_alloc;            // OK: the assignment funnel agrees
  void *v = (void *)fnval_alloc; // OK: the cast arm recurses into the same arm
  int *r = fnval_alloc(); // expected-error {{pointer to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}
  (void)fp1; (void)fp2; (void)v; (void)r;
}

// A read of a std::nullptr_t object accesses no storage
// no-profiles-warning@+1 {{'profiles::suppress' attribute ignored}}
[[profiles::suppress(std::init, rule: "static_marker")]] decltype(nullptr) *g_nullptr_marked [[ref_to_uninit]];
void test_nullptr_read(decltype(nullptr) *np [[ref_to_uninit]]) {
  decltype(nullptr) n [[uninit]];
  int *a = n;                 // OK
  int *b = *np;               // OK
  int *c = *g_nullptr_marked; // OK
  (void)a; (void)b; (void)c;
}

// A pointer-to-data-member read through a marked pointer reads its referent
struct PmPayload { int x; int y; };
int test_member_pointer_read_through(PmPayload *p [[ref_to_uninit]]) {
  int PmPayload::*pm = &PmPayload::x;
  return p->*pm; // expected-error {{read through a '[[ref_to_uninit]]' pointer or reference accesses uninitialized memory under profile 'std::init'}}
}

// A pointer-to-data-member store through a marked pointer writes a member
void test_member_pointer_write_through(PmPayload *p [[ref_to_uninit]]) {
  int PmPayload::*pm = &PmPayload::x;
  p->*pm = 1; // expected-error {{writing a member of uninitialized storage reached through a '[[ref_to_uninit]]' pointer or reference does not initialize it under profile 'std::init'; initialize the whole object ('construct_at()' for a class object)}}
}

// Pointer-to-data-member accesses through a marked pointer after construct_at are accepted
int test_member_pointer_after_construct(PmPayload *p [[ref_to_uninit]]) {
  construct_at(p, 1, 2);
  int PmPayload::*pm = &PmPayload::x;
  p->*pm = 3;
  return p->*pm;
}

// A copy through a marked pointer constructed on one path reads uninitialized storage
int test_one_path_copy_through_marker(bool c, PmPayload *p [[ref_to_uninit]]) {
  if (c)
    construct_at(p, 1, 2);
  PmPayload t = *p; // expected-error {{reference to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}
  return t.x;
}

// A copy through a marked pointer constructed on every path is accepted
int test_every_path_copy_through_marker(PmPayload *p [[ref_to_uninit]]) {
  construct_at(p, 1, 2);
  PmPayload t = *p;
  return t.x;
}

extern "C" void *memcpy(void *, const void *, __SIZE_TYPE__);
extern "C" void *memmove(void *, const void *, __SIZE_TYPE__);
namespace std {
template <class T> class span {
  T *_M_ptr;
  __SIZE_TYPE__ _M_extent;

public:
  using element_type = T;
  constexpr T *data() const noexcept;
};
template <class In, class Out> Out copy(In first, In last, Out result);
} // namespace std

// A byte copy of a marked pointer into an unmarked pointer object is their assignment
void test_byte_copy_into_unmarked(int *p [[ref_to_uninit]]) {
  int *q = nullptr;
  memcpy(&q, &p, sizeof q);                             // expected-error {{pointer to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}
  memmove(&q, &p, sizeof q);                            // expected-error {{pointer to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}
  __builtin_memcpy(&q, &p, sizeof q);                   // expected-error {{pointer to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}
  __builtin___memcpy_chk(&q, &p, sizeof q, sizeof q);   // expected-error {{pointer to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}
}

// A byte copy of a marked pointer to initialized storage into an unmarked pointer object is accepted
void test_byte_copy_after_store(int *p [[ref_to_uninit]]) {
  *p = 1;
  int *q = nullptr;
  memcpy(&q, &p, sizeof q);
}

// A byte copy into a marked pointer object reseats it to the source's referent
int test_byte_copy_into_marked(int *p [[ref_to_uninit]], int *q2 [[ref_to_uninit]]) {
  *q2 = 1;
  memcpy(&q2, &p, sizeof q2);
  return *q2; // expected-error {{read through a '[[ref_to_uninit]]' pointer or reference accesses uninitialized memory under profile 'std::init'}}
}

// A byte copy of a pointer to initialized storage into a marked pointer object is rejected
void test_byte_copy_initialized_into_marked(int *p [[ref_to_uninit]]) {
  int i = 0;
  int *q = &i;
  memcpy(&p, &q, sizeof p); // expected-error {{pointer marked '[[ref_to_uninit]]' must refer to uninitialized memory under profile 'std::init'}}
}

// A byte copy between pointers of different types, of a handle into a pointer, and std::copy of a pointer object are not judged
void test_byte_copy_not_judged(int *p [[ref_to_uninit]], std::span<int> s [[ref_to_uninit]]) {
  long *l = nullptr;
  memcpy(&l, &p, sizeof l);
  int *q = nullptr;
  memcpy(&q, &s, sizeof q);
  std::copy(&p, &p + 1, &q);
}
