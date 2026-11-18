// RUN: %clang_cc1 -fsyntax-only -verify -fprofiles -fprofiles-verify-deferred-checks -std=c++23 %s
// RUN: %clang_cc1 -fsyntax-only -verify=no-profiles -std=c++23 %s

// std::init / uninit_write (paper §5.4-§5.6): a scalar store to a proper
// subobject of a named [[uninit]] entity is banned delayed initialization --
// only writing the whole named entity initializes it (paper §4.5), or, for an
// element at a constant index, that element (paper §4.6), and only
// whole-object construct_at could make a piecemeal-initialized object good.

// no-profiles-warning@+1 {{'profiles::enforce' attribute ignored}}
[[profiles::enforce(std::init)]];

namespace std { enum class byte : unsigned char {}; }

struct Pair { int x; int y; };

bool cond();

// A store to the whole named entity is its initialization (paper §4.5), for
// the marked local itself and for a directly-targeted marked member.
void test_whole_entity_store_is_initialization() {
  int x [[uninit]];
  x = 7; // OK: the write initializes x
  (void)x;
}

struct WithMarkedMember { int m [[uninit]]; };
void test_direct_marked_member_store(WithMarkedMember &o) {
  o.m = 1; // OK: the store targets the marked member itself
}

// The §5.2 constructor-body pattern is untouched: a current-object member
// store reaches the member through `this` (a pointer), in every spelling.
struct CtorBody {
  int m [[uninit]];
  CtorBody() {
    m = 1;         // OK
    this->m = 2;   // OK
    (*this).m = 3; // OK
  }
};

// Member stores below a named [[uninit]] object (paper §5.4).
void test_member_store(bool c) {
  Pair s [[uninit]];
  s.x = 1;     // expected-error {{writing a member of an '[[uninit]]' object does not initialize it under profile 'std::init'; initialize the whole object}}
  (&s)->x = 1; // expected-error {{writing a member of an '[[uninit]]' object does not initialize it under profile 'std::init'; initialize the whole object}}
  Pair t [[uninit]];
  (c ? s : t).x = 1; // expected-error {{writing a member of an '[[uninit]]' object does not initialize it under profile 'std::init'; initialize the whole object}}

  WithMarkedMember b [[uninit]];
  b.m = 1; // expected-error {{writing a member of an '[[uninit]]' object does not initialize it under profile 'std::init'; initialize the whole object}}

  Pair u; // expected-error {{variable 'u' must be initialized or marked '[[uninit]]' under profile 'std::init'}}
  u.x = 1; // OK: 'u' is not marked; its diagnostic is uninit_decl's, at the declaration
}

// A static data member is not a subobject of the object -- it is separate,
// zero-initialized static storage -- so writing it through an [[uninit]]
// object initializes nothing of the object and is no delayed initialization.
struct WithStatic {
  static int sm;
  int x;
};
void test_static_member_store() {
  WithStatic s [[uninit]];
  s.sm = 1; // OK: static storage, not a subobject
}

// A store below a class-type [[uninit]] *member* is trusted where no
// analysis tracks the member, as a store to a scalar member is: through a
// reference, and outside a constructor on the current object.
struct HasAgg { Pair agg [[uninit]]; };
void test_nested_marked_member_store(HasAgg &h) {
  h.agg.x = 1; // OK
}
struct SelfAgg {
  Pair agg [[uninit]];
  void set() {
    agg.x = 1; // OK
  }
};

// A scalar store to an element of an [[uninit]] array at a constant index
// initializes that element; one at a variable index is the
// random-access ban (§1.2, §1.3, §9.2).
void test_element_store(int i) {
  [[uninit]] int a[2];
  a[0] = 1;
  a[i] = 1; // expected-error {{writing an element of an '[[uninit]]' object does not initialize it under profile 'std::init'; initialize the whole object}}
  *a = 1;
  [[uninit]] int m2[2][2];
  m2[1][0] = 1;
}

// An element store of a marked array *member* is trusted the same way.
struct WithArrMember {
  [[uninit]] int a[2];
  void set() {
    a[0] = 1; // OK
  }
};
void test_member_array_element_store(WithArrMember &w) {
  w.a[0] = 1; // OK
}

// Member assignment to a marker-retaining union is the §5.6 ban (the marker
// itself is union_marker's; here it is suppressed and retained).
union U { int x; float y; };
void test_union_member_store() {
  // no-profiles-warning@+1 {{'profiles::suppress' attribute ignored}}
  [[profiles::suppress(std::init)]] U u [[uninit]];
  u.x = 9; // expected-error {{writing a member of an '[[uninit]]' object does not initialize it under profile 'std::init'; initialize the whole object}}
}

