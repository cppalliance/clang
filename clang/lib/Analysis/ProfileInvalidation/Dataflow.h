//===--- Dataflow.h - std::invalidation dataflow driver ---------*- C++ -*-===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
/// \file
/// The forward worklist driver of the std::invalidation flow analysis,
/// adapted from clang/lib/Analysis/LifetimeSafety/Dataflow.h at 2549a2c39b4b:
/// it is forward only, stores the state at block entries only (the checker
/// replays a block from its entry state), drops the block-local half of a
/// block's exit state, seeds the blocks no path reaches from the entry
/// state, and stops at a budget of block visits. See
/// clang/docs/ProfilesFrameworkInternals.rst, "The std::invalidation Flow
/// Analysis".
///
//===----------------------------------------------------------------------===//

#ifndef LLVM_CLANG_LIB_ANALYSIS_PROFILEINVALIDATION_DATAFLOW_H
#define LLVM_CLANG_LIB_ANALYSIS_PROFILEINVALIDATION_DATAFLOW_H

#include "clang/Analysis/AnalysisDeclContext.h"
#include "clang/Analysis/CFG.h"
#include "clang/Analysis/FlowSensitive/DataflowWorklist.h"
#include "llvm/ADT/DenseMap.h"
#include "llvm/Support/TimeProfiler.h"
#include <optional>

namespace clang::profiles::invalidation::detail {

/// A forward dataflow driver over the facts of each CFG block, in the CRTP
/// style of LifetimeSafety's driver. \p Derived provides:
/// - \c StringRef getAnalysisName() const;
/// - \c Lattice getInitialState(); the state at the entry block;
/// - \c Lattice join(Lattice, Lattice); the state where paths meet;
/// - \c Lattice transfer(Lattice, const FactT &); one fact's effect;
/// - \c Lattice finishBlock(Lattice); applied to a block's exit state;
/// - \c bool withinLimits() const; false stops the run.
///
/// A block no path from the entry reaches starts from the state after the
/// entry block, so the analysis checks unreachable code too.
///
/// \p FactMgrT provides \c getFacts(const CFGBlock *), the facts of a block
/// in order.
template <typename Derived, typename LatticeType, typename FactMgrT>
class DataflowAnalysis {
public:
  using Lattice = LatticeType;

private:
  const CFG &Cfg;
  AnalysisDeclContext &AC;

  /// The state on entry to each block the analysis reached.
  llvm::DenseMap<const CFGBlock *, Lattice> InStates;

  unsigned BlockVisits = 0;

protected:
  FactMgrT &FactMgr;

  DataflowAnalysis(const CFG &Cfg, AnalysisDeclContext &AC, FactMgrT &FactMgr)
      : Cfg(Cfg), AC(AC), FactMgr(FactMgr) {}

public:
  /// Run to a fixpoint. Returns false, leaving the states incomplete, if
  /// more than \p MaxBlockVisits block visits would be needed or the derived
  /// analysis left its limits.
  bool run(unsigned MaxBlockVisits) {
    Derived &D = static_cast<Derived &>(*this);
    llvm::TimeTraceScope Time(D.getAnalysisName());

    ForwardDataflowWorklist W(Cfg, AC);
    const CFGBlock *Start = &Cfg.getEntry();
    InStates[Start] = D.getInitialState();
    W.enqueueBlock(Start);
    std::optional<Lattice> EntryOut;
    while (true) {
      while (const CFGBlock *B = W.dequeue()) {
        if (++BlockVisits > MaxBlockVisits)
          return false;
        Lattice StateOut = D.finishBlock(transferBlock(B, *getInState(B)));
        if (!D.withinLimits())
          return false;
        if (B == Start && !EntryOut)
          EntryOut = StateOut;
        for (const CFGBlock *Succ : B->succs()) {
          if (!Succ)
            continue;
          std::optional<Lattice> OldInState = getInState(Succ);
          Lattice NewInState =
              !OldInState ? StateOut : D.join(*OldInState, StateOut);
          if (!OldInState || NewInState != *OldInState) {
            InStates[Succ] = NewInState;
            W.enqueueBlock(Succ);
          }
        }
      }
      // Seed the unreached block that comes first in the source (the CFG
      // numbers blocks backward, so the highest ID) and resume; the blocks
      // it reaches follow from it.
      const CFGBlock *Unreached = nullptr;
      for (const CFGBlock *B : Cfg)
        if (!InStates.count(B) &&
            (!Unreached || B->getBlockID() > Unreached->getBlockID()))
          Unreached = B;
      if (!Unreached || !EntryOut)
        return true;
      InStates[Unreached] = *EntryOut;
      W.enqueueBlock(Unreached);
    }
  }

  /// The state on entry to \p B, or none if the analysis never reached it.
  std::optional<Lattice> getInState(const CFGBlock *B) const {
    auto It = InStates.find(B);
    if (It == InStates.end())
      return std::nullopt;
    return It->second;
  }

  /// The number of block visits the last run made.
  unsigned getBlockVisits() const { return BlockVisits; }

protected:
  /// The state after the facts of \p Block, applied in order to \p State.
  Lattice transferBlock(const CFGBlock *Block, Lattice State) {
    Derived &D = static_cast<Derived &>(*this);
    for (const auto *F : FactMgr.getFacts(Block))
      State = D.transfer(State, *F);
    return State;
  }
};

} // namespace clang::profiles::invalidation::detail

#endif // LLVM_CLANG_LIB_ANALYSIS_PROFILEINVALIDATION_DATAFLOW_H
