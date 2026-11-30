//===--- PointsTo.cpp - std::invalidation points-to analysis --------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
/// \file
/// The points-to fixpoint of the std::invalidation analysis.
///
//===----------------------------------------------------------------------===//

#include "PointsTo.h"
#include "clang/AST/Decl.h"

using namespace clang;

namespace clang::profiles::invalidation::detail {

TokenSet PointsToAnalysis::getSet(const PointsToState &S, OriginID O) const {
  const OriginMap &M =
      Ctx.Origins.isPersistent(O) ? S.Persistent : S.BlockLocal;
  if (const TokenSet *T = M.lookup(O))
    return *T;
  return SetF.getEmptySet();
}

bool PointsToAnalysis::hasValue(const PointsToState &S, OriginID O) const {
  const OriginMap &M =
      Ctx.Origins.isPersistent(O) ? S.Persistent : S.BlockLocal;
  return M.lookup(O) != nullptr;
}

void PointsToAnalysis::setSet(PointsToState &S, OriginID O, TokenSet T) {
  if (Ctx.Origins.isPersistent(O))
    S.Persistent = MapF.add(S.Persistent, O, T);
  else
    S.BlockLocal = MapF.add(S.BlockLocal, O, T);
}

PointsToState PointsToAnalysis::join(PointsToState A, PointsToState B) {
  OriginMap J = utils::join(
      A.Persistent, B.Persistent, MapF,
      [&](const TokenSet *X, const TokenSet *Y) {
        if (!X)
          return *Y;
        if (!Y)
          return *X;
        return utils::join(*X, *Y, SetF);
      },
      utils::JoinKind::Asymmetric);
  return PointsToState{J, MapF.getEmptyMap()};
}

PointsToState PointsToAnalysis::finishBlock(PointsToState S) {
  S.BlockLocal = MapF.getEmptyMap();
  return S;
}

void PointsToAnalysis::collectMemberCells(const PointsToState &S, RegionID R,
                                          TokenSet &Out) const {
  for (RegionID C : Ctx.Locs.getChildren(R)) {
    if (OriginID O = Ctx.Origins.findCell(C))
      Out = utils::join(Out, getSet(S, O), SetF);
    collectMemberCells(S, C, Out);
  }
}

void PointsToAnalysis::loadToken(const PointsToState &S, TokenID T,
                                 TokenSet &Out) {
  const Token Tk = Ctx.Locs.token(T);
  RegionID R = Tk.Target;
  if (!Ctx.Locs.isTracked(R)) {
    // Untracked memory holds a pointer to an object the body knows only as
    // the pointee of that memory.
    bool Collapsed = false;
    RegionID L = Ctx.Locs.getLoad(R, Collapsed);
    Out = SetF.add(Out, Ctx.Locs.getToken(L, Tk.Approx || Collapsed));
    return;
  }
  // A store through an enclosing object or an approximate token lands in
  // the enclosing object's cell, so every cell on the path counts.
  bool HasCell = false;
  for (RegionID A = R; A && Ctx.Locs.region(A).S == Step::Field;
       A = Ctx.Locs.region(A).Parent)
    if (OriginID O = Ctx.Origins.findCell(A); O && hasValue(S, O)) {
      Out = utils::join(Out, getSet(S, O), SetF);
      HasCell = true;
    }
  RegionID Root = Ctx.Locs.region(R).RootRegion;
  if (OriginID O = Ctx.Origins.findCell(Root); O && hasValue(S, O)) {
    Out = utils::join(Out, getSet(S, O), SetF);
    HasCell = true;
  }
  // So does every member's cell when the load reads a whole aggregate or
  // somewhere in an object.
  QualType Ty = Ctx.Locs.region(R).Type;
  if (Tk.Approx || (!Ty.isNull() && (Ty->isRecordType() || Ty->isArrayType())))
    collectMemberCells(S, R, Out);
  // A member of *this no store reached holds what it held on entry.
  if (!HasCell && Ctx.Locs.region(Root).Root == RootKind::This && R != Root) {
    bool Collapsed = false;
    RegionID L = Ctx.Locs.getLoad(R, Collapsed);
    Out = SetF.add(Out, Ctx.Locs.getToken(L, Tk.Approx || Collapsed));
  }
}

void PointsToAnalysis::clearMemberCells(PointsToState &S, RegionID R) {
  for (RegionID C : Ctx.Locs.getChildren(R)) {
    if (OriginID O = Ctx.Origins.findCell(C); O && hasValue(S, O))
      setSet(S, O, SetF.getEmptySet());
    clearMemberCells(S, C);
  }
}

void PointsToAnalysis::storeValue(PointsToState &S, TokenSet Locs, TokenSet Val,
                                  bool Strong) {
  unsigned NumLocs = 0;
  for (TokenID T : Locs) {
    (void)T;
    ++NumLocs;
  }
  for (TokenID T : Locs) {
    const Token Tk = Ctx.Locs.token(T);
    if (Tk.Poison || !Ctx.Locs.isTracked(Tk.Target))
      continue;
    RegionID R = Tk.Target;
    OriginID Cell = Ctx.Origins.getCell(R);
    QualType Ty = Ctx.Locs.region(R).Type;
    // One region stands for every element of an array, so a store to it
    // never replaces the others' values.
    bool Whole = !Tk.Approx && !(!Ty.isNull() && Ty->isArrayType());
    if (Strong && NumLocs == 1 && Whole) {
      setSet(S, Cell, Val);
      clearMemberCells(S, R);
    } else {
      setSet(S, Cell, utils::join(getSet(S, Cell), Val, SetF));
    }
  }
}

void PointsToAnalysis::resetCells(PointsToState &S, RegionID R) {
  if (OriginID O = Ctx.Origins.findCell(R); O && hasValue(S, O))
    S.Persistent = MapF.remove(S.Persistent, O);
  for (RegionID C : Ctx.Locs.getChildren(R))
    resetCells(S, C);
}

/// True if the token \p T designates storage that dies when region \p Q
/// expires: its target is \p Q or a subobject of it, or it is approximate
/// and its target encloses \p Q.
static bool diesWith(const Locations &Locs, const Token &T, RegionID Q) {
  return Locs.extends(T.Target, Q) || (T.Approx && Locs.extends(Q, T.Target));
}

PointsToState PointsToAnalysis::expire(PointsToState S,
                                       ArrayRef<RegionID> Dying,
                                       uint32_t KillID) {
  if (!Replaying)
    ++NumKills;
  llvm::SmallDenseSet<TokenID, 8> Affected;
  for (RegionID Q : Dying)
    for (TokenID T :
         Ctx.Locs.getLiveTokensWithRoot(Ctx.Locs.region(Q).RootRegion))
      if (diesWith(Ctx.Locs, Ctx.Locs.token(T), Q))
        Affected.insert(T);
  if (Affected.empty())
    return S;
  auto Rewrite = [&](const OriginMap &M) {
    OriginMap Out = M;
    for (const auto &[O, Set] : M) {
      if (llvm::none_of(Set, [&](TokenID T) { return Affected.count(T); }))
        continue;
      TokenSet NewSet = SetF.getEmptySet();
      for (TokenID T : Set) {
        if (Affected.count(T)) {
          const Token Tk = Ctx.Locs.token(T);
          T = Ctx.Locs.getToken(Tk.Target, Tk.Approx, KillID + 1);
        }
        NewSet = SetF.add(NewSet, T);
      }
      Out = MapF.add(Out, O, NewSet);
      if (!Replaying)
        ++NumPoisonRewrites;
    }
    return Out;
  };
  S.Persistent = Rewrite(S.Persistent);
  S.BlockLocal = Rewrite(S.BlockLocal);
  return S;
}

PointsToState PointsToAnalysis::transfer(PointsToState S, const Fact &F) {
  switch (F.Kind) {
  case FactKind::Issue: {
    TokenSet T = SetF.add(SetF.getEmptySet(), F.Tok);
    setSet(S, F.Dst, F.Overwrite ? T : utils::join(getSet(S, F.Dst), T, SetF));
    return S;
  }
  case FactKind::Copy: {
    TokenSet Src = getSet(S, F.Src);
    if (F.Fresh) {
      TokenSet Live = SetF.getEmptySet();
      for (TokenID T : Src)
        Live = SetF.add(Live, Ctx.Locs.getLive(T));
      Src = Live;
    }
    setSet(S, F.Dst,
           F.Overwrite ? Src : utils::join(getSet(S, F.Dst), Src, SetF));
    return S;
  }
  case FactKind::Field: {
    TokenSet Out = F.Overwrite ? SetF.getEmptySet() : getSet(S, F.Dst);
    for (TokenID T : getSet(S, F.Src)) {
      const Token Tk = Ctx.Locs.token(T);
      // Somewhere in an object is somewhere in each of its members too, and
      // a member past the depth cap is somewhere in its prefix.
      if (Tk.Approx)
        ;
      else if (Ctx.Locs.region(Tk.Target).Depth >= MaxPathDepth)
        T = Ctx.Locs.getToken(Tk.Target, true, Tk.Poison);
      else
        T = Ctx.Locs.getToken(Ctx.Locs.getField(Tk.Target, F.Field), false,
                              Tk.Poison);
      Out = SetF.add(Out, T);
    }
    setSet(S, F.Dst, Out);
    return S;
  }
  case FactKind::Load: {
    TokenSet Out = F.Overwrite ? SetF.getEmptySet() : getSet(S, F.Dst);
    for (TokenID T : getSet(S, F.Src))
      loadToken(S, T, Out);
    setSet(S, F.Dst, Out);
    return S;
  }
  case FactKind::Store:
    storeValue(S, getSet(S, F.Dst), getSet(S, F.Src), F.Strong);
    return S;
  case FactKind::Expire: {
    SmallVector<RegionID, 4> Dying;
    for (TokenID T : getSet(S, F.Src)) {
      const Token &Tk = Ctx.Locs.token(T);
      if (!Tk.Poison)
        Dying.push_back(Tk.Target);
    }
    if (Dying.empty())
      return S;
    S = expire(S, Dying, F.ID);
    // A dead region's cells leave the state; nothing reads them again.
    for (RegionID R : Dying)
      if (Ctx.Locs.isTracked(R))
        resetCells(S, R);
    return S;
  }
  case FactKind::ExpireRoot: {
    RegionID R = Ctx.Locs.findRoot(F.Root, F.Key);
    if (!R)
      return S;
    S = expire(S, R, F.ID);
    resetCells(S, R);
    return S;
  }
  case FactKind::Reset:
    resetCells(S, F.Reg);
    return S;
  case FactKind::Havoc: {
    TokenSet Locs = getSet(S, F.Dst);
    if (!Locs.isSingleton())
      return S;
    const Token Tk = Ctx.Locs.token(*Locs.begin());
    if (Tk.Poison || Tk.Approx || !Ctx.Locs.isTracked(Tk.Target))
      return S;
    if (OriginID O = Ctx.Origins.findCell(Tk.Target); O && hasValue(S, O))
      setSet(S, O, SetF.getEmptySet());
    clearMemberCells(S, Tk.Target);
    return S;
  }
  case FactKind::Clear:
    // An empty cell differs from a missing one: a member of *this without a
    // cell holds its entry value.
    if (Ctx.Origins.info(F.Dst).IsCell || hasValue(S, F.Dst))
      setSet(S, F.Dst, SetF.getEmptySet());
    return S;
  case FactKind::Use:
  case FactKind::Escape:
    return S;
  }
  llvm_unreachable("unknown fact kind");
}

} // namespace clang::profiles::invalidation::detail