// Compound assignments and built-in increments store like plain assignment,
// and every one of them also reads the old value: the shift forms load
// through their LHS promotion (DefaultLvalueConversion), the rest are checked
// at the operator sites, so each fires the read-through diagnostic exactly
// once alongside the write.
void test_compound_and_incdec_stores() {
  Pair s [[uninit]];
  s.x += 1;  // expected-error {{writing a member of an '[[uninit]]' object does not initialize it under profile 'std::init'; initialize the whole object}} \
             // expected-error {{read of a subobject of an '[[uninit]]' object accesses uninitialized memory under profile 'std::init'}}
  s.x <<= 1; // expected-error {{writing a member of an '[[uninit]]' object does not initialize it under profile 'std::init'; initialize the whole object}} \
             // expected-error {{read of a subobject of an '[[uninit]]' object accesses uninitialized memory under profile 'std::init'}}
  ++s.x;     // expected-error {{writing a member of an '[[uninit]]' object does not initialize it under profile 'std::init'; initialize the whole object}} \
             // expected-error {{read of a subobject of an '[[uninit]]' object accesses uninitialized memory under profile 'std::init'}}
  s.x--;     // expected-error {{writing a member of an '[[uninit]]' object does not initialize it under profile 'std::init'; initialize the whole object}} \
             // expected-error {{read of a subobject of an '[[uninit]]' object accesses uninitialized memory under profile 'std::init'}}
  [[uninit]] int a[2];
  --a[0];    // expected-error {{writing an element of an '[[uninit]]' object does not initialize it under profile 'std::init'; initialize the whole object}} \
             // expected-error {{read of a subobject of an '[[uninit]]' object accesses uninitialized memory under profile 'std::init'}}
}

// Writes through a [[ref_to_uninit]] pointer or reference: a whole-pointee
// scalar write is the pointee's initialization (paper §4.5), so it is
// legal -- and after it the pointee is initialized, so the compound
// assignment below may read the value it wrote. A write to a proper
// *subobject* below the marker initializes nothing (§5.4's piecemeal ban;
// only whole-object construct_at could) and is rejected like the named
// [[uninit]] twin above. An element store at a constant index (p[3])
// initializes that element (§4.6). A compound
// assignment through a still-uninitialized marker reads uninitialized memory
// (full coverage in safety-profile-init-ref-to-uninit.cpp).
[[ref_to_uninit]] int &get_uninit_ref();
void test_write_through_ref_to_uninit(int *p [[ref_to_uninit]],
                                      int &r [[ref_to_uninit]],
                                      Pair *ptr [[ref_to_uninit]]) {
  *p = 5;              // OK (and initializes p's pointee)
  p[3] = 0;            // OK: initializes p[3]
  *p += 1;             // OK: the whole-*p store above initialized the pointee
  r = 5;               // OK
  ptr->x = 5;          // expected-error {{writing a member of uninitialized storage reached through a '[[ref_to_uninit]]' pointer or reference does not initialize it under profile 'std::init'; initialize the whole object ('construct_at()' for a class object)}}
  get_uninit_ref() = 5; // OK: whole-referent scalar store
}

// Every route to a subobject below the marker is the same rejection:
// deref-then-dot, an explicit cast, a nested aggregate path, a marked
// reference base, a marked callee's returned referent, and a compound
// assignment (whose old-value read fires alongside).
struct InnerAgg { int f; };
struct PairAgg { InnerAgg agg; int x; };
[[ref_to_uninit]] Pair &get_pair_ref();
void test_subobject_write_shapes(Pair *ptr [[ref_to_uninit]],
                                 Pair &pr [[ref_to_uninit]],
                                 PairAgg *pa [[ref_to_uninit]]) {
  (*ptr).x = 5;         // expected-error {{writing a member of uninitialized storage reached through a '[[ref_to_uninit]]' pointer or reference does not initialize it under profile 'std::init'; initialize the whole object ('construct_at()' for a class object)}}
  ((Pair *)ptr)->x = 5; // expected-error {{writing a member of uninitialized storage reached through a '[[ref_to_uninit]]' pointer or reference does not initialize it under profile 'std::init'; initialize the whole object ('construct_at()' for a class object)}}
  pa->agg.f = 5;        // expected-error {{writing a member of uninitialized storage reached through a '[[ref_to_uninit]]' pointer or reference does not initialize it under profile 'std::init'; initialize the whole object ('construct_at()' for a class object)}}
  pr.x = 5;             // expected-error {{writing a member of uninitialized storage reached through a '[[ref_to_uninit]]' pointer or reference does not initialize it under profile 'std::init'; initialize the whole object ('construct_at()' for a class object)}}
  get_pair_ref().x = 5; // expected-error {{writing a member of uninitialized storage reached through a '[[ref_to_uninit]]' pointer or reference does not initialize it under profile 'std::init'; initialize the whole object ('construct_at()' for a class object)}}
  ptr->x += 1;          // expected-error {{writing a member of uninitialized storage reached through a '[[ref_to_uninit]]' pointer or reference does not initialize it under profile 'std::init'; initialize the whole object ('construct_at()' for a class object)}} \
                        // expected-error {{read through a '[[ref_to_uninit]]' pointer or reference accesses uninitialized memory under profile 'std::init'}}
}

