================================
C++ Profiles Framework Internals
================================

.. contents::
   :depth: 2
   :local:


This document describes the implementation of the C++ Profiles framework
(`P3589R2 <https://open-std.org/JTC1/SC22/WG21/docs/papers/2025/p3589r2.pdf>`_)
for Clang contributors -- in particular, how to add a new profile.  For
user-facing documentation of the feature, see :doc:`ProfilesFramework`.


Architecture
============

The framework is profile-agnostic.  Profile names are opaque strings and
there is no central registry: a profile is "enforced" simply because the user
wrote ``[[profiles::enforce(name)]]``, and each rule within a profile is just
a string identifier that ``[[profiles::suppress(name, rule: "...")]]`` can
target.  ``SemaProfiles`` owns all the bookkeeping -- attribute parsing and
placement checking, enforcement tracking, suppression scoping, template
instantiation, module propagation, and PCH/BMI serialization -- so a profile
implementation consists only of its diagnostics plus calls to the framework
at its semantic check sites.

The enforced-profile list itself is stored on the ``ASTContext`` (recorded
through ``addEnforcedProfile``; queried through ``isProfileEnforced`` /
``getProfileEnforcement`` / ``enforced_profiles``) rather than on ``Sema``:
the ASTReader restores a PCH's ``ENFORCED_PROFILES`` records directly into
it, so a consumer that never sees a Sema -- e.g. code generation directly
from an AST file -- observes the same list.  The list answers the
whole-unit questions: what the unit advertises and ``[[profiles::require]]``
validates, designator mismatches, redeclaration compatibility, and, joined
with the imported module units' recorded dominions, the enforcement half of
a profile's liveness.  *Where* a rule is enforced is the
diagnostics engine's question: ``SemaProfiles::addProfileEnforcement``
records the enforcement into the list and maps the profile's rule
diagnostics to errors from the attribute to the end of the translation unit,
and ``ASTContext::isProfileRuleActiveAt`` -- the positional rung of every
violation gate -- asks whether the rule's diagnostic is mapped at the check
site and the site is not system-header-exempt
(``isProfileExemptSystemHeaderLoc``).  See `Enforcement and Suppression
State`_.

``-fprofiles-enforce=`` is the second Sema-free seed: the ``ASTContext``
constructor records each name in ``LangOptions::ProfilesEnforce`` with an
invalid location and maps its rule diagnostics in the initial diagnostic
state, which covers the whole translation unit.  The constructor is the one
point every consumer passes through -- a source compile, a PCH or BMI
build, code generation from an AST file.  ``CompilerInvocation`` validates
the names against the profile-name production only
(``profiles::isValidProfileName``), sorts and dedups the list, and sets
``LangOptions::Profiles`` when it is non-empty.

Profile-rule diagnostics are defined with the ``ProfileRule`` diagnostic
class rather than plain ``Error``.  A rule diagnostic is a *latent*
``Warning``-class diagnostic (``Latent`` in ``Diagnostic.td``): it belongs to
a diagnostic group (an ``Error`` cannot), is ignored until an enforcement or
its group maps it, is left alone by ``-Weverything``, and once mapped to an
error is a genuine error that ``-w`` does not silence.  The ``Warning``
class also marks it SFINAE-suppressed:
violations do not count as substitution failures and cannot change overload
resolution, but selected specializations replay them when actually used.
Every named rule has its own group, a ``ProfileRuleGroup`` record nested
in its profile's ``ProfileGroup`` record under ``-Wprofiles``; a rule-less
diagnostic sits directly in the profile's group.  The records carry the
profile and rule names and are the profiles registry:
``profiles::getProfileDiagGroupName`` resolves a name to its group by exact
match, and the ``-W`` name, ``profile-<profile>-<rule>``, is spelled from
the names by TableGen and identifies nothing.  The framework passes the
profile name as ``%0``:

.. code-block:: text

   def err_profile_type_cast_reinterpret : ProfileRule<
     "'reinterpret_cast' is unsafe under profile '%0'",
     ProfileTestTypeCastReinterpretCast>;

Every rule is checked at a *check site* behind one gate, in one of two
hosts.  A Sema check site -- an expression or declaration site, or the
class-completion or constructor-finalization *funnel* -- calls
``SemaProfiles::shouldEmitProfileViolation`` and emits a ``ProfileRule``
diagnostic; a CodeGen check site calls
``CodeGenFunction::EmitProfileRuntimeCheck`` and emits a runtime check.  A
rule that needs whole-function analysis rides the uninitialized-variables
analysis as a row of the ``CFGProfiles`` table, the framework's one
table-driven extension point, whose reporter and hooks call the same Sema
gate.  The gate's first rung is the profile's *liveness*: a profile is live
when it is enforced by this unit or an imported module unit, or a rule
diagnostic of it is enabled by a command-line option (`Enforcement and
Suppression State`_); the rungs after it decide per site.


Adding a Profile
================

Every profile follows the same recipe:

1. Define the diagnostics: a ``ProfileRule`` in ``DiagnosticSemaKinds.td``
   for a compile-time rule, or a ``Trap`` in ``DiagnosticTrapKinds.td`` for
   a runtime-checked rule, in the rule's diagnostic group
   (``DiagnosticGroups.td``: a new profile adds a ``ProfileGroup``, and a
   ``ProfileRuleGroup`` per named rule, under ``Profiles``; the records
   register its names).
2. Pick each rule's host.  A rule decided where Sema knows the fact is a
   Sema check site -- an expression site, a declaration site, the
   class-completion funnel, or the constructor-finalization funnel (`Check
   Sites`_) -- gated by ``shouldEmitProfileViolation("my::profile",
   diag::..., Loc, D)`` before its diagnostic; a rule that needs
   whole-function analysis is a row in the ``CFGProfiles`` table (`CFG
   Riders`_); a rule enforced by instrumenting the generated code is a
   CodeGen check site calling ``EmitProfileRuntimeCheck`` (`Runtime Check
   Sites`_).
3. Add tests; a test-only profile must be named under ``test::`` (see `Test
   Profiles`_).

Enforcement, suppression, liveness, module propagation, and serialization
then work without further profile-specific code.


Check Sites
===========

A Sema check site is a gate and a diagnostic:

.. code-block:: c++

   if (Profiles().shouldEmitProfileViolation("my::profile",
                                             diag::err_my_profile_rule, Loc))
     Diag(Loc, diag::err_my_profile_rule) << "my::profile";

