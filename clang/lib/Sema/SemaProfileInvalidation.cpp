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
#include "clang/Analysis/Analyses/ProfileInvalidation/InvalidationAnalysis.h"
#include "clang/Analysis/AnalysisDeclContext.h"
#include "clang/Sema/Sema.h"
#include "clang/Sema/SemaProfiles.h"

using namespace clang;

void sema::runStdInvalidationChecks(Sema &S, const Decl *D, StringRef Profile) {
  if (!S.Profiles().isProfileLive(Profile))
    return;
  AnalysisDeclContext AC(/*Mgr=*/nullptr, D);
  profiles::invalidation::analyzeInvalidation(AC);
}