// Member-writing raw allocator memory before any construction is the same
// piecemeal initialization of uninitialized storage, with no marker in
// source: the phrase drops the marker. A raw new-expression's member write
// already errored before this rule; its phrase (previously the wrong
// "'[[uninit]]' object" wording) is pinned here.
typedef __SIZE_TYPE__ size_t;
extern "C" void *malloc(size_t);
void test_allocator_member_write() {
  ((Pair *)malloc(sizeof(Pair)))->x = 5; // expected-error {{writing a member of uninitialized storage does not initialize it under profile 'std::init'; initialize the whole object ('construct_at()' for a class object)}}
  (new Pair)->x = 5;                     // expected-error {{writing a member of uninitialized storage does not initialize it under profile 'std::init'; initialize the whole object ('construct_at()' for a class object)}}
}

// After a [[now_init]] fill the pointee is initialized and member writes
// are ordinary stores.
[[now_init]] void fill_pair(Pair *p [[ref_to_uninit]]);
void test_fill_then_member_write(Pair *ptr [[ref_to_uninit]]) {
  fill_pair(ptr);
  ptr->x = 5; // OK: the callee initialized the whole pointee
}

// A member write through a marker after a fill on one path only is rejected
void test_one_path_fill_then_member_write(Pair *ptr [[ref_to_uninit]]) {
  if (cond())
    fill_pair(ptr);
  ptr->x = 5; // expected-error {{writing a member of uninitialized storage reached through a '[[ref_to_uninit]]' pointer or reference does not initialize it under profile 'std::init'; initialize the whole object ('construct_at()' for a class object)}}
}

// A member write to an [[uninit]] object filled on one path only is rejected
void test_one_path_fill_then_local_member_write() {
  Pair s [[uninit]];
  if (cond())
    fill_pair(&s);
  s.x = 5; // expected-error {{writing a member of an '[[uninit]]' object does not initialize it under profile 'std::init'; initialize the whole object}}
}

// A member write to an [[uninit]] object filled on every path is accepted
void test_every_path_fill_then_local_member_write() {
  Pair s [[uninit]];
  if (cond())
    fill_pair(&s);
  else
    fill_pair(&s);
  s.x = 5; // OK
}

// Two suppress-only corners: a marked pointer MEMBER's pointee and an
// element access are not flow-tracked, so even a prior fill legalizes
// neither -- suppression is the remedy.
struct Holder { Pair *p [[ref_to_uninit]]; };
void test_member_pointer_write_suppress_only(Holder h) {
  h.p->x = 5; // expected-error {{writing a member of uninitialized storage reached through a '[[ref_to_uninit]]' pointer or reference does not initialize it under profile 'std::init'; initialize the whole object ('construct_at()' for a class object)}}
  // no-profiles-warning@+1 {{'profiles::suppress' attribute ignored}}
  [[profiles::suppress(std::init, rule: "uninit_write")]]
  h.p->x = 6; // OK: suppressed
}
void test_element_member_write_suppress_only(Pair *ptr [[ref_to_uninit]],
                                             int i) {
  fill_pair(ptr);
  ptr[i].x = 5; // expected-error {{writing a member of uninitialized storage reached through a '[[ref_to_uninit]]' pointer or reference does not initialize it under profile 'std::init'; initialize the whole object ('construct_at()' for a class object)}}
  // no-profiles-warning@+1 {{'profiles::suppress' attribute ignored}}
  [[profiles::suppress(std::init, rule: "uninit_write")]]
  ptr[i].x = 6; // OK: suppressed
}

