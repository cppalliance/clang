//===--- InvalidationAnalysis.cpp - std::invalidation analysis ------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
/// \file
/// The driver of the std::invalidation flow analysis: builds the CFG it
/// analyzes, runs the fact generator, the points-to fixpoint, and the
/// checker, and records the analysis statistics.
///
//===----------------------------------------------------------------------===//

#include "clang/Analysis/Analyses/ProfileInvalidation/InvalidationAnalysis.h"
#include "Checker.h"
#include "FactGenerator.h"
#include "PointsTo.h"
#include "clang/AST/ASTContext.h"
#include "clang/Analysis/AnalysisDeclContext.h"
#include "clang/Analysis/CFG.h"
#include "llvm/ADT/Statistic.h"
#include "llvm/Support/Debug.h"

using namespace clang;
using namespace clang::profiles::invalidation;
using namespace clang::profiles::invalidation::detail;

#define DEBUG_TYPE "std-invalidation"

/// The bodies whose CFG the analysis built.
STATISTIC(NumBodiesAnalyzed,
          "Number of bodies the std::invalidation analysis ran on");
/// The blocks of those CFGs.
STATISTIC(NumCFGBlocks,
          "Number of CFG blocks the std::invalidation analysis built");
/// The facts the generator extracted.
STATISTIC(NumFacts, "Number of std::invalidation facts generated");
/// The regions interned.
STATISTIC(NumRegions, "Number of std::invalidation regions interned");
/// The tokens interned, poisoned ones included.
STATISTIC(NumTokens, "Number of std::invalidation tokens interned");
/// The origins created.
STATISTIC(NumOrigins, "Number of std::invalidation origins created");
/// The block visits of the points-to fixpoints.
STATISTIC(NumBlockVisits, "Number of std::invalidation block visits");
/// The kill transfers of the points-to fixpoints.
STATISTIC(NumKills, "Number of std::invalidation kills applied");
/// The origin values a kill rewrote with poisoned tokens.
STATISTIC(NumPoisonRewrites,
          "Number of std::invalidation origin values poisoned by a kill");
/// The bodies whose fixpoint ran out of block visits.
STATISTIC(NumOverBudget,
          "Number of bodies the std::invalidation analysis stopped early");

/// The block visits the points-to fixpoint may make per CFG block (the visit
/// budget); see ProfilesFrameworkInternals.rst, "The std::invalidation Flow
/// Analysis".
static constexpr unsigned MaxBlockVisitsPerBlock = 64;

void profiles::invalidation::analyzeInvalidation(
    AnalysisDeclContext &AC, SmallVectorImpl<Violation> &Out) {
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

  BodyContext Ctx(AC.getASTContext(), Cfg->getNumBlockIDs());
  generateFacts(Ctx, AC, *Cfg);
  LLVM_DEBUG({
    llvm::dbgs() << "std::invalidation facts:\n";
    for (const CFGBlock *B : *Cfg) {
      llvm::dbgs() << " B" << B->getBlockID() << ":\n";
      for (const Fact *F : Ctx.Facts.getFacts(B))
        dumpFact(llvm::dbgs(), Ctx, *F);
    }
  });

  OriginMap::Factory MapF;
  TokenSet::Factory SetF;
  PointsToAnalysis PT(*Cfg, AC, Ctx, MapF, SetF);
  bool Converged = PT.run(MaxBlockVisitsPerBlock * Cfg->getNumBlockIDs());
  NumBlockVisits += PT.getBlockVisits();
  NumKills += PT.NumKills;
  NumPoisonRewrites += PT.NumPoisonRewrites;
  if (Converged)
    checkViolations(PT, Ctx, *Cfg, Out);
  else
    ++NumOverBudget;
  NumFacts += Ctx.Facts.size();
  NumRegions += Ctx.Locs.getNumRegions();
  NumTokens += Ctx.Locs.getNumTokens();
  NumOrigins += Ctx.Origins.size();
}
