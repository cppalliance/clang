//===--- SemaProfileInvalidation.cpp - std::invalidation checks -----------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
/// \file
/// The Sema side of the std::invalidation profile: runs the flow analysis of
/// clangAnalysisProfileInvalidation over a body and reports its results.
///
//===----------------------------------------------------------------------===//

#include "SemaProfileInvalidation.h"
#include "clang/AST/Decl.h"
#include "clang/AST/StmtCXX.h"
#include "clang/Analysis/Analyses/ProfileInvalidation/InvalidationAnalysis.h"
#include "clang/Analysis/AnalysisDeclContext.h"
#include "clang/Basic/DiagnosticSema.h"
#include "clang/Basic/SourceManager.h"
#include "clang/Sema/Sema.h"
#include "clang/Sema/SemaProfiles.h"
#include "llvm/ADT/STLExtras.h"

using namespace clang;
using namespace clang::profiles::invalidation;

/// The diagnostic of rule \p R.
static unsigned getRuleDiagID(Rule R) {
  switch (R) {
  case Rule::UseAfterDelete:
    return diag::err_inval_use_after_delete;
  case Rule::UseAfterScope:
    return diag::err_inval_use_after_scope;
  case Rule::DanglingReturn:
    return diag::err_inval_dangling_return;
  case Rule::DanglingStore:
    return diag::err_inval_dangling_store;
  case Rule::TooComplex:
    return diag::err_inval_too_complex;
  }
  llvm_unreachable("unknown std::invalidation rule");
}

/// Emit the notes of \p V.
static void emitNotes(Sema &S, const Violation &V) {
  for (const Note &N : V.Notes) {
    switch (N.Kind) {
    case EventKind::Delete:
      S.Diag(N.Loc, diag::note_inval_deleted);
      break;
    case EventKind::Destroy:
      S.Diag(N.Loc, diag::note_inval_destroyed);
      break;
    case EventKind::StorageReuse:
      S.Diag(N.Loc, diag::note_inval_storage_reused);
      break;
    case EventKind::ScopeEnd:
      S.Diag(N.Loc, diag::note_inval_lifetime_ends) << N.Decl;
      break;
    case EventKind::FullExprEnd:
      S.Diag(N.Loc, diag::note_inval_temporary_destroyed);
      break;
    case EventKind::HandlerEntry:
      if (N.Decl)
        S.Diag(N.Loc, diag::note_inval_handler_entry) << N.Decl;
      else
        S.Diag(N.Loc, diag::note_inval_handler_entry_temporary);
      break;
    }
  }
}

/// Emit \p V under \p Profile as diagnostic \p DiagID, with its notes.
static void emitViolation(Sema &S, StringRef Profile, const Violation &V,
                          unsigned DiagID) {
  SubjectKind Kind = V.Kind;
  if (!V.Subject &&
      (Kind == SubjectKind::Variable || Kind == SubjectKind::ReachedThrough))
    Kind = SubjectKind::Object;
  auto AddSubject = [&](auto &DB) {
    if (V.Subject)
      DB << V.Subject;
    else
      DB << "";
  };
  switch (V.R) {
  case Rule::UseAfterDelete:
  case Rule::UseAfterScope: {
    auto DB = S.Diag(V.Loc, DiagID);
    DB << Profile << static_cast<unsigned>(Kind);
    AddSubject(DB);
    DB << V.Select << (V.EveryPath ? 0u : 1u);
    break;
  }
  case Rule::DanglingReturn: {
    // The escaping object is a local variable or a temporary.
    auto DB = S.Diag(V.Loc, DiagID);
    DB << Profile << V.Select << (Kind == SubjectKind::Temporary ? 1u : 0u);
    AddSubject(DB);
    break;
  }
  case Rule::DanglingStore: {
    auto DB = S.Diag(V.Loc, DiagID);
    DB << Profile << (Kind == SubjectKind::Temporary ? 1u : 0u);
    AddSubject(DB);
    if (V.Destination)
      DB << static_cast<unsigned>(V.DestKind) << V.Destination;
    else
      DB << 3u << "";
    break;
  }
  case Rule::TooComplex:
    S.Diag(V.Loc, DiagID) << Profile << V.Select << V.Limit;
    break;
  }
  emitNotes(S, V);
}

void sema::runStdInvalidationChecks(Sema &S, const Decl *D, StringRef Profile) {
  if (!S.Profiles().isProfileLive(Profile))
    return;
  // Coroutine bodies are not analyzed; see ProfilesFrameworkInternals.rst,
  // "Known Gaps (std::invalidation)".
  if (const auto *FD = dyn_cast<FunctionDecl>(D);
      FD && isa_and_nonnull<CoroutineBodyStmt>(FD->getBody()))
    return;
  AnalysisDeclContext AC(/*Mgr=*/nullptr, D);
  Limits L;
  L.MaxCFGBlocks = S.getLangOpts().ProfilesInvalidationMaxCFGBlocks;
  SmallVector<Violation, 4> Violations;
  analyzeInvalidation(AC, L, Violations);
  if (Violations.empty())
    return;

  // Report in source order, one violation per site and rule. The analysis
  // produces violations in a deterministic order, which the stable sort
  // keeps among equal keys.
  const SourceManager &SM = S.getSourceManager();
  llvm::stable_sort(Violations, [&](const Violation &A, const Violation &B) {
    if (A.Loc != B.Loc)
      return SM.isBeforeInTranslationUnit(A.Loc, B.Loc);
    return A.R < B.R;
  });
  const Violation *Last = nullptr;
  for (const Violation &V : Violations) {
    if (Last && Last->Loc == V.Loc && Last->R == V.R)
      continue;
    Last = &V;
    unsigned DiagID = getRuleDiagID(V.R);
    if (S.Profiles().shouldEmitProfileViolation(Profile, DiagID, V.Loc,
                                                /*D=*/nullptr,
                                                /*PostParse=*/true))
      emitViolation(S, Profile, V, DiagID);
  }
}