// Inside a [[now_init]] callee's own body the marked parameter is the same
// recognizer input: the piecemeal write is rejected there too -- verbatim
// the paper's uninitialized_fill discipline ("Existing support for
// uninitialized", p4222r2.md:1223-1226): writing through the marker goes
// through construct_at, whole scalar stores, or suppression. The write
// initializes nothing, so the body leaves its [[now_init]] promise unkept.
[[now_init]] void fill_pair_body(Pair *p [[ref_to_uninit]]) { // expected-note {{declared here}}
  p->x = 1; // expected-error {{writing a member of uninitialized storage reached through a '[[ref_to_uninit]]' pointer or reference does not initialize it under profile 'std::init'; initialize the whole object ('construct_at()' for a class object)}}
} // expected-error {{storage referred to by parameter 'p' is not initialized on every path that returns under profile 'std::init'}}

// A dependent store target defers to instantiation, like the named twin.
template <class T>
void template_marked_member_write(T *ptr [[ref_to_uninit]]) {
  ptr->x = 5; // expected-error {{writing a member of uninitialized storage reached through a '[[ref_to_uninit]]' pointer or reference does not initialize it under profile 'std::init'; initialize the whole object ('construct_at()' for a class object)}}
}
template void template_marked_member_write<Pair>(Pair *); // expected-note {{in instantiation of function template specialization 'template_marked_member_write<Pair>' requested here}}

// std::byte may be left uninitialized and manipulated freely (paper §4.5).
void test_byte_exempt() {
  [[uninit]] std::byte b[2];
  b[0] = std::byte{1}; // OK
}

// The §5.4 sanctioned route for whole-object (re)initialization: a
// [[ref_to_uninit]]-taking construct_at, whose parameter binding accepts &s.
template <class T, class... Args>
T *construct_at(T *p [[ref_to_uninit]], Args &&...args);

void test_construct_at_pattern() {
  Pair s [[uninit]];
  construct_at(&s, 1, 2); // OK: the marked parameter accepts &s
  // A plain callee initializes nothing -- paper §6.2 reserves
  // callee-initialization for now_init(); this construct_at declaration
  // carries no [[now_init]] -- so the subobject write below stays an error.
  s.x = 1; // expected-error {{writing a member of an '[[uninit]]' object does not initialize it under profile 'std::init'; initialize the whole object}}
}

// Suppression: whole-profile and rule-targeted, on statements and on the
// enclosing declaration; a different rule does not cover the store.
void test_suppress_stmt() {
  Pair s [[uninit]];
  // no-profiles-warning@+1 {{'profiles::suppress' attribute ignored}}
  [[profiles::suppress(std::init)]] { s.x = 1; } // OK
  // no-profiles-warning@+1 {{'profiles::suppress' attribute ignored}}
  [[profiles::suppress(std::init, rule: "uninit_write")]] { s.y = 2; } // OK
  // no-profiles-warning@+1 {{'profiles::suppress' attribute ignored}}
  [[profiles::suppress(std::init, rule: "uninit_read")]] {
    s.x = 3; // expected-error {{writing a member of an '[[uninit]]' object does not initialize it under profile 'std::init'; initialize the whole object}}
  }
}

// no-profiles-warning@+1 {{'profiles::suppress' attribute ignored}}
[[profiles::suppress(std::init, rule: "uninit_write")]]
void test_suppress_decl() {
  Pair s [[uninit]];
  s.x = 1; // OK: the function-level suppression covers the body
}

// A store below a flow-tracked local is judged on each instantiation's own
// CFG, whether its target depends on the template's parameters or not: once
// per violating specialization.
template <typename T>
void template_write_bad() {
  Pair s [[uninit]];
  s.x = 1; // expected-error {{writing a member of an '[[uninit]]' object does not initialize it under profile 'std::init'; initialize the whole object}}
}
template void template_write_bad<int>(); // expected-note {{in instantiation of function template specialization 'template_write_bad<int>' requested here}}

template <typename T>
void template_write_dependent_bad() {
  T s [[uninit]];
  s.x = 1; // expected-error {{writing a member of an '[[uninit]]' object does not initialize it under profile 'std::init'; initialize the whole object}}
}
template void template_write_dependent_bad<Pair>(); // expected-note {{in instantiation of function template specialization 'template_write_dependent_bad<Pair>' requested here}}

