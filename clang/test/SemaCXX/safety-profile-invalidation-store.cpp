// RUN: %clang_cc1 -fsyntax-only -verify -fprofiles -std=c++23 -fexceptions -fcxx-exceptions -Wno-dangling %s
// RUN: %clang_cc1 -fsyntax-only -verify=no-profiles -std=c++23 -fexceptions -fcxx-exceptions -Wno-dangling %s
// RUN: %clang_cc1 -fsyntax-only -verify -fprofiles -std=c++23 -fexceptions -fcxx-exceptions -Wno-dangling -DLEADING_ERROR %s
// RUN: %clang_cc1 -fsyntax-only -verify -fprofiles -std=c++23 -fexceptions -fcxx-exceptions -Wno-dangling -Wunreachable-code %s
// RUN: %clang_cc1 -fsyntax-only -verify -fprofiles -std=c++23 -fexceptions -fcxx-exceptions -Wno-dangling -w %s

// std::invalidation's dangling_store rule: storing a pointer or reference
// that may designate an automatic object or a temporary of the body into
// memory that outlives the body -- a static, a member of *this, the object a
// parameter designates, a captured variable, or an object loaded from one of
// these.

// no-profiles-warning@+1 {{'profiles::enforce' attribute ignored}}
[[profiles::enforce(std::invalidation)]];

#ifdef LEADING_ERROR
int leading_error = undeclared_identifier; // expected-error {{use of undeclared identifier 'undeclared_identifier'}}
#endif

int glob = 5;
int *glob_ptr = nullptr;

struct Node {
  int *p;
};

// A global receives the address of a local, of a temporary, of a static, a
// parameter's value, and a new allocation
void globals(int *p1, int k) {
  int x = 7;
  glob_ptr = &x; // expected-error {{storing a pointer or container that may hold a pointer to 'x' into 'glob_ptr', which outlives it, under profile 'std::invalidation'}}
  glob_ptr = const_cast<int *>(&static_cast<const int &>(k + 1)); // expected-error {{storing a pointer or container that may hold a pointer to a temporary object into 'glob_ptr', which outlives it}}
  glob_ptr = &glob;
  glob_ptr = p1;
  glob_ptr = new int{9};
}

// A static local's initializer
void static_local() {
  int x = 0;
  static int *sp = &x; // expected-error {{storing a pointer or container that may hold a pointer to 'x' into 'sp', which outlives it}}
}

// Members of *this: member initializers, default member initializers, and
// assignments in member functions
struct Holder {
  int *p;
  int *q = &glob;
  Holder(int x) : p(&x) {} // expected-error {{storing a pointer or container that may hold a pointer to 'x' into member 'p', which outlives it}}
  Holder(int *r, int) : p(r) {}
  void set_local() {
    int y = 0;
    p = &y; // expected-error {{storing a pointer or container that may hold a pointer to 'y' into member 'p', which outlives it}}
  }
  void set_parameter(int *r) { p = r; }
};

// What a parameter designates: through a pointer, a reference, and a member
void pointer_out(int **out) {
  int x = 0;
  *out = &x; // expected-error {{storing a pointer or container that may hold a pointer to 'x' into an object reached through 'out', which outlives it}}
}
void reference_out(int *&out) {
  int x = 0;
  out = &x; // expected-error {{storing a pointer or container that may hold a pointer to 'x' into an object reached through 'out', which outlives it}}
}
void member_out(Node *n) {
  int x = 0;
  n->p = &x; // expected-error {{storing a pointer or container that may hold a pointer to 'x' into an object reached through 'n', which outlives it}}
}

// An object loaded through a parameter
void loaded_out(int ***out) {
  int x = 0;
  **out = &x; // expected-error {{storing a pointer or container that may hold a pointer to 'x' into an object reached through 'out', which outlives it}}
}

// A variable a lambda captures by reference
void captured() {
  int *p = nullptr;
  auto set = [&p] {
    int y = 0;
    p = &y; // expected-error {{storing a pointer or container that may hold a pointer to 'y' into 'p', which outlives it}}
  };
  set();
}

// Locals, their members, and objects the body allocated may hold pointers to
// locals
void local_memory() {
  int x = 0;
  int *p;
  p = &x;
  Node n;
  n.p = &x;
  int **h = new int *;
  *h = &x;
  delete h;
}

// A pointer whose object already ended is a use first
void dead_value() {
  int *p;
  {
    int x = 0;
    p = &x;
  } // expected-note {{lifetime of 'x' ends here}}
  glob_ptr = p; // expected-error {{use of a value bound to 'x' after its lifetime ended on every path}}
}
