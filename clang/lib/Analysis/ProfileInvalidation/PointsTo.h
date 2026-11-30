//===--- PointsTo.h - std::invalidation points-to analysis ------*- C++ -*-===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
/// \file
/// The points-to fixpoint of the std::invalidation analysis: the tokens each
/// origin holds at each block entry, with kills rewriting the tokens they
/// reach into poisoned ones. See clang/docs/ProfilesFrameworkInternals.rst,
/// "The std::invalidation Flow Analysis".
///
//===----------------------------------------------------------------------===//

#ifndef LLVM_CLANG_LIB_ANALYSIS_PROFILEINVALIDATION_POINTSTO_H
#define LLVM_CLANG_LIB_ANALYSIS_PROFILEINVALIDATION_POINTSTO_H

#include "Dataflow.h"
#include "Facts.h"
#include "Utils.h"
#include "llvm/ADT/DenseSet.h"

namespace clang::profiles::invalidation::detail {

using TokenSet = utils::SetTy<TokenID>;
using OriginMap = utils::MapTy<OriginID, TokenSet>;

/// The state at a program point: the tokens of each origin that has a value.
/// Persistent origins and block-local ones live in separate maps, so a block
/// drops its block-local values at its end and a join merges only the
/// persistent ones.
struct PointsToState {
  OriginMap Persistent = OriginMap(nullptr);
  OriginMap BlockLocal = OriginMap(nullptr);

  bool operator==(const PointsToState &O) const {
    return Persistent == O.Persistent && BlockLocal == O.BlockLocal;
  }
  bool operator!=(const PointsToState &O) const { return !(*this == O); }
};

/// The points-to fixpoint over the facts of one body.
class PointsToAnalysis
    : public DataflowAnalysis<PointsToAnalysis, PointsToState, FactManager> {
  BodyContext &Ctx;
  const Limits &L;
  OriginMap::Factory &MapF;
  TokenSet::Factory &SetF;

  /// The value of every member cell of \p R, not entering \p R's own cell.
  void collectMemberCells(const PointsToState &S, RegionID R,
                          TokenSet &Out) const;
  /// Add the values stored in the region \p T designates to \p Out.
  void loadToken(const PointsToState &S, TokenID T, TokenSet &Out);
  /// Store \p Val into the tracked regions \p Locs designates.
  void storeValue(PointsToState &S, TokenSet Locs, TokenSet Val, bool Strong);
  /// Empty the cells of the members of \p R that have a value.
  void clearMemberCells(PointsToState &S, RegionID R);
  /// Remove the cells of \p R and its members from \p S.
  void resetCells(PointsToState &S, RegionID R);
  /// Poison every live token in \p S whose target dies when the regions
  /// \p Dying expire; \p KillID is the kill fact.
  PointsToState expire(PointsToState S, llvm::ArrayRef<RegionID> Dying,
                       uint32_t KillID);

public:
  /// True while the checker replays facts: the statistics do not count.
  bool Replaying = false;
  /// Statistics of the fixpoint.
  unsigned NumKills = 0;
  unsigned NumPoisonRewrites = 0;

  PointsToAnalysis(const CFG &Cfg, AnalysisDeclContext &AC, BodyContext &Ctx,
                   const Limits &L, OriginMap::Factory &MapF,
                   TokenSet::Factory &SetF)
      : DataflowAnalysis(Cfg, AC, Ctx.Facts), Ctx(Ctx), L(L), MapF(MapF),
        SetF(SetF) {}

  StringRef getAnalysisName() const { return "StdInvalidationPointsTo"; }
  PointsToState getInitialState() { return PointsToState(); }
  PointsToState join(PointsToState A, PointsToState B);
  PointsToState finishBlock(PointsToState S);
  PointsToState transfer(PointsToState S, const Fact &F);
  /// True while the regions and tokens stay within the limits.
  bool withinLimits() const {
    return Ctx.Locs.getNumRegions() <= L.MaxLocations &&
           Ctx.Locs.getNumTokens() <= L.MaxTokens;
  }

  /// The tokens origin \p O holds in \p S.
  TokenSet getSet(const PointsToState &S, OriginID O) const;
  /// True if \p O has a value in \p S.
  bool hasValue(const PointsToState &S, OriginID O) const;
  void setSet(PointsToState &S, OriginID O, TokenSet T);
};

} // namespace clang::profiles::invalidation::detail

#endif // LLVM_CLANG_LIB_ANALYSIS_PROFILEINVALIDATION_POINTSTO_H