// A never-instantiated pattern's store below flow-tracked storage is not
// diagnosed: the pattern's body is never analyzed.
template <typename T>
void template_write_never_instantiated() {
  Pair s [[uninit]];
  s.x = 1; // not diagnosed: never instantiated
}

// A literal-false if-constexpr condition discards the then-branch, which is
// absent from the instantiation's CFG; the live else-branch fires once, at
// instantiation.
template <typename T>
void template_write_discarded_branch() {
  Pair s [[uninit]];
  if constexpr (false) {
    s.x = 1;
  } else {
    s.x = 2; // expected-error {{writing a member of an '[[uninit]]' object does not initialize it under profile 'std::init'; initialize the whole object}}
  }
}
template void template_write_discarded_branch<int>(); // expected-note {{in instantiation of function template specialization 'template_write_discarded_branch<int>' requested here}}

// An all-global store is *reused* by TreeTransform at instantiation (its
// Build* never re-runs), so deferring would silently lose the diagnostic; it
// is checked at definition time -- exactly one error, with no instantiation
// note, whether or not the template is ever instantiated.
// no-profiles-warning@+1 {{'profiles::suppress' attribute ignored}}
[[profiles::suppress(std::init, rule: "static_marker")]] [[uninit]] Pair g_uninit_pair;

template <typename T>
void template_allglobal_write_bad() {
  g_uninit_pair.x = 1; // expected-error {{writing a member of an '[[uninit]]' object does not initialize it under profile 'std::init'; initialize the whole object}}
}
template void template_allglobal_write_bad<int>();

template <typename T>
void template_allglobal_write_never_instantiated() {
  g_uninit_pair.x = 1; // expected-error {{writing a member of an '[[uninit]]' object does not initialize it under profile 'std::init'; initialize the whole object}}
}

// A store that violates two rules at one location -- the subobject write into
// the flow-tracked [[uninit]] object, judged once at instantiation, and the
// unmarked-pointer binding of a global's address, which is not flow-tracked
// and fires at definition time and again on the instantiation rebuild.
// no-profiles-warning@+1 {{'profiles::suppress' attribute ignored}}
[[profiles::suppress(std::init, rule: "static_marker")]] [[uninit]] int g_uninit_int;
struct WithPtrMember { int x; int *p; };

template <typename T>
void template_two_rules_bad() {
  WithPtrMember s [[uninit]];
  s.p = &g_uninit_int; // expected-error {{writing a member of an '[[uninit]]' object does not initialize it under profile 'std::init'; initialize the whole object}} \
                       // expected-error 2 {{pointer to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}
}
template void template_two_rules_bad<int>(); // expected-note {{in instantiation of function template specialization 'template_two_rules_bad<int>' requested here}}

template <typename T>
void template_two_rules_never_instantiated() {
  WithPtrMember s [[uninit]];
  s.p = &g_uninit_int; // expected-error {{pointer to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}
}

// A whole-entity store is the [[uninit]] entity's initialization (paper
// §4.2/§4.5): bindings after the store treat it as initialized -- and the
// paper's reverse direction applies: the initialized entity now REQUIRES an
// unmarked target (§4.2's `p4 = &x` error). A store under a condition
// initializes on that path only: an unmarked binding after it is accepted
// (the untaken path is a missed diagnostic, never a false positive) and a
// marked one is not forced.
void take_int_ptr(int *q);
void test_whole_store_credit() {
  int u [[uninit]];
  u = 5;
  int *q = &u;      // OK: u is initialized (rejected before the store)
  take_int_ptr(&u); // OK
  int &br = u;      // OK
  int *r [[ref_to_uninit]] = &u; // expected-error {{pointer marked '[[ref_to_uninit]]' must refer to uninitialized memory under profile 'std::init'}}
  (void)q; (void)br; (void)r;
}

void test_binding_before_store() {
  int u [[uninit]];
  int *q = &u; // expected-error {{pointer to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}
  u = 5;
  (void)q;
}

void test_conditional_store_credit(bool c) {
  int u [[uninit]];
  if (c)
    u = 5;
  int *q = &u; // OK: initialized on some path; the untaken path is an
               // accepted missed diagnostic
  (void)q;
}

