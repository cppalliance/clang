======================
C++ Profiles Framework
======================

.. contents::
   :depth: 2
   :local:


Introduction
============

The C++ Profiles framework (`P3589R2
<https://open-std.org/JTC1/SC22/WG21/docs/papers/2025/p3589r2.pdf>`_) lets a
translation unit opt into additional language restrictions called *profiles*.
A profile is a named set of rules enforced by the compiler, each formulated
to keep the program free of a certain class of problems -- for example, use
of uninitialized memory.  Three attributes control it:

- ``[[profiles::enforce(...)]]`` requests enforcement of one or more profiles
  for the translation unit.
- ``[[profiles::suppress(...)]]`` locally exempts a declaration or statement
  from an enforced profile, or from a single rule of it.
- ``[[profiles::require(profile-designator-list)]]`` on a module import
  verifies that the imported module advertises the named profiles.

Profiles do not change the meaning of well-formed programs with no undefined
behavior.  Their effects are conceptually applied only after translation
phase 7: a profile cannot change the outcome of overload resolution or
template instantiation, and it is not possible to SFINAE on a profile
violation.  A rule that needs a declaration, a completed class or
constructor, or whole-function analysis is applied once per template
instantiation and never to an uninstantiated template.  A rule checked at a
single expression is applied to a template as written when the expression
does not depend on the template's parameters, and once per instantiation
otherwise (see :doc:`ProfilesFrameworkInternals`).

Profile names are open-ended: standard (``std::``-prefixed),
implementation-defined, and third-party profiles are all requested with the
same syntax, and enforcing a profile the implementation does not know is not
an error -- it simply has no rules to enforce.  The feature is experimental:
attribute spellings, rule names, and diagnostics may change.


Usage
=====

The framework is gated on the C++-only ``-fprofiles`` flag, which defaults to
off; ``-fprofiles-enforce=`` (see `Enforcing Profiles`_) implies it:

.. code-block:: console

   clang++ -std=c++23 -fprofiles example.cpp
   clang++ -std=c++23 -fprofiles-enforce=std::safety example.cpp

Despite the similar spelling, the ``-fprofiles`` family of flags is
unrelated to the ``-fprofile-*`` profile-guided-optimization and coverage
options.

The attributes accept both the ``[[profiles::name(...)]]`` and the
``[[using profiles: name(...)]]`` spelling and always require an argument
clause; see the :doc:`AttributeReference` for each attribute's reference
entry.

Without ``-fprofiles`` the attributes are ignored with a warning, and their
argument clauses are not checked against the P3589R2 grammar -- like any
standard attribute the implementation does not act on, an arbitrary
balanced-token argument clause is accepted.  Code annotated for a
profiles-enabled build therefore still compiles (modulo the warning) with the
feature off, and no profile rule ever fires.


Enforcing Profiles
==================

``[[profiles::enforce(profile-designator-list)]]`` requests enforcement of
the named profiles for the remainder of the translation unit -- everything
after the attribute; code before it, such as a global module fragment, is
not checked.  It may appear only on an *empty-declaration* that precedes
every other declaration at translation-unit scope, or on a
*module-declaration* (see `Profiles and Modules`_).  A module-declaration
itself does not count as a preceding declaration, nor does the implicit
import of the interface that a ``module M;`` implementation unit performs,
so an implementation unit may open with its own empty-declaration enforce:

.. code-block:: c++

   [[profiles::enforce(std::safety)]];
   [[profiles::enforce(vendor::hardened(fortify: 3))]];  // designator arguments

   #include <my/lib.h>

   int main() { /* ... */ }

A *profile-designator* is a profile name -- one or more identifiers joined
by ``::`` -- optionally followed by a parenthesized argument list.  The
arguments are not subject to name lookup; their interpretation is up to the
profile.  Repeating an
enforcement with the same designator is allowed and has no effect, but
requesting the same profile with a different designator is an error, as is an
enforcement placed after another declaration:

.. code-block:: c++

   [[profiles::enforce(vendor::hardened(fortify: 3))]];
   [[profiles::enforce(vendor::hardened(fortify: 3))]];  // OK: no effect
   [[profiles::enforce(vendor::hardened(fortify: 2))]];  // error: same profile,
                                                         // different designator
   int x;
   [[profiles::enforce(std::safety)]];  // error: does not precede 'x'

The same enforcement can be requested from the command line.
``-fprofiles-enforce=`` takes a comma-separated list of profile *names* (no
designator arguments) and may be repeated; it implies ``-fprofiles``, and
``-fno-profiles`` disables the framework together with any enforcement
requested this way:

.. code-block:: console

   clang++ -std=c++23 -fprofiles-enforce=std::safety,acme::hardened example.cpp

A command-line enforcement covers the entire translation unit -- there is no
attribute for code to precede, so a global module fragment is checked too --
and otherwise behaves like an enforcement written first in the source:
repeating it in source has no effect, a designator that names the same
profile with arguments is the mismatch error above (the note names the
option), and other profiles may be enforced in source alongside it.  As in
source, a name the implementation does not know is accepted and enforces
nothing; only the spelling is checked (identifiers joined by ``::``).  The
enforcement is local to the translation unit it is given to (see `Profiles
and Modules`_).


Suppressing Enforcement
=======================

``[[profiles::suppress(profile-name)]]`` on a declaration or statement
exempts it from the named profile's rules.  An optional ``rule:`` argument
narrows the suppression to a single named rule, and an optional
``justification:`` argument (a string literal) records why the suppression is
there:

.. code-block:: c++

   [[profiles::enforce(std::safety)]];

   void fill(char *buf, int n);

   int main() {
     [[profiles::suppress(std::safety,
                          rule: "some_rule",
                          justification: "buffer is filled in by fill()")]]
     char buffer[1024];
     fill(buffer, 1024);
   }

A profile name the implementation does not know designates a profile with no
rules, and a ``rule:`` argument that names no rule of its profile suppresses
nothing.  ``-Wunknown-profiles`` warns about such a ``rule:`` of a profile
Clang implements, and about a profile name in an ``enforce`` or ``suppress``
attribute that is close to the name of one it implements.

A suppression covers exactly the tokens of the declaration or statement it
appertains to, nothing more; P3589R2 calls this token range the
suppression's *dominion*.  The declarator-id position works too: on a
function definition it covers the whole definition, mem-initializers and
body included, for free functions, inline members, and out-of-line
definitions alike (the attribute must be on the *definition*; one written
on a previous declaration does not carry over):

.. code-block:: c++

   void legacy_code [[profiles::suppress(std::safety)]] () { /* exempt */ }

For a variable declaration the covered tokens include the initializer, so
violations inside the initializer are silenced; but the variable is *not*
marked as exempt at later uses, which appear in other declarations or
statements and are checked normally:

.. code-block:: c++

   [[profiles::suppress(std::safety)]] int x;  // declaration-site rules
                                               // suppressed for this decl
   int y = x;  // uses of 'x' elsewhere are checked normally

In a declaration declaring multiple declarators, a suppression written on one
declarator covers that declarator only -- its declarator-id through the end
of its initializer -- never its siblings; a suppression written in the
declaration's prefix covers every declarator.

To exempt an object from a profile's checks everywhere it is used, a profile
must provide its own per-object, decl-scoped marker attribute.


.. _profiles-diagnostic-groups:

Diagnostic Groups
=================

Every profile rule's diagnostic belongs to the diagnostic group
``-Wprofile-<profile>-<rule>``, nested in ``-Wprofile-<profile>`` and, with
every other profile, in ``-Wprofiles``; the group name lowercases the
profile and rule names and spells ``::``, ``_``, and ``.`` as ``-`` (a rule
``no_reinterpret`` of a profile ``acme::type`` is
``-Wprofile-acme-type-no-reinterpret``).  The group name only spells the
names: an attribute or ``-fprofiles-enforce=`` designates a profile, and a
``rule:`` argument a rule of it, by its exact name.  Enforcement and
suppression are expressed through these groups, so the ordinary diagnostic
controls apply to profile rules as well:

- A violation message ends in its group name, ``[-Wprofile-...]``, unless
  ``-fno-diagnostics-show-option`` is given.
- ``-Wprofile-<profile>`` or ``-Wprofile-<profile>-<rule>`` reports the
  rules as *warnings* without any enforcement, and ``-Werror=profile-...``
  as errors; ``-Weverything`` does not enable them.
- ``#pragma clang diagnostic ignored|warning|error "-Wprofile-..."``, with
  ``push`` and ``pop``, changes the severity of a rule that an enforcement
  or a ``-W`` option has enabled, for the rest of the file; a pragma alone
  does not enable a profile's checks.  ``-Weverything``, as an option or a
  pragma, never touches a rule.
- ``--warning-suppression-mappings`` exempts the listed paths from a
  ``-fprofiles-enforce=`` enforcement, not from one written in source.
- A ``-W`` option previews compile-time rules only; it never emits runtime
  checks (see `Runtime-Checked Rules`_).

``-Wno-profiles`` (or a narrower ``-Wno-profile-...``) does not disable an
enforcement; a violation stays an error under ``-w`` as well, and
``-Wno-error=profile-...`` has no effect on an enforced rule.  A
``#pragma clang diagnostic push`` before an enforcement and ``pop`` after it
leave the enforcement in place.


System Headers
==============

As a temporary stopgap until ``[[profiles::exempt]]`` is implemented (see
`Not Yet Implemented`_), code originating in a *system header* is exempt
from profile enforcement.  The exemption is on by default, so enforcing a
profile does not report violations inside the standard library and the
other system headers a translation unit includes.  Pass
``-fno-profiles-exempt-system-headers`` to disable it and enforce profiles
in system-header code as well (spec-exact behavior).


Profiles and Modules
====================

A module interface advertises the profiles it enforces through
``[[profiles::enforce]]`` on its module-declaration, and importers can insist
on that advertisement with
``[[profiles::require(profile-designator-list)]]``, which may appear only on
a module-import-declaration.  Each listed designator must be advertised with
exactly the same spelling, arguments included; each one that is not is
diagnosed individually:

.. code-block:: c++

   // M.cppm
   export module M
       [[profiles::enforce(std::safety, vendor::hardened(fortify: 3))]];

   // user.cpp
   import M [[profiles::require(std::safety)]];        // OK: M advertises it
   import M [[profiles::require(
       std::safety, vendor::hardened(fortify: 3))]];   // OK: exact spellings
   import M [[profiles::require(vendor::hardened)]];   // error: not the
                                                       // advertised spelling
   import N [[profiles::require(std::safety)]];        // error unless N
                                                       // advertises it too

