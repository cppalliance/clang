// RUN: %clang_cc1 -fsyntax-only -verify -fprofiles -std=c++23 -fexceptions -fcxx-exceptions %s
// RUN: %clang_cc1 -fsyntax-only -verify=no-profiles -std=c++23 -fexceptions -fcxx-exceptions %s
// RUN: %clang_cc1 -fsyntax-only -verify -fprofiles -std=c++23 -fexceptions -fcxx-exceptions -DLEADING_ERROR %s
// RUN: %clang_cc1 -fsyntax-only -verify -fprofiles -std=c++23 -fexceptions -fcxx-exceptions -Wunreachable-code %s
// RUN: %clang_cc1 -fsyntax-only -verify -fprofiles -std=c++23 -fexceptions -fcxx-exceptions -w %s

// std::invalidation follows pointers stored in and loaded from memory:
// through pointers to pointers into locals, from the pointees of parameters
// and statics, and from the members of *this.

// no-profiles-warning@+1 {{'profiles::enforce' attribute ignored}}
[[profiles::enforce(std::invalidation)]];

#ifdef LEADING_ERROR
int leading_error = undeclared_identifier; // expected-error {{use of undeclared identifier 'undeclared_identifier'}}
#endif

void sink(int);

struct Node {
  int value;
  Node *next;
};

// A store through a pointer to a local pointer replaces the local's value
void store_through_pointer() {
  int x = 0;
  int *p = &x;
  int **pp = &p;
  *pp = new int;
  delete p; // expected-note {{deleted here}}
  **pp = 1; // expected-error {{use of a value bound to a dynamically allocated object after it was deleted on every path}}
}

// A store through a pointer that may point to either of two locals adds to
// both
void store_to_either(bool c) {
  int *a = new int;
  int *b = new int;
  int **pp = c ? &a : &b;
  *pp = new int;
  delete a; // expected-note {{deleted here}}
  *b = 1; // expected-error {{after it was deleted on some path}}
}

// Every load from a parameter's pointee designates the same object
void parameter_pointee(int **pp) {
  int *a = *pp;
  delete *pp; // expected-note {{deleted here}}
  *a = 1; // expected-error {{use of a value bound to an object reached through 'pp' after it was deleted on every path}}
}

// A member loaded through a parameter
void member_of_parameter(Node *head) {
  Node *n = head->next;
  delete head->next; // expected-note {{deleted here}}
  n->value = 1; // expected-error {{use of a value bound to an object reached through 'head' after it was deleted on every path}}
}

// Walking a list never ends an object
int walk(Node *head) {
  int sum = 0;
  for (Node *n = head; n; n = n->next)
    sum += n->value;
  return sum;
}

// A static's pointee
int *global;
void static_pointee() {
  int *p = global;
  delete global; // expected-note {{deleted here}}
  *p = 1; // expected-error {{use of a value bound to an object reached through 'global' after it was deleted on every path}}
}

// A member of *this holds its entry value until a store replaces it
struct Holder {
  int *m;
  int *n;

  void deleted_member() {
    delete m; // expected-note {{deleted here}}
    *m = 1; // expected-error {{use of a value bound to an object reached through 'm' after it was deleted on every path}}
  }

  void copy_of_member() {
    int *q = m;
    delete q; // expected-note {{deleted here}}
    sink(*m); // expected-error {{use of a value bound to an object reached through 'm' after it was deleted on every path}}
  }

  void replaced_member() {
    delete m;
    m = new int;
    *m = 2;
  }

  // A constructor's member holds its member initializer's value
  Holder(int *p) : m(p), n(nullptr) {
    delete m; // expected-note {{deleted here}}
    *m = 3; // expected-error {{use of a value bound to an object reached through 'p' after it was deleted on every path}}
  }

  // A constructor's member without a member initializer holds nothing
  Holder() {
    delete m;
    *m = 4;
  }
};

// A member of a base class holds its entry value in a derived class's
// constructor
struct Derived : Holder {
  Derived() {
    delete m; // expected-note {{deleted here}}
    *m = 5; // expected-error {{use of a value bound to an object reached through 'm' after it was deleted on every path}}
  }
};

// Past three loads, a chain designates its deepest load somewhere
void deep_chain(Node *head) {
  Node *n = head;
  for (int i = 0; i < 8; ++i)
    n = n->next;
  delete n; // expected-note {{deleted here}}
  head->next->next->next->next->value = 1; // expected-error {{use of a value bound to an object reached through 'head' after it was deleted on every path}}
}