// Compound assignment and ++/-- store, so they initialize the whole entity
// -- while their own old-value read keeps the flow-based read-before-init
// error (the read precedes the store).
void test_compound_store_credit() {
  int u [[uninit]]; // expected-note {{variable 'u' is declared here}}
  u += 1;       // expected-error {{variable 'u' is read before initialization under profile 'std::init'}}
  int *q = &u;  // OK: the compound store initialized u
  int v [[uninit]]; // expected-note {{variable 'v' is declared here}}
  ++v;          // expected-error {{variable 'v' is read before initialization under profile 'std::init'}}
  int *qv = &v; // OK
  int w [[uninit]]; // expected-note {{variable 'w' is declared here}}
  w = w + 1;    // expected-error {{variable 'w' is read before initialization under profile 'std::init'}}
  (void)q; (void)qv;
}

// Class-typed whole-object assignment never initializes: it resolves to a
// member operator= -- already rejected as a call on uninitialized storage --
// and never reaches the built-in assignment funnel. The class remedy remains
// construct_at through [[ref_to_uninit]] (paper §4.5).
void test_class_store_never_credits() {
  Pair s [[uninit]];
  s = Pair{1, 2}; // expected-error {{calling member function 'operator=' binds its implicit object parameter to uninitialized memory under profile 'std::init'}}
  s.x = 3;        // expected-error {{writing a member of an '[[uninit]]' object does not initialize it under profile 'std::init'; initialize the whole object}}
  int y = s.x;    // expected-error {{read of a subobject of an '[[uninit]]' object accesses uninitialized memory under profile 'std::init'}}
  (void)y;
}

// A store in an unevaluated or discarded context never executes, so it
// initializes nothing.
void test_no_credit_contexts() {
  int u [[uninit]];
  (void)sizeof(u = 5); // expected-warning {{expression with side effects has no effect in an unevaluated context}} \
                       // no-profiles-warning {{expression with side effects has no effect in an unevaluated context}}
  int *q = &u; // expected-error {{pointer to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}
  int v [[uninit]];
  using TT = decltype((v = 5)); // expected-warning {{expression with side effects has no effect in an unevaluated context}} \
                                // no-profiles-warning {{expression with side effects has no effect in an unevaluated context}}
  int *qv = &v; // expected-error {{pointer to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}
  int w [[uninit]];
  if constexpr (false) { w = 5; }
  int *qw = &w; // expected-error {{pointer to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}
  (void)q; (void)qv; (void)qw;
}

// A suppressed store still initializes: suppression gates the diagnostics,
// not the flow state, so it cannot manufacture later false positives.
void test_suppressed_store_credits() {
  int u [[uninit]];
  // no-profiles-warning@+1 {{'profiles::suppress' attribute ignored}}
  [[profiles::suppress(std::init)]] { u = 5; }
  int *q = &u; // OK: the suppressed store still initialized u
  (void)q;
}

// A nested assignment initializes both targets: the inner assignment
// completes before the outer one.
void test_nested_assignment_credit() {
  int u [[uninit]];
  int v [[uninit]];
  u = (v = 5);
  int *qu = &u; // OK
  int *qv = &v; // OK
  (void)qu; (void)qv;
}

// Each local is its own entity: a same-named sibling-scope local is a
// distinct declaration, so its state does not leak between them.
void test_sibling_scope_credit(bool c) {
  if (c) {
    int u [[uninit]];
    u = 5;
    int *q = &u; // OK: this u is initialized
    (void)q;
  } else {
    int u [[uninit]];
    int *q = &u; // expected-error {{pointer to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}
    (void)q;
  }
}

// A store through a cast to a narrower type writes part of the object
int test_narrowing_cast_store() {
  Pair a [[uninit]];
  *(int *)&a = 5; // expected-error {{writing an element of an '[[uninit]]' object does not initialize it under profile 'std::init'; initialize the whole object}}
  return a.y;     // expected-error {{read of a subobject of an '[[uninit]]' object accesses uninitialized memory under profile 'std::init'}}
}

// A store through a reference cast to a narrower type writes part of the object
int test_narrowing_reference_cast_store() {
  Pair a [[uninit]];
  (int &)a = 5; // expected-error {{writing an element of an '[[uninit]]' object does not initialize it under profile 'std::init'; initialize the whole object}}
  return a.y;   // expected-error {{read of a subobject of an '[[uninit]]' object accesses uninitialized memory under profile 'std::init'}}
}

// A store through a character pointer writes part of the object
int test_char_cast_store() {
  Pair a [[uninit]];
  *reinterpret_cast<char *>(&a) = 0; // expected-error {{writing an element of an '[[uninit]]' object does not initialize it under profile 'std::init'; initialize the whole object}}
  return a.x;                        // expected-error {{read of a subobject of an '[[uninit]]' object accesses uninitialized memory under profile 'std::init'}}
}