``[[profiles::require]]`` only verifies the advertisement; importing an
enforcing module does **not** enforce its profiles in the importer.
Enforcement is always explicit and local.  A module's own code keeps the
module's enforcement wherever it is used: a template or inline function
from an enforcing module is checked -- and gets its runtime checks -- when
it is instantiated or emitted in a non-enforcing importer, and code from a
non-enforcing module is not checked in an enforcing importer.  (A
module-map module under ``-fmodules`` has no enforcement of its own and
takes the importer's ``-fprofiles-enforce=``.)  A header unit participates the
same way: an ``[[profiles::enforce(...)]];`` empty-declaration in the header
is exported by the corresponding header unit and validated by
``[[profiles::require]]`` on its import.

``-fprofiles`` does not have to be uniform across a build: a module built
without the flag imports fine into a profiles-enabled compile -- it simply
advertises no profiles, so a ``[[profiles::require]]`` on the import reports
the profile as not enforced -- and an enforcing module loads fine into a
compile with the feature off.  A PCH is stricter (like other compatible
language options, it must be built with the same ``-fprofiles`` and
``-fprofiles-enforce=`` settings as its consumer).

Enforcement on a module interface extends to the module's implementation
units:

- A non-partition implementation unit (``module M;``) inherits the
  interface's enforcements automatically.
- A partition implementation unit (``module M:P;``) is not guaranteed to
  inherit them (see :ref:`profiles-known-gaps`): repeat the
  ``[[profiles::enforce]]`` there.

``-fprofiles-enforce=`` is local to the translation unit it is given to: a
module interface or header unit built with it advertises nothing for
``[[profiles::require]]``, and an implementation unit does not inherit it --
each unit that is to be enforced is given the option.  It does count as the
unit's enforcement for redeclaration compatibility (below).

A declaration and its redeclarations must appear under mutually *compatible*
profiles (P3589R2 [decl.attr.enforce]p5): redeclaring an entity from a module
or header unit that was compiled without a compatible profile is diagnosed.
Two profiles are compatible when they have the same name -- here, unlike
``[[profiles::require]]``'s exact designator matching, arguments configure a
profile without changing its identity -- and all standard ``std::`` profiles
are mutually compatible.


Runtime-Checked Rules
=====================

P3589R2 anticipates profiles with *dynamic semantics*: rules enforced by a
runtime check in the generated code rather than by a compile-time diagnostic
(§1.1, §2.2.2).  Enforcing such a profile makes the compiler emit the
checks, and a failed check *traps* -- deterministically stopping the program
(typically ``SIGILL``) before the guarded operation executes.  There is no
handler library, no runtime error message, and no way to continue past a
failed check.  When debug info is enabled, the trap's debug location carries
a message naming the violated profile, which debuggers display.  At ``-O0``
every check site gets its own trap instruction with an exact source
location; optimized builds merge a function's profile trap blocks, like
UBSan's trap mode.

Behavior of a runtime check:

- **Enforcement only.**  A runtime check is emitted only under an
  enforcement -- ``[[profiles::enforce]]`` or ``-fprofiles-enforce=``.
  Enabling a trap rule's diagnostic group with ``-W`` does nothing: an
  option can preview a compile-time rule but never instruments code.
- **Suppression applies identically.**  ``[[profiles::suppress]]`` removes a
  runtime check under the same dominion rule as a compile-time diagnostic: a
  suppression around a use site does not silence checks in a default member
  initializer or default argument emitted there -- those belong to the
  member's or parameter's construct, so suppress on the member or parameter
  instead.  The corners where a suppression's recorded dominion departs from
  its construct's tokens are listed in :ref:`profiles-known-gaps`.
- **System-header exemption.**  As for compile-time rules, code originating
  in a system header gets no checks by default (see `System Headers`_).
- **Sanitizer independence.**  The checks are emitted regardless of
  sanitizer configuration: a sanitizer guarding the same operation
  instruments it twice (redundant, never wrong), and no sanitizer facility
  (ignorelists, ``__attribute__((no_sanitize))``, hot cutoffs) can disable a
  profile's check.
- **Per-unit enforcement.**  A check is emitted exactly when the
  translation unit *whose tokens the code is* enforces the profile there.
  An inline function defined in a textual header is therefore compiled with
  checks in enforcing TUs and without them elsewhere, and the linker keeps
  one copy arbitrarily -- as when mixing sanitized and unsanitized TUs.
  Code from a named module keeps the module's own enforcement: it is
  checked wherever it is emitted if the module interface enforced the
  profile, and not otherwise, whatever the importing TU enforces (see
  `Profiles and Modules`_).

No real profile with runtime-checked rules ships yet; the in-tree pilot rule
(``test::arith`` / ``zero_divide``, which traps on integer division or
remainder by a runtime zero) exists to exercise the machinery and is inert
outside the test suite (see `Test Profiles`_).  Trap emission and the
pilot's known blind spots are described in :doc:`ProfilesFrameworkInternals`.


The ``std::invalidation`` Profile
=================================

``std::invalidation`` is the invalidation profile proposed by Bjarne
Stroustrup's draft paper "An invalidation profile" (October 2026, without a
paper number; *the invalidation draft*), a restatement of "Profile
invalidation -- eliminating dangling pointers" (`P3446R0
<https://open-std.org/JTC1/SC22/WG21/docs/papers/2024/p3446r0.pdf>`_).  The
invalidation draft's guarantee: **a pointer can be dereferenced only if it
points to an existing object**, where a pointer is anything that refers
directly to an object -- a built-in pointer, a reference, an iterator, or a
class that contains one.

