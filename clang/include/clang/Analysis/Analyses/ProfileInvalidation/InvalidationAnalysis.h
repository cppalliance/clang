//===--- InvalidationAnalysis.h - std::invalidation analysis ----*- C++ -*-===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
/// \file
/// The entry point of the std::invalidation profile's flow analysis. The
/// analysis depends on no Sema interface: it returns the violations it finds,
/// and its caller gates and emits them. See
/// clang/docs/ProfilesFrameworkInternals.rst, "The std::invalidation
/// Implementation Map".
///
//===----------------------------------------------------------------------===//

#ifndef LLVM_CLANG_ANALYSIS_ANALYSES_PROFILEINVALIDATION_INVALIDATIONANALYSIS_H
#define LLVM_CLANG_ANALYSIS_ANALYSES_PROFILEINVALIDATION_INVALIDATIONANALYSIS_H

#include "clang/Basic/SourceLocation.h"
#include "llvm/ADT/SmallVector.h"
#include <cstdint>

namespace clang {

class AnalysisDeclContext;
class NamedDecl;

namespace profiles::invalidation {

/// The rules of the profile the analysis diagnoses.
enum class Rule : uint8_t {
  /// A use of a value bound to a deleted or destroyed object.
  UseAfterDelete,
  /// A use of a value bound to an object whose lifetime ended with its
  /// scope or its full-expression.
  UseAfterScope,
  /// A return or throw of a value that may point to an object of the body.
  DanglingReturn,
  /// A store of a value that may point to an object of the body into memory
  /// that outlives it.
  DanglingStore,
};

/// An event that ends an object's life.
enum class EventKind : uint8_t {
  /// A delete-expression, or a call of a deallocation function.
  Delete,
  /// An explicit destructor or pseudo-destructor call.
  Destroy,
  /// A placement new-expression that reuses the object's storage.
  StorageReuse,
  /// The end of an automatic object's scope (Note::Decl: the variable whose
  /// lifetime ends).
  ScopeEnd,
  /// The end of a temporary's full-expression.
  FullExprEnd,
  /// The entry to an exception handler, which ends the objects of its try
  /// block (Note::Decl: the variable, if any).
  HandlerEntry,
};

/// How a violation names the object it is about.
enum class SubjectKind : uint8_t {
  /// The variable Violation::Subject.
  Variable,
  /// An object reached through the parameter, variable, or member
  /// Violation::Subject.
  ReachedThrough,
  /// An object created by a new-expression or an allocation function.
  Heap,
  /// Any other object.
  Object,
  /// A temporary object, or an exception object.
  Temporary,
};

/// How a DanglingStore violation names the memory stored into.
enum class DestinationKind : uint8_t {
  /// The variable Violation::Destination.
  Variable,
  /// The member Violation::Destination of \c *this.
  Member,
  /// An object reached through the parameter, variable, or member
  /// Violation::Destination.
  ReachedThrough,
};

/// A note attached to a violation: the event behind it.
struct Note {
  EventKind Kind;
  SourceLocation Loc;
  /// The declaration the note names, if any.
  const NamedDecl *Decl = nullptr;
};

/// One violation of a rule.
struct Violation {
  Rule R;
  /// Where the violation is reported.
  SourceLocation Loc;
  SubjectKind Kind = SubjectKind::Object;
  /// The declaration the subject names, per Kind.
  const NamedDecl *Subject = nullptr;
  /// The rule-specific wording variant: for a use rule, the event that ended
  /// the object's life; for DanglingReturn, 0 for a return and 1 for a throw.
  unsigned Select = 0;
  /// For a use rule, true if the value is dead on every path reaching the
  /// use, false if only on some.
  bool EveryPath = false;
  /// For DanglingStore, the memory stored into.
  DestinationKind DestKind = DestinationKind::Variable;
  const NamedDecl *Destination = nullptr;
  llvm::SmallVector<Note, 1> Notes;
};

/// Run the std::invalidation flow analysis over the body of \p AC's
/// declaration, on the CFG it builds through \p AC, and append the
/// violations it finds to \p Out. \p AC is private to the analysis: its CFG
/// is not yet built, and the analysis sets its build options.
void analyzeInvalidation(AnalysisDeclContext &AC,
                         llvm::SmallVectorImpl<Violation> &Out);

} // namespace profiles::invalidation
} // namespace clang

#endif // LLVM_CLANG_ANALYSIS_ANALYSES_PROFILEINVALIDATION_INVALIDATIONANALYSIS_H