// A narrowing store through a marked pointer writes part of its referent
int test_narrowing_cast_store_through_marker(Pair *p [[ref_to_uninit]]) {
  *(int *)p = 5; // expected-error {{writing an element of uninitialized storage reached through a '[[ref_to_uninit]]' pointer or reference does not initialize it under profile 'std::init'; initialize the whole object ('construct_at()' for a class object)}}
  return p->y;   // expected-error {{read through a '[[ref_to_uninit]]' pointer or reference accesses uninitialized memory under profile 'std::init'}}
}

// A store through a marked pointer of another type writes part of the local
int test_store_through_retyped_marker() {
  Pair a [[uninit]];
  int *p [[ref_to_uninit]] = (int *)&a;
  *p = 5;     // expected-error {{writing an element of uninitialized storage reached through a '[[ref_to_uninit]]' pointer or reference does not initialize it under profile 'std::init'; initialize the whole object ('construct_at()' for a class object)}}
  return a.y; // expected-error {{read of a subobject of an '[[uninit]]' object accesses uninitialized memory under profile 'std::init'}}
}

// A cast to the same type or its signedness variant writes the whole scalar
int test_same_type_cast_store() {
  int u [[uninit]];
  (int &)u = 5;
  int *q = &u; // OK: u is initialized
  int v [[uninit]];
  (unsigned &)v = 5;
  int *r = &v; // OK: v is initialized
  return *q + *r;
}

// A narrowing store to a constructor-body member writes part of it
struct PunnedMemberStore {
  long m [[uninit]]; // expected-note {{member 'm' declared here}}
  PunnedMemberStore() {
    (int &)m = 1; // expected-error {{writing an element of an '[[uninit]]' object does not initialize it under profile 'std::init'; initialize the whole object}}
    long v = m;   // expected-error {{member 'm' is read before initialization under profile 'std::init'}}
    (void)v;
  }
};

namespace std {
template <class T, class... A> T *construct_at(T *p, A &&...args);
} // namespace std

// A pointer-to-data-member read of an [[uninit]] object reads a subobject
int test_member_pointer_read() {
  Pair a [[uninit]];
  int Pair::*pm = &Pair::x;
  return a.*pm; // expected-error {{read of a subobject of an '[[uninit]]' object accesses uninitialized memory under profile 'std::init'}}
}

// A pointer-to-data-member store writes a member of an [[uninit]] object
void test_member_pointer_write() {
  Pair a [[uninit]];
  int Pair::*pm = &Pair::x;
  a.*pm = 1; // expected-error {{writing a member of an '[[uninit]]' object does not initialize it under profile 'std::init'; initialize the whole object}}
}

// Pointer-to-data-member accesses after construct_at are accepted
int test_member_pointer_after_construct() {
  Pair a [[uninit]];
  std::construct_at(&a, 1, 2);
  int Pair::*pm = &Pair::x;
  a.*pm = 3;
  return a.*pm;
}

// A pointer-to-data-member read in a constructor reads every tracked member
struct MemberPointerCtorRead {
  int m [[uninit]]; // expected-note {{member 'm' declared here}}
  int n [[uninit]];
  MemberPointerCtorRead(int MemberPointerCtorRead::*pm) {
    n = 1;
    int v = this->*pm; // expected-error {{member 'm' is read before initialization under profile 'std::init'}}
    (void)v;
  }
};

// A read below a pointer-to-data-member step in a constructor reads every tracked member
struct MemberPointerCtorDeepRead {
  struct In { int a; int b; };
  int m [[uninit]]; // expected-note {{member 'm' declared here}}
  In in{};
  MemberPointerCtorDeepRead(In MemberPointerCtorDeepRead::*pm) {
    int v = (this->*pm).b; // expected-error {{member 'm' is read before initialization under profile 'std::init'}}
    (void)v;
  }
};

// A pointer-to-data-member store in a constructor credits no member
struct MemberPointerCtorStore {
  int m [[uninit]]; // expected-note {{member 'm' declared here}}
  MemberPointerCtorStore(int MemberPointerCtorStore::*pm) {
    this->*pm = 1;
    int v = m; // expected-error {{member 'm' is read before initialization under profile 'std::init'}}
    (void)v;
  }
};

void sink_pair(Pair);