Clang implements the profile for built-in pointers and references.  A flow
analysis of each function body follows the objects every pointer and
reference may designate, with every branch considered taken (the
invalidation draft §2), and diagnoses a use of a pointer or reference after
its object ended.  Code no path reaches -- after a ``return``, a call to a
``[[noreturn]]`` function, or an endless loop -- is analyzed as well, from
the state at the function's entry (the invalidation draft §6 rejects a
``return`` that follows another).  Each rule has a name, so it can be
suppressed individually with ``[[profiles::suppress(std::invalidation,
rule: "name")]]`` (see `Suppressing Enforcement`_):

======================== ====================================================
Rule                     Diagnoses
======================== ====================================================
``use_after_delete``     A use of a pointer or reference after a ``delete``,
                         a deallocation function, a destructor call, or a
                         placement ``new`` ended its object.
``use_after_scope``      A use of a pointer or reference after its object's
                         scope or full-expression ended.
``dangling_return``      A ``return`` or ``throw`` of a pointer or reference
                         that may designate an object of the function.
``dangling_store``       A store of a pointer or reference that may
                         designate an object of the function into memory
                         that outlives the function.
``too_complex``          A function beyond the limits of the analysis.
======================== ====================================================

The analysis runs on every function body Clang analyzes while the profile
is live -- enforced, or previewed with ``-Wprofile-std-invalidation`` (see
`Diagnostic Groups`_) -- including template instantiations, lambda bodies,
and bodies in system headers, whose violations the system-header exemption
then drops (see `System Headers`_).  It does not analyze coroutine bodies.

A function the analysis cannot handle is rejected rather than accepted
unchecked (rule ``too_complex``; P3446R0 §0: "reject hard-to-analyze code as
overly complex"): one whose control-flow graph has more than 4,000 blocks,
whose analysis needs more than 20,000 abstract memory locations or 50,000
pointer targets or does not settle within 64 visits of each block, or whose
control-flow graph Clang cannot build.  Nothing else in such a function is
diagnosed.  The ``-cc1`` option
``-fprofiles-invalidation-max-cfg-blocks=<n>`` changes the block limit, ``0``
removing it.


Uses of Dead Pointers
---------------------

A pointer or reference must not be used after its object was deleted or
destroyed (rule ``use_after_delete``; the invalidation draft §1, §2;
P3446R0 §1.2):

.. code-block:: c++

   void f(int x) {
     int *q = new int{8};
     delete q;
     *q = 9;               // error: deleted on every path
     int *p = new int{7};
     int *r = p;
     if (0 < x)
       delete p;
     *r = 10;              // error: deleted on some path
   }

An object ends at a ``delete`` or ``delete[]`` of a pointer to it, at a
``free`` or ``realloc`` of it, at a direct call of a global
``operator delete``, at an explicit destructor or pseudo-destructor call
(``p->~T()``), and at a placement ``new`` into its storage
(``new (p) T``), whose own result designates the new object.

Nor must it be used after its object's lifetime ended with its scope or its
full-expression (rule ``use_after_scope``; P3446R0 §1.3):

.. code-block:: c++

   void g(const int &n) {
     int *p = nullptr;
     {
       int x = 7;
       p = &x;
     }
     *p = 9;               // error: 'x' ended on every path
     const int *q = &static_cast<const int &>(n + 1);
     int v = *q;           // error: the temporary ended with its
                           // full-expression
   }

An automatic variable ends where control leaves its scope -- at the end of
its block, or at a ``return``, ``break``, ``continue``, or ``goto`` out of
it -- and a variable of a loop body at the end of each iteration.  A
temporary ends at the end of its full-expression, unless a reference binding
extends it to the reference's lifetime; whether a temporary of a range-based
``for`` loop's initializer is extended follows the language mode (C++23
extends all of them).  Entering an exception handler ends every automatic
object of its ``try`` block, which the exception left, and a handler's
exception object ends with the handler's variable.

