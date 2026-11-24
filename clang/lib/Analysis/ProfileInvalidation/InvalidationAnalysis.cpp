//===--- InvalidationAnalysis.cpp - std::invalidation analysis ------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
/// \file
/// The driver of the std::invalidation flow analysis: builds the CFG it
/// analyzes and records the analysis statistics.
///
//===----------------------------------------------------------------------===//

#include "clang/Analysis/Analyses/ProfileInvalidation/InvalidationAnalysis.h"
#include "clang/Analysis/AnalysisDeclContext.h"
#include "clang/Analysis/CFG.h"
#include "llvm/ADT/Statistic.h"

using namespace clang;

#define DEBUG_TYPE "std-invalidation"

/// The bodies whose CFG the analysis built.
STATISTIC(NumBodiesAnalyzed,
          "Number of bodies the std::invalidation analysis ran on");
/// The blocks of those CFGs.
STATISTIC(NumCFGBlocks,
          "Number of CFG blocks the std::invalidation analysis built");

void profiles::invalidation::analyzeInvalidation(AnalysisDeclContext &AC) {
  // The CFG shape the analysis requires; ProfilesFrameworkInternals.rst, "The
  // std::invalidation Implementation Map", gives each option's reason.
  CFG::BuildOptions &Options = AC.getCFGBuildOptions();
  Options.PruneTriviallyFalseEdges = false;
  Options.AddEHEdges = true;
  Options.AddInitializers = true;
  Options.AddImplicitDtors = true;
  Options.AddLifetime = true;
  Options.AddTemporaryDtors = true;
  Options.AddCXXDefaultInitExprInCtors = true;
  Options.AddCXXDefaultInitExprInAggregates = true;
  Options.setAllAlwaysAdd();
  const CFG *Cfg = AC.getCFG();
  if (!Cfg)
    return;
  ++NumBodiesAnalyzed;
  NumCFGBlocks += Cfg->getNumBlockIDs();
}