// A copy returned after a construct_at on one path reads uninitialized storage
Pair test_one_path_copy_return(bool c) {
  Pair a [[uninit]];
  if (c)
    std::construct_at(&a, 1, 2);
  return a; // expected-error {{reference to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}
}

// A copy-initialization after a construct_at on one path reads uninitialized storage
void test_one_path_copy_init(bool c) {
  Pair a [[uninit]];
  if (c)
    std::construct_at(&a, 1, 2);
  Pair t = a; // expected-error {{reference to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}
  (void)t;
}

// A by-value argument after a construct_at on one path reads uninitialized storage
void test_one_path_copy_argument(bool c) {
  Pair a [[uninit]];
  if (c)
    std::construct_at(&a, 1, 2);
  sink_pair(a); // expected-error {{reference to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}
}

// A copy assignment after a construct_at on one path reads uninitialized storage
void test_one_path_copy_assign(bool c) {
  Pair a [[uninit]];
  Pair t{0, 0};
  if (c)
    std::construct_at(&a, 1, 2);
  t = a; // expected-error {{reference to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}
}

namespace std {
template <class To, class From> To bit_cast(const From &from);
template <class It, class T>
void uninitialized_fill(It first, It last, const T &value);
} // namespace std
extern "C" void *memcpy(void *, const void *, __SIZE_TYPE__);
struct ComparedPair {
  int x;
  int y;
  bool operator==(const ComparedPair &) const = default;
};
struct ExplicitAssignPair {
  int x;
  int y;
  ExplicitAssignPair &operator=(this ExplicitAssignPair &self,
                                const ExplicitAssignPair &o);
};

// std::bit_cast after a construct_at on one path reads uninitialized storage
long test_one_path_std_bit_cast(bool c) {
  Pair a [[uninit]];
  if (c)
    std::construct_at(&a, 1, 2);
  return std::bit_cast<long>(a); // expected-error {{reference to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}
}

// A construct_at source after a construct_at on one path reads uninitialized storage
void test_one_path_construct_source(bool c) {
  Pair a [[uninit]];
  if (c)
    std::construct_at(&a, 1, 2);
  Pair b [[uninit]];
  std::construct_at(&b, a); // expected-error {{reference to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}
}

// A range fill's value after a construct_at on one path reads uninitialized storage
void test_one_path_fill_value(bool c) {
  Pair a [[uninit]];
  if (c)
    std::construct_at(&a, 1, 2);
  Pair arr [[uninit]] [4];
  std::uninitialized_fill(arr, arr + 4, a); // expected-error {{reference to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}
}

// A defaulted comparison after a construct_at on one path reads both operands
bool test_one_path_defaulted_comparison(bool c) {
  ComparedPair a [[uninit]];
  if (c)
    std::construct_at(&a, 1, 2);
  ComparedPair b{1, 2};
  return b == a || // expected-error {{reference to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}
         a == b; // expected-error {{calling member function 'operator==' binds its implicit object parameter to uninitialized memory under profile 'std::init'}}
}

// A memcpy source after a construct_at on one path reads uninitialized storage
void test_one_path_memcpy_source(bool c) {
  Pair a [[uninit]];
  if (c)
    std::construct_at(&a, 1, 2);
  Pair b [[uninit]];
  memcpy(&b, &a, sizeof a); // expected-error {{pointer to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}
}

// An explicit-object copy assignment reads its source, not its object
void test_one_path_explicit_object_assign(bool c) {
  ExplicitAssignPair a [[uninit]];
  if (c)
    std::construct_at(&a, 1, 2);
  ExplicitAssignPair b{1, 2};
  b = a; // expected-error {{reference to uninitialized memory must be marked '[[ref_to_uninit]]' under profile 'std::init'}}
  a = b; // OK
}

// Whole copies after a construct_at on every path are accepted
Pair test_every_path_copies(bool c) {
  Pair a [[uninit]];
  if (c)
    std::construct_at(&a, 1, 2);
  else
    std::construct_at(&a, 3, 4);
  Pair t = a;
  sink_pair(a);
  t = a;
  return a;
}

// __builtin_bit_cast reads its operand whole
long test_bit_cast_uninit() {
  Pair s [[uninit]];
  return __builtin_bit_cast(long, s); // expected-error {{read of a subobject of an '[[uninit]]' object accesses uninitialized memory under profile 'std::init'}}
}

// __builtin_bit_cast after a construct_at is accepted
long test_bit_cast_after_construct() {
  Pair s [[uninit]];
  std::construct_at(&s, 1, 2);
  return __builtin_bit_cast(long, s);
}