The diagnostic says whether the object ended on every path reaching the use
or only on some, and a note names the event that ended it.  A *use* is:

- dereferencing a pointer: ``*p``, ``p->m``, ``p[i]``, ``p->*m``, or a
  member call through ``p->``;
- evaluating a reference, a reference member, or a reference binding of a
  structured binding;
- passing a pointer to a function, or binding a pointer variable to a
  reference parameter;
- returning or throwing a pointer or reference;
- storing a pointer into memory other than an automatic variable of the
  function.

Copying a pointer into an automatic variable, comparing it, and pointer
arithmetic are not uses, nor is the operand of a ``delete``-expression,
``free``, or ``realloc``.  Assigning a new value to a pointer makes it
usable again; a copy made before the object ended stays dead.


Pointers Leaving a Function
---------------------------

A pointer or reference that may designate an automatic object or a
temporary of the function must not be returned or thrown (rule
``dangling_return``; the invalidation draft §1; P3446R0 §1.3, §1.5):

.. code-block:: c++

   int *g(int *p, bool c) {
     int x = 7;
     if (c)
       return &x;          // error: may designate 'x'
     static int s;
     if (*p)
       return &s;          // OK: a static
     return p;             // OK: what the caller passed
   }

Nor may such a pointer be stored into memory that outlives the function
(rule ``dangling_store``; the invalidation draft §6; P3446R0 §1.3):

.. code-block:: c++

   int glob = 5;
   int *glob_ptr = nullptr;

   void f(int *p1) {
     int x = 7;
     glob_ptr = &x;        // error: 'x' will dangle
     glob_ptr = p1;        // OK: a pointer passed in
     glob_ptr = &glob;     // OK: a pointer to a static
   }

The memory that outlives the function is: a variable of static or thread
storage duration, a static local's initializer included; a member of
``*this``, member initializers and default member initializers included;
the object a parameter designates (``*out = &x`` through an ``int **out``,
or ``out = &x`` through an ``int *&out``); a variable a lambda captures; and
an object reached by loading a pointer from any of these.  Automatic
variables, their members, and objects the function allocated may hold any
pointer.

A pointer may leave the function -- returned, thrown, or stored -- when it
designates what a parameter designates, a variable of static or thread
storage duration, a string literal, an object allocated by ``new`` or
``malloc``, ``*this``, or an object reached by loading a pointer from any of
these.  It may not when it designates a local variable (a by-value
parameter included), a temporary, or a handler's exception object, on any
path.  A return or throw is checked where its value is complete, before the
temporaries of its full-expression end; a value whose object already ended
draws the use rules instead.


What the Analysis Follows
-------------------------

The analysis follows pointers held by automatic variables, by their members
and elements, and by the members of ``*this``, and pointers loaded through
other pointers (``**pp``, ``p->next``), including from the pointees of
parameters and from statics.  It does not follow a pointer through a
function call: a call's pointer or reference result designates an object
unrelated to the call's arguments, and no call other than the ones listed
above ends an object.  ``std::move``, ``std::forward``, ``std::addressof``,
``std::launder``, ``std::as_const``, ``std::forward_like``,
``std::move_if_noexcept``, and ``std::to_address`` pass their argument
through.  To the analysis, the elements of an array are one object, so
after ``delete a[0]`` a use of ``*a[1]`` is diagnosed, and so are the
objects one ``new``-expression allocates in different iterations of a loop.
:doc:`ProfilesFrameworkInternals` lists the profile's known gaps.


Test Profiles
=============

Clang also ships six ``test::`` profiles (``test::type_cast``,
``test::uninit_read``, ``test::cfg_hooks``, ``test::class_final``,
``test::ctor_final``, and ``test::arith``) that exist only to exercise the
framework in the test suite.  They are inert without an additional ``-cc1``-only flag; see
:doc:`ProfilesFrameworkInternals`.


Not Yet Implemented
===================

``[[profiles::exempt(...)]]`` (P3589R2 §1.1.6), which would exempt named
included source files from the enforcement of a profile, is not implemented;
the `System Headers`_ exemption stands in for it.