The gate is ``SemaProfiles::shouldEmitProfileViolation``, whose rungs run
in order: the profile is live (`Enforcement and Suppression State`_); the
rule's diagnostic is mapped at ``Loc`` and ``Loc`` is not
system-header-exempt (``ASTContext::isProfileRuleActiveAt``, the positional
rung, which CodeGen's runtime checks run as is); the declaration passed as
``D`` is not templated; and the site is not in an unevaluated or discarded
context (a post-parse site, which has no evaluation context of its own,
skips these two).  Every check site in either host goes through that one
gate.  An entry point that does work before its first gate -- collecting
facts, walking an initializer -- hoists the liveness rung as its first
statement, ``if (!Profiles().isProfileLive("my::profile")) return;``, so a
profile that is not live costs nothing.  ``test::type_cast`` (an expression
site), ``test::class_final`` (the class-completion funnel), and
``test::ctor_final`` (the constructor-finalization funnel) are the in-tree
pilots.

Inside a template, a profile rule is checked on phase-7 entities only where
it depends on a declaration, a completed class or constructor, or a function
body: those checks pass their ``Decl`` (or run from the post-parse dispatch)
and fire once per instantiation, never on a template pattern -- the gate's
templated-declaration rung and the CFG dispatch's dependent-context skip
enforce it.  An expression-level check has no such anchor: it fires on the
pattern for an operand that is not instantiation-dependent (TreeTransform
reuses such a node, so an instantiation could not re-check it) and once per
instantiation for a dependent operand, which is rebuilt there; each such
check site defers in a dependent context from its own wrapper.  A
non-dependent operand that is rebuilt anyway -- a call, or an operand that
names a parameter or a sibling that changed -- is reported again at that
instantiation, with the ``in instantiation of ...`` note; an operand the
instantiation reuses is not.  The pattern-time half is the one place the
framework departs from P3589R2 §1.1's "as-if after phase 7" model, in
exchange for reuse-proof diagnostics.  ``test::type_cast`` follows the
expression policy exactly: a ``reinterpret_cast`` of a non-dependent operand
fires at the definition, of a dependent operand once per instantiation.

Funnels
-------

An *expression site* is reached while an expression is built
(``test::type_cast`` in ``Sema::BuildCXXNamedCast``).  It has no declaration
to anchor the templated-declaration rung, so its own wrapper defers in a
dependent context and it follows the expression policy above.

A *declaration site* is reached while a declaration is acted on.  It passes
the declaration as the gate's ``D``, so it fires once per instantiation and
never on a template pattern.

*Class completion* is
``SemaProfiles::checkProfileViolationsAtClassFinalization``, run from
``Sema::CheckCompletedCXXClass``, the single function every
class-completion path funnels through (parsing, template instantiation,
lambda completion).  The wrapper filters out dependent classes (the checks
re-fire on each instantiation), invalid ones, and lambdas, and calls every
profile's class-completion check in turn; adding a profile is one call
there plus the check itself.  Class completion runs *before any constructor
body or member-initializer list has been parsed*, so a class-completion
check must not inspect a constructor's ``inits()``.

*Constructor finalization* is
``SemaProfiles::checkProfileViolationsAtConstructorFinalization``, run from
the three functions every user-provided constructor definition funnels
through -- ``ActOnMemInitializers``, ``ActOnDefaultCtorInitializers``, and
``SetDeclDefaulted`` (an out-of-line ``= default``) -- including
instantiation, with ``inits()`` fully populated.  The wrapper filters out
dependent constructors, invalid ones, and delegating constructors (which
leave member initialization to their target) and calls every profile's
constructor check in turn.  An out-of-line ``= default`` copy or move
constructor arrives here like any other; a check that must not see one
filters for itself, as does any filter that is one profile's policy rather
than the funnel's contract.  Each check gates its diagnostics on
``shouldEmitProfileViolation`` with the finalized declaration and its
location.  Rules that depend on what a constructor initializes belong at
this funnel; rules that need flow analysis are CFG riders.


CFG Riders
==========

A *CFG rider* is a rule that needs whole-function analysis and rides Clang's
uninitialized-variables analysis as a row of the ``CFGProfiles`` table, the
framework's one table-driven extension point.  The analysis owns the small
opt-in table of the profiles that ride it, one row per profile (profile
name, diagnostic); the framework never learns the profile's name.
``test::uninit_read`` is the in-tree example:

.. code-block:: c++

   constexpr CFGProfileEntry CFGProfiles[] = {
       {"my::profile", diag::err_my_profile_rule},
   };

The analysis's diagnostic reporter walks the live rows calling the single
gate as ``shouldEmitProfileViolation(Name, DiagID, Loc, /*D=*/nullptr,
/*PostParse=*/true)`` per use site, emitting the entry's diagnostic (and
skipping the default warning) when it returns true; the use site's location
finds the suppression dominion it lies in, so the post-parse site needs no
suppression sources of its own.

A row may additionally install up to three optional hooks; a null column
costs nothing:

- ``VarExempt`` -- a per-variable exemption consulted once per variable,
  before either reporter arm; an exempting row takes no part in that
  variable's diagnosis.  The hook must not emit.
- ``ConfigureCFG`` -- adds the row's extra always-add statement classes to
  the CFG build options; both analysis paths apply it, so they build the
  same CFG shape.
- ``ExtraPass`` -- a whole-function pass run on both analysis paths after
  the uninitialized-variables reporter has flushed.  It owns its rules and
  diagnostics, gating each check site through
  ``shouldEmitProfileViolation``, and receives its row so the profile's
  identity keeps flowing from the table.

A row whose diagnostic is ``0`` takes no part in the uninitialized-read
reporter and rides the analysis for its hooks alone -- an ``ExtraPass`` that
owns every diagnostic of its profile.

An ``ExtraPass`` must tolerate both CFG shapes the dispatch points can
build: the non-linearized shape (the base always-add classes plus whatever
the live rows' ``ConfigureCFG`` hooks add) and the fully linearized
shape (another analysis in the same run forced ``setAllAlwaysAdd``, which
adds arbitrary extra elements).  A pass's extraction arms may therefore only
match always-add classes or unconditional CFG elements: an element class
that is neither is present in one shape and absent in the other, so matching
it would produce diagnostics on one path only.  ``test::cfg_hooks`` is the
in-tree pilot for the hook columns.

Profile rules are errors, so the pass must also run where the warning
pipeline is skipped.  ``AnalysisBasedWarnings::hasLiveCFGProfile()``
gates those paths: after an uncompilable TU error, and when warnings are
disabled for the declaration (``-w``, or a system-header declaration under
``-fno-profiles-exempt-system-headers``), the per-function dispatch runs
``runProfileOnlyCFGAnalysis`` instead of skipping -- the same analysis with
the reporter in ``ProfileOnly`` mode, so an ordinary warning the error or
flag is meant to silence cannot resurface.  The CFG builder and the riders
assume a well-formed AST, which the warning pipeline ensures by analyzing no
body after an error; ``isProfileCFGAnalyzableBody`` keeps that assumption on
these paths by skipping a body an error may have left malformed (see
`Known Gaps`_).  ``Sema::ActOnFinishFunctionBody``
likewise keeps running per-function analysis after a TU error when such a
profile is live; without this, the first error would disable the profile for
every later function.


Runtime Check Sites
===================

A CodeGen check site is for a rule whose enforcement means emitting a
*runtime check* during code generation rather than a compile-time diagnostic
-- P3589R2 sanctions
dynamic semantics for profiles (a profile "may have an effect on the runtime
behavior of a program", e.g. bound checking, §1.1/§2.2.2).  The entire
profile implementation is one call at the check site, naming the profile
and a trap diagnostic (``Trap`` class, ``DiagnosticTrapKinds.td``, category
"C++ Profiles") whose group identifies the rule, and passing the check's
"no violation" predicate as a lazily-invoked builder.  The site
guards on its own applicability conditions; the integer div/rem site is the
in-tree pilot:

.. code-block:: c++

   if (Ops.Ty->isIntegerType() && Ops.mayHaveIntegerDivisionByZero())
     CGF.EmitProfileRuntimeCheck(
         "test::arith", diag::trap_profile_zero_divide, Ops.E->getExprLoc(),
         [&] {
           return Builder.CreateICmpNE(
               Ops.RHS, llvm::Constant::getNullValue(Ops.RHS->getType()));
         });

``EmitProfileRuntimeCheck`` checks that the profile is enforced by this
unit or by an imported module unit whose code is emitted here under its own
enforcement (``ASTContext::isProfileEnforcedByAnyUnit``: a diagnostic
option can preview a compile-time rule; only an enforcement instruments
code) and that the rule
is enforced and not suppressed at the check site and the site is not in an
exempt system header (``ASTContext::isProfileRuleActiveAt``: the trap
diagnostic's mapping at that location, so a body deserialized from an AST
file is decided by the state its own unit recorded, and an NSDMI or default
argument by its member's or parameter's dominion wherever it is emitted).
Only when the
check is active does it invoke the builder for the predicate, so an inactive
site emits no IR, and then emits a conditional branch to a trap block
(``SanitizerHandler::ProfileViolation``).  Unevaluated operands and
discarded statements are never emitted at all, so the Sema-side gates for
those contexts need no CodeGen counterpart.

Failure semantics are trap-only: ``llvm.ubsantrap`` with the handler's own
immediate, no handler call, no runtime library.  That is forced rather than
merely chosen -- enforcement is declared *in source*, so the driver cannot
see it and no runtime support library can be auto-linked.  Under the default
``-fsanitize-debug-trap-reasons=detailed`` with debug info enabled, the
trap's debug location carries the rule's trap diagnostic naming the
violated profile.  External decoders of ``ubsantrap`` immediates (e.g.
LLDB) do not know the new immediate and label the trap "Undefined Behavior
Sanitizer" when trap reasons are off or basic; the detailed trap-reason
string compensates.  At ``-O0`` every check site gets its own trap instruction,
keeping locations and reasons exact; optimized builds coalesce the traps of
one handler kind and merge their locations, like UBSan's trap mode.  No
sanitizer facility consults the check: a profile's runtime check is a
language guarantee, not opt-in instrumentation.


Enforcement and Suppression State
=================================

An enforcement's dominion (P3589R2 [decl.attr.enforce]p4: the tokens from
the attribute to the end of the translation unit) is represented as
diagnostic state: ``SemaProfiles::addProfileEnforcement`` maps every
diagnostic of the profile's group (:ref:`profiles-diagnostic-groups` in
:doc:`ProfilesFramework`; ``profiles::getProfileDiagGroupName``) to an
error from the attribute's expansion location on, and
``ASTContext::isProfileRuleActiveAt`` reads the mapping back at each check
site with ``DiagnosticsEngine::isIgnored``.  The mapping is installed with
``DiagnosticsEngine::setDiagnosticMappingsFrom``, which takes effect no
earlier than the current diagnostic state -- a ``#pragma clang diagnostic``
lexed as the parser's lookahead behind the enforce declaration is already
recorded when the attribute is processed -- and also reaches every state a
``#pragma clang diagnostic push`` saved, so a later ``pop`` cannot restore
an unenforced state.  ``-fprofiles-enforce=`` maps the group in the initial
state instead (the ``ASTContext`` constructor, a command-line mapping).  A
profile the implementation does not know has no entry in the registry, so
nothing is mapped for it, which is the specified behavior of an unknown
profile.

The engine's own rungs then apply: the rule diagnostics are latent, so
``-w`` keeps an enforced rule, ``-Weverything`` in either form leaves the
rules alone, and ``-Wprofile-...`` and the diagnostic pragmas move a rule's
severity like any other diagnostic's.  An enforcement's mapping is
installed after the command-line options, so ``-Wno-profiles`` and
``-Wno-error=profile-...`` cannot undo it.  Nothing is mapped until an
enforcement or option asks for it, so a translation unit that enforces no
profile carries no profile state, in its diagnostic pragma record included.
Enforcement therefore
travels with the diagnostic state: through a PCH or preamble as the state
the main file continues from, through a BMI compiled to object code as the
unit's own file transitions, and through an imported module as transitions
installed for the module's files -- so module code is checked under the
module's enforcement wherever it is instantiated or emitted, never under
the importer's, and importer code never under the module's.  A module-map
module (``-fmodules``) has no initial state of its own and takes the
importer's, so the importer's ``-fprofiles-enforce=`` reaches it; the
diagnostic-option validation an implicit module's import performs skips
latent diagnostics, since an enforcement written in source is not a
``-Werror`` option the module build had to share.

A profile is *live* in a compilation when it is enforced by this unit or by
an imported module unit -- recorded in this unit's ``ASTContext`` list by
attribute, by ``-fprofiles-enforce=``, or by inheritance, or in the
``Module::DominionProfiles`` of any module unit the compilation loaded
(``ASTContext::isProfileEnforcedByAnyUnit``) -- or a rule diagnostic of it
is enabled by a command-line option of this compilation
(``-Wprofile-<profile>``, ``-Wprofile-<profile>-<rule>``,
``-Werror=profile-...``, ``-Wprofiles``;
``ASTContext::isProfileRuleEnabledByOption``).  An inert ``test::`` profile
is never live.  ``SemaProfiles::isProfileLive`` combines the two halves and
is the first rung of ``shouldEmitProfileViolation``; an entry point that
does work before its first gate hoists the same test.  Liveness is a
whole-compilation superset pre-filter: a live profile's check sites still
decide by the positional mapping at their location, and a profile that is
not live does no work at all.  The imported-unit half is what keeps module
code's checks when the module enforced a profile and the importer did not:
the module's positional mappings travel with its files, and this unit's
list, which is per unit, would otherwise filter the site off before they
are consulted.  The option half is snapshotted in the ``ASTContext``
constructor, before ``-fprofiles-enforce=`` maps anything and before any
diagnostic state is recorded, where an unlocated
``DiagnosticsEngine::isIgnored`` query reads the command-line state; it is
a constant of the compilation, so ``isProfileLive`` caches its per-profile
answer (``RulesEnabledByOption``), while the enforcement half is evaluated
on every call because an in-source enforcement or a lazily loaded import
can turn it on mid-unit.  A ``#pragma clang diagnostic warning
"-Wprofile-..."`` with neither an enforcement nor an option does not make a
profile live: the preview is a build-flag decision, and honoring a pragma
alone would need a query of the engine's latest state and a cache keyed on
state identity at every hot entry point.  A pragma changes the severity of
a live profile's rule and enables nothing by itself.  Liveness gates
compile-time rules only: a diagnostic option can preview a compile-time
rule; only an enforcement instruments code (`Runtime Check Sites`_).

A suppression's dominion ([decl.attr.suppress]p3: the attribute's tokens
through the last token of the declaration or statement it appertains to) is
recorded the same way, by ``Parser::ProfileSuppressionDominion`` guards.
``SemaProfiles::beginSuppression`` maps every diagnostic of the attribute's
rule group (the profile's group for a rule-less attribute) from its mapping
at the attribute's expansion location to ignored, from there on, and
``endSuppression`` maps it back from the end of the last consumed token on.
Both go through ``DiagnosticsEngine::replaceDiagnosticMappingsAt``, which
replaces a mapping only where it is still the one replaced: in the state at
the location, in the states a ``#pragma clang diagnostic`` lexed ahead of
the parser recorded after it, and in the states a ``push`` saved, which a
``pop`` can bring back.  The second set is bounded by the parser's
frontier, the last position its tokens were lexed to: unbounded in an
in-order parse, where every state recorded after the location was lexed
ahead, and, while a token-cached region is parsed late -- an inline member
function body, default argument, exception specification, member
initializer, late-parsed attribute, delayed template, or a method or
function body in an ``@implementation`` -- that region's last token
(``Parser::LateParsedRegionEnd``).  The region's tokens were lexed when it
was cached, so a pragma among them is one the parser lexed ahead: a
dominion that begins in the region covers it from the begin on, before the
check sites inside are judged at parse time.  The states recorded beyond
the region belong to the constructs that follow it, which were parsed
before it, and keep their dominions.
A pragma's mapping always carries the no-``-Werror`` and
no-``-Wfatal-errors`` flags and the framework's never does, so a pragma
inside the dominion that maps a suppressed rule keeps its effect after the
dominion.  A guard whose attributes suppress nothing new (an enclosing
construct already suppresses the rule) records nothing, so the doubled
guards of a block-scope declaration cost nothing.  Because the state is
keyed on positions, a token-cached body, default argument, or member
initializer parsed after its class, and a template instantiated at any
later point, find the dominion their tokens lie in without re-establishing
anything: ``replaceDiagnosticMappingsAt`` inserts a transition when the lexer
has already passed the location.  The engine creates the state of a macro
expansion or included file when a diagnostic is first queried in it, and a
query can run ahead of a guard -- the misleading-indentation check reads the
token after an ``if``, ``while``, or ``for`` body while the statement's guard
is still open -- so ``DiagStateMap::append`` and ``insert`` also give each
such file created after the new transition its new entry state.

A construct whose attributes reach its Decl only after its leading tokens
(a declarator-id attribute) is covered by two guards that stitch together:
the declarator's guard, from the declarator-id to the declarator's end, and
a Decl-keyed guard around the initializer, default argument, mem-initializers
and body, or lambda body, beginning at the current token -- beginning at the
declarator-id again would find the rule already ignored there and record
nothing, while the first guard has already restored the mapping at the
declarator's end.  Guards are installed at every parser site that parses a
construct carrying ``[[profiles::suppress]]``: the prefix attributes of a
statement, a declaration (at namespace, block, class, and template scope),
a parameter, a condition, and an enumerator; the class, enum, and namespace
heads (from the attributes themselves); a declarator's declarator-id
attributes; and the Decl-keyed continuations, at each point a definition's
body is parsed or token-cached (``ParseFunctionDefinition`` and its
``-fdelayed-template-parsing`` branch, ``ParseCXXInlineMethodDef``).
clang/test/SemaCXX/safety-profile-suppress-coverage.cpp is the per-context
regression net for this contract.  Template instantiation, late parsing, and
code generation consult no suppression state of their own: an instantiated
body, default argument, or member initializer keeps the pattern's locations,
and a check site emitted or analyzed anywhere is judged by the dominion its
tokens lie in -- an NSDMI or default argument emitted at a use site by its
member's or parameter's, never the use site's.
``ProfilesSuppressAttr`` is not inherited by redeclarations
(``mergeDeclAttribute`` skips it), so a suppression written on a previous
declaration does not appear on the definition in the AST either.

The corners where the recorded state departs from the dominions' token
ranges are listed in `Known Gaps`_.


Modules and Serialization
=========================

``[[profiles::enforce]]`` on a module interface declaration *advertises* the
enforced designators: they are recorded on
``Module::AdvertisedProfiles``, which is what
``[[profiles::require]]`` on an import validates against.  A header unit
advertises the same way from the empty-declaration form P3589R2 prescribes
for headers.  A non-partition implementation unit inherits the
interface's enforcements through its implicit import of the primary
interface.  A partition implementation unit inherits them only from an
interface module already loaded when its module-declaration is processed
(see `Known Gaps`_).
``[[profiles::enforce]]`` on a *non-interface* module-declaration is recorded
only translation-unit-locally and is invisible to importers.  A designator
written on an implementation unit's module-declaration is checked against the
inherited enforcements, so a conflicting one is reported at that attribute.

Serialization is automatic for every profile, through four records.
The TU's enforcement list is written to every AST file as
``ENFORCED_PROFILES`` records, and the reader restores it only when the file
is the compilation's own textual prefix or main input -- a PCH, a preamble,
or the AST file being code-generated (a module unit compiled from its BMI)
-- never from an import, whatever its module kind, so an importer's list --
what it advertises, requires, and checks redeclarations against -- is its
own.  The rule mappings travel separately, in the engine's own
``DIAG_PRAGMA_MAPPINGS`` record (`Enforcement and Suppression State`_).  Command-line
enforcements are written with the rest and dedup on restore against the
consumer's own constructor seed.  ``LangOptions::ProfilesEnforce``
is a Compatible language option, carried in ``LANGUAGE_OPTIONS`` and hashed
into the implicit-module signature: a PCH, a preamble, or a BMI compiled to
object code must have been built under the same list as the compilation
consuming it (a mismatch is the usual language-option error), while an
imported explicit module may differ.
``Module::AdvertisedProfiles`` is written to a BMI as
``SUBMODULE_ENFORCED_PROFILES`` records within each submodule block.
``Module::DominionProfiles`` -- the names of every profile the unit enforced
anywhere -- is written for the module being built as
``SUBMODULE_DOMINION_PROFILES`` records, one name each, from the TU's
enforcement list at the end of the unit; the redeclaration-compatibility
check below reads it, ``[[profiles::require]]`` never does.  The ASTReader
also records each loaded module's names into
``ASTContext::ImportedDominionProfiles``, the imported-unit half of
``isProfileEnforcedByAnyUnit``.
``PROFILES_TU_HAS_NONEMPTY_DECL`` records whether a PCH contributed a
non-empty top-level declaration, so the empty-declaration placement check
works across a PCH boundary without deserializing the PCH's declarations; it
is written for PCHs only and restored from PCHs and preambles only, since an
importer's placement state is its own.


Redeclaration Compatibility
===========================

P3589R2 [decl.attr.enforce]p5 requires a declaration and its redeclarations
to appear in the dominions of mutually compatible profiles -- an
*enforcement's* dominion, the region of the program an
``[[profiles::enforce]]`` covers, as distinct from a suppression's dominion
above.
``checkRedeclarationProfileCompatibility`` runs from the module-level
redeclaration funnel and checks the rule symmetrically in both directions.
It is a framework rule: a plain error, not suppressible with
``[[profiles::suppress]]``, and diagnose-only (the redeclaration still
merges).  Two profiles are compatible if they have the same name (designator
arguments configure a profile without changing its identity) or if both are
standard ``std::``-prefixed profiles.

The previous declaration's dominion is its translation unit's recorded
enforcement set -- every profile enforced there by attribute, by
``-fprofiles-enforce=``, or by inheritance -- carried on the module as
``Module::DominionProfiles`` (``SUBMODULE_DOMINION_PROFILES``).  It is distinct
from the advertised set that ``[[profiles::require]]`` reads.  A previous
declaration from the same module family is skipped: this unit inherits the
interface's enforcements, and an implementation unit's additional TU-local
enforcements do not obligate the interface.  A declaration in an explicit
global module fragment is skipped too (see `Known Gaps`_).  A previous
declaration owned by a module-map module (a Clang header module, ``-fmodules``)
is not checked at all: that is textual inclusion wearing an AST file, not a
separate TU in the standard's model, so it has no dominion of its own -- header
units, which are real TUs with recorded designators, stay checked.  A textual
or PCH previous declaration shares the current TU's dominion and is not
checked; implicit template instantiations are exempt.  A previous declaration
covered by the system-header exemption stopgap is skipped as well -- a header
unit built from a system header has no recorded designators, and redeclaring or
specializing its entities must not draw the error while every other check
exempts that code (``-fno-profiles-exempt-system-headers`` restores spec-exact
checking).  Profiles gated off in this compilation (``test::`` names without
``-fprofiles-test-profiles``) are inert on either side of the comparison.


.. _profiles-known-gaps:

Known Gaps
==========

Each entry is a place where the framework misses a check that P3589R2 or
:doc:`ProfilesFramework` calls for, or applies one that they exempt, or
(`Compile-Time Cost`_) a shape whose cost grows faster than its input.

Templates
---------

- Under ``-fdelayed-template-parsing`` the body of a never-instantiated
  template is never parsed, so the pattern-time half of the expression
  policy (`Check Sites`_) does not occur in that mode.

Suppression Dominions
---------------------

Where the recorded dominion departs from the construct's token range:

- Positions are expansion sites, so a dominion that begins or ends inside a
  macro expansion covers the whole expansion: a suppression spelled inside a
  macro, or whose construct ends inside one, also suppresses the other
  tokens of that expansion (the one under-check corner).
- A check site with an invalid location sees the latest recorded state:
  command-line enforcement plus whatever enforcement or suppression was most
  recently recorded anywhere in the unit -- an over- or under-check
  depending on what was last recorded.
- A function or Objective-C method defined inside an ``@implementation`` has
  its body token-cached (``StashAwayMethodOrFunctionBodyTokens``) without a
  Decl-keyed guard, so a suppression on its declarator-id, or on the
  method's declaration, covers none of the body.  The prefix form
  (``[[profiles::suppress(...)]] void g() { ... }``) covers it.
- An in-class OpenMP ``declare reduction`` or ``declare mapper`` directive
  (``Parser::ParseLexedPragma``) and a late-parsed C attribute
  (``Parser::ParseLexedCAttribute``) are parsed from cached tokens without a
  region bound, so a dominion that begins inside one replaces the states
  recorded after it as in an in-order parse.  Its end then restores the rule
  inside the dominions of the class's later members: a check site there
  judged after the class is complete (a template instantiation) is not
  suppressed.

Compile-Time Cost
-----------------

- Inside one token-cached region parsed late, every suppression's begin and
  end replace, by copying, each ``#pragma clang diagnostic`` state recorded
  after it in the region (`Enforcement and Suppression State`_).  A region
  with *N* suppressions and *N* such states -- an inline member function
  body that repeats a suppressed statement beside a ``_Pragma``-spelled
  ``push``/``ignored``/``pop`` -- takes time and memory quadratic in *N*;
  the same body parsed in order is linear.

Analysis-Based Rules
--------------------

- After an error, a function body the error may have left malformed gets no
  CFG-rider diagnostics: one whose own function scope reported an
  unrecoverable error, or one that reaches an expression containing errors --
  in its statements, a nested lambda body, or, for a constructor, the default
  member initializers it uses.  An error elsewhere can leave such an
  expression in an otherwise valid body, as a ``case`` label naming a
  ``constexpr`` variable whose initializer failed.  The error rejects the
  translation unit, so no violation is accepted; the body's rider
  diagnostics appear once the error is fixed.

Modules
-------

- A partition implementation unit (``module M:P;``) inherits the
  interface's enforcements only from an interface module already loaded
  when its module-declaration is processed: ``ModuleMap::findModule`` does
  not load one, and its absence is not diagnosed.  With the lazy
  ``-fmodule-file=M=<path>`` and ``-fprebuilt-module-path=`` forms the
  interface is never loaded there, so the partition is not enforced; the
  eager ``-fmodule-file=<path>`` form inherits.  An ``import M;`` in the
  partition comes after the module-declaration and does not help, and an
  internal partition that the primary interface imports is compiled before
  the interface's BMI exists.  Each is a missed diagnostic, never a wrong
  one.
- A declaration in an explicit global module fragment is not checked for
  redeclaration compatibility (`Redeclaration Compatibility`_): an
  enforcement written on the module-declaration does not cover it while one
  written before the fragment's declarations does, and the recorded
  enforcement set cannot tell the two apart.

Runtime Checks
--------------

- The ``test::arith`` zero-divisor check does not cover GCC
  vector-extension integer division or ``_Complex int`` division, the
  operations UBSan's integer-divide-by-zero check leaves unchecked as well.


Test Profiles
=============

The six built-in ``test::`` profiles exist only to exercise the framework in
the test suite.  They are gated on the ``-cc1``-only
``-fprofiles-test-profiles`` flag: under ``-fprofiles`` alone their
designators are still parsed, recorded, and exported across modules, but
``isProfileEnforced`` and ``isProfileLive`` report any ``test::``-prefixed
profile as not enforced and not live, so no ``test::`` rule ever fires.
Because that gate keys on the
``test::`` prefix, a new test-only profile must also live under ``test::``.

- ``test::type_cast`` -- an expression site; diagnoses ``reinterpret_cast<>``
  (the keyword form only).
- ``test::uninit_read`` -- a CFG rider; rides the existing CFG
  uninitialized-variables analysis.
- ``test::cfg_hooks`` -- a CFG rider; exercises the optional hook columns: its
  ``VarExempt`` hook exempts variables named with an ``exempt`` prefix from
  its uninitialized-read rule, its ``ConfigureCFG`` hook always-adds lambda
  expressions, and its ``ExtraPass`` diagnoses every lambda-expression CFG
  element under its ``lambda`` rule.
- ``test::class_final`` -- the class-completion funnel; fires on completion
  of every non-lambda class, on instantiations rather than dependent
  patterns.
- ``test::ctor_final`` -- the constructor-finalization funnel; fires once per
  user-provided, non-delegating constructor.
- ``test::arith`` -- a CodeGen check site; its ``zero_divide`` rule emits a
  runtime zero-divisor trap check on integer division and remainder.

The names ``test::other``, ``test::bounds``, ``test::new_profile``, and
``test::not_enforced`` are deliberately *not* implemented and appear in
negative tests as "some other profile" stand-ins; adding a real profile under
any of them would invalidate those tests.


The std::invalidation Implementation Map
========================================

``std::invalidation`` (documented in :doc:`ProfilesFramework`) implements
the profile of Bjarne Stroustrup's draft paper "An invalidation profile"
(*the invalidation draft*), a restatement of P3446R0.  It has three parts:

- The analysis library ``clangAnalysisProfileInvalidation``
  (``clang/lib/Analysis/ProfileInvalidation``, namespace
  ``clang::profiles::invalidation``) owns the flow analysis.  Its entry
  point, ``analyzeInvalidation``
  (``clang/Analysis/Analyses/ProfileInvalidation/InvalidationAnalysis.h``),
  builds the CFG of one body and runs the analysis over it.  The library
  links only ``clangAST``, ``clangAnalysis``, and ``clangBasic`` and calls
  no Sema interface: what it finds goes back to its caller as data, so it
  needs no callback object such as LifetimeSafety's
  ``LifetimeSafetySemaHelper``, and ``clangSema`` links it without a
  dependency cycle.
- The Sema glue, ``sema::runStdInvalidationChecks``
  (``clang/lib/Sema/SemaProfileInvalidation.cpp``), runs the analysis over
  one body when the profile is live and owns what Sema does with the
  results: ordering, the ``shouldEmitProfileViolation`` gate, and emission.
- The ``CFGProfiles`` row ``{"std::invalidation", /*DiagID=*/0, ...}`` in
  ``AnalysisBasedWarnings.cpp`` installs ``runStdInvalidationPass``, a
  wrapper over the glue, as its ``ExtraPass``.  The row gives the pass the
  riders' dispatch, ``-w`` and post-error paths included (`CFG Riders`_): it
  runs once per analyzed body in a non-dependent context, so once per
  template instantiation and never on the pattern.  Its diagnostic is ``0``,
  so it takes no part in the uninitialized-read reporter, but it still makes
  ``hasLiveCFGProfile`` true: while ``std::invalidation`` is live, every
  analyzed body also gets the shared CFG built and Clang's
  uninitialized-variables analysis run, with or without ``-Wuninitialized``.

The pass ignores the shared CFG the dispatch hands its ``ExtraPass`` and
builds one of its own on an ``AnalysisDeclContext`` private to it, so the
shape contract of `CFG Riders`_ does not bind it, and its results do not
depend on which other analyses run.  ``analyzeInvalidation`` sets the build options, each for a
reason:

- ``PruneTriviallyFalseEdges`` off: the builder evaluates no condition, so
  every branch is a path whatever its condition's value.  The invalidation
  draft §2 treats every deletion and every access as unconditional, and a
  verdict never depends on what an implementation can evaluate at compile
  time.
- ``AddEHEdges``: a call that can throw also continues to its handler, or
  to the exit, so a handler is reached with the state at each call that can
  throw into it.
- ``AddInitializers``: a constructor's base, delegating, and member
  initializers are elements, so their stores into the object under
  construction are part of the body.
- ``AddImplicitDtors`` and ``AddTemporaryDtors``: the implicit destructor
  calls of locals, members, bases, and temporaries are elements, at the
  points where they run.
- ``AddLifetime``: every automatic variable gets a lifetime-end marker where
  its storage ends -- the only marker for a trivially destructible one,
  which has no destructor call -- and each full-expression a cleanup marker
  listing the temporaries that end with it.
- ``AddCXXDefaultInitExprInCtors`` and ``AddCXXDefaultInitExprInAggregates``:
  a default member initializer's expression is an element where a
  constructor or an aggregate initialization uses it.
- ``setAllAlwaysAdd``: every expression is an element of its own, in
  evaluation order.

The library's files follow the stages of the analysis (`The
std::invalidation Flow Analysis`_):

- ``TypeKinds`` gives each type its kind: what a value of the type can
  point to.
- ``Locations`` interns regions and tokens.
- ``Facts`` defines the facts and the origins they read and write, and the
  ``BodyContext`` the stages share.
- ``FactGenerator`` walks the CFG and emits the facts.
- ``Dataflow.h`` is the forward worklist driver; ``PointsTo`` is the
  points-to fixpoint on it.
- ``Checker`` replays the facts and produces the violations.
- ``InvalidationAnalysis.cpp`` builds the CFG and runs the stages.

The ``std-invalidation`` statistics (``-print-stats`` in an assertions
build) count the bodies analyzed, the blocks of their CFGs, and the work of
the analysis: facts, regions, tokens, origins, block visits, kills, the
origin values the kills poisoned, and the bodies beyond a limit.  They also
record the largest blocks, regions, tokens, and visits per block of one
body.  ``-debug-only=std-invalidation`` prints each body's facts.


The std::invalidation Flow Analysis
===================================

The analysis follows, through one function body, the objects each pointer
and reference may designate.  Its plumbing is LifetimeSafety's
(``clang/lib/Analysis/LifetimeSafety`` at ``2549a2c39b4b``): a walk over the
CFG extracts *facts*, a forward fixpoint computes the state at each block
entry, and a replay of each block checks the facts that can fail.  ``Utils.h``
is a copy of LifetimeSafety's, and ``Dataflow.h`` an adaptation of its
driver; the model is the invalidation draft's.  The analysis considers every
branch taken and evaluates no condition (the invalidation draft §2: "we
consider every deletion and every access through a pointer
unconditional"), so it is a may-analysis: a value holds everything any path
may give it.

The analysis uses these terms:

*region*
  An abstract object: a *root* plus a *path* of member steps.  The roots
  are: an automatic variable or parameter of the body (``Local``); the
  object a parameter points or refers to on entry (``Param``); a variable of
  static or thread storage duration (``Static``); a string literal, a
  ``typeid`` result, or ``__func__`` (``Literal``); the object ``this``
  points to (``This``); the object an allocating ``new``-expression or a C
  allocation function creates (``Heap``); the object a call result or an
  integer-to-pointer conversion designates (``Ret``); a variable of an
  enclosing function that a lambda or block body names (``Capture``); the
  object a pointer loaded from an untracked region ``R`` designates
  (``Ld(R)``); and a temporary, the object of a compound literal, or a
  handler's exception object (``Temp``).  The members of a union share the
  union's region.  An array element or pointer arithmetic adds no step, so
  one region stands for every element of an array, and one ``Heap`` region
  for every object one expression allocates.
*token*
  What a value that can hold a pointer holds: a reference to a region,
  *exact* (the region or a subobject of it) or *approximate* (somewhere in
  it).  A value is a set of tokens.
*kill*
  An event that ends objects.  An *expire* of a region ends it and its
  subobjects: every token whose target is the region or inside it dies, and
  so does every approximate token whose target encloses it.
*poisoned token*
  A token a kill rewrote; it records the kill.  A kill rewrites the tokens
  of the values that exist when it happens, and only those: a value formed
  later from the same region holds a live token.  A value that holds a
  poisoned token is dead on some path, and on every path when it holds no
  live token.  A kill adds information and removes none, so the fixpoint
  stays monotone, and every use a dead value reaches is diagnosed, not only
  the first.
*origin*
  A slot of the state: the value of one expression, or a *cell*.
*cell*
  The value stored in a *tracked* region, one whose root is ``Local``,
  ``Temp``, or ``This``.  The other regions are *untracked*: a load from
  one yields ``exact(Ld(R))``, the same token for every load, and a store
  into one changes no cell.
*local region*
  A region whose root is ``Local`` or ``Temp``: it lives no longer than the
  body.
*use*
  A point where a value must be live; :doc:`ProfilesFramework`, "Uses of
  Dead Pointers", lists them.

The stages:

- ``FactGenerator`` visits the reachable blocks in reverse post-order, then
  the unreachable ones, and each block's elements in evaluation order: ``setAllAlwaysAdd`` makes every
  expression an element of its own.  Each expression has one origin, shared
  with the wrappers that pass its value through unchanged (parentheses,
  full-expressions, ``CXXBindTemporaryExpr``, opaque values, default member
  initializers, substituted template parameters).  The entry block gets the
  parameters' cells: a reference parameter designates, and a pointer
  parameter holds, ``exact(Param(p))``; each member of ``*this`` the body
  names (``this->m``, ``this->a.b``, or an implicit ``this``) holds
  ``exact(Ld(This.m))``, except a constructor's own members, which hold
  nothing until their member initializer.  A member of ``*this`` without a
  cell (one reached through a copy of ``this``) holds its ``Ld`` value too.
  A return is checked at its value's own element, because the CFG places
  the cleanups of the full-expression before the ``ReturnStmt`` element.

  Lifetimes end where the CFG ends them (``AddLifetime``): a
  ``CFGLifetimeEnds`` element expires its variable's region, the
  temporaries its initializer extends (``MaterializeTemporaryExpr``'s
  extending declaration, so range-for extension follows the language mode),
  and, for a handler's reference variable, the exception object; a
  ``CFGFullExprCleanup`` element expires the temporaries its
  full-expression did not extend.  Exception edges skip the lifetime ends of
  the scopes they leave, so a handler's block starts with the expiry of
  every variable and temporary of its ``try`` block.  These kills name the
  root, not a value, and do nothing when no fact named the root.
- ``PointsTo`` runs the fixpoint, on the driver of ``Dataflow.h``, which
  seeds each block no path from the entry reaches with the state after the
  entry block (the first unreachable block in the source first; the blocks
  it reaches follow from it), and keeps the state at block entries only: an
  immutable map from origin to token set.  The cells, and the expression
  origins a block other than their own reads, are *persistent*; the other
  origins are block-local and live in a second map that the block's end
  drops, so a join, the union of the two states, merges only what crosses
  blocks.
- ``Checker`` replays each block the fixpoint reached from its entry state.
  At each use, and at each store into memory that is not local, a value
  holding a poisoned token is a violation; the note names the earliest kill,
  by location, among its poisoned tokens, and the subject comes from the
  poisoned token's root.  At each *escape* -- a return or a throw, or a
  store whose destination *outlives the body* (a region rooted at
  ``Static``, ``This``, ``Param``, ``Capture``, or ``Ld``) -- a live token
  of a local region is a violation; the check skips poisoned tokens, which
  the escape's use reports.

Loads and stores:

- A load from a tracked region reads its cell and the cells on the path
  above it, where a store through an enclosing object or an approximate
  token lands, and, for a whole aggregate or an approximate token, the
  cells of all its members.
- A store replaces a cell's value when it is an initialization or a
  built-in assignment, and its destination is one exact token whose region
  is not an array; otherwise it adds to the value.  An automatic variable's
  initialization always replaces its value.
- An implicit or defaulted copy or move assignment writes values the
  analysis does not follow: the destination's cells become empty.

Two caps keep the regions finite, since a loop can deepen a path forever:
a path holds at most 8 steps, and a member past that designates its prefix
approximately (an address flow can treat a pointer object as its own
pointee, as in ``p = (T *)&p->next``); and a chain holds at most 3 ``Ld``
roots, counted through member steps (``p = p->next``), and a load past that
designates the deepest one approximately.

Calls: the analysis does not follow pointers through calls.  A call uses
each argument that can hold a pointer; its pointer or reference result is
``exact(Ret(call))``; and it kills nothing, except the calls the analysis
knows: the C allocation functions create a ``Heap`` region; ``free`` and
``realloc`` expire their operand's targets, which they do not use, as a
``delete``-expression does not; a direct call of a global deallocation
function uses and expires its argument; a destructor or pseudo-destructor
call expires its object; and ``std::move`` and the other functions listed
in :doc:`ProfilesFramework` pass their argument through, using nothing.

State hygiene keeps the state proportional to what is live, which keeps the
cost linear in the body (``safety-profile-invalidation-flow-cost.cpp``):

- An expression origin a block reads that another block set (a ``?:`` arm,
  or an operand evaluated before a call that can throw ended its block) is
  cleared after the element that reads it, so an earlier iteration's value
  never reaches a later join.
- The cells of a tracked region leave the state when the region expires,
  after the kill poisons the tokens that point into it, and the cells of a
  local's members leave it when the local's lifetime begins.

The limits (``Limits`` in ``InvalidationAnalysis.h``) bound the cost of one
body; a body beyond one is a ``too_complex`` violation at its declaration,
and none of its other violations is reported.  The defaults are far above
what the analysis needs on LLVM's ``lib/Support`` and ``clang/lib/Format``
(at most 609 blocks, 501 regions, 508 tokens, and 4 visits per block):
4,000 CFG blocks (``-fprofiles-invalidation-max-cfg-blocks=``), checked
before any fact is generated; 20,000 regions and 50,000 tokens, checked
after each block visit; and a visit budget of 64 visits per block.  A CFG
that cannot be built is ``too_complex`` too.


Known Gaps (std::invalidation)
==============================

Each entry is a place where ``std::invalidation`` misses a diagnostic the
invalidation draft or P3446R0 calls for, or reports one they do not.

Missed Diagnostics
------------------

- Pointers are not followed through calls (`The std::invalidation Flow
  Analysis`_): a pointer a call returns, or one a call stores through an
  argument, designates nothing the body knows, and no call other than the
  known deallocation and destructor calls ends an object.
- A class object's members get values only from assignments and member
  initializers that name them; a constructor, an aggregate initialization,
  or a copy of a class object gives its members no value.
- A value loaded from untracked memory -- a parameter's pointee, a
  static, a heap object, a variable a lambda captures -- after a kill of
  its target is live again: the kill poisons the values that exist, and
  untracked memory holds none, so ``delete *pp; **pp = 1;`` is not
  diagnosed.  A copy made before the kill stays dead.
- A pointer to a null pointer is not a dead one: a use through it is
  another profile's concern (the invalidation draft §11), so P3446R0
  §2.2's ``**pp`` after ``p = nullptr`` is not diagnosed.
- A default argument has no CFG element, so its value is not used at the
  call.
- A pointer to an object the body allocated may leave the body, even when
  the body deletes the object later, and the pointers that object holds are
  not checked when it leaves (P3446R0 §1.10); a store into such an object is
  not checked either.
- A pointer the body received from its caller may be stored anywhere,
  including into a static (the invalidation draft §6 accepts
  ``glob_ptr = p1``), although the caller may have passed a pointer to one
  of its own locals.
- Coroutine bodies are not analyzed.

Deliberate Strictnesses
-----------------------

- One region stands for every element of an array, for every object one
  expression allocates, and for every result of one call, so a kill of one
  is a kill of all (the invalidation draft §2's "simple linear flow
  analysis"; P3446R0 §1.9).
- A call of a deallocation function on a destroyed object
  (``p->~T(); ::operator delete(p);``) passes a dead pointer, which is a
  use.
- A placement ``new`` ends the object whose storage it reuses, even where
  [basic.life]p8 makes the old object's pointers refer to the new object.
- A load past the cap on ``Ld`` roots designates the deepest one
  approximately, so a loop that walks a list and deletes its nodes reaches,
  to the analysis, a node it already deleted (P3446R0 §1.9).
- Code no path reaches is analyzed, each unreachable region from the state
  at the function's entry (the invalidation draft §6 diagnoses a ``return``
  that follows another).
