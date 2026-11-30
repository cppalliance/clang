//===--- Checker.cpp - std::invalidation violation checker ----------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
/// \file
/// The replay that turns the std::invalidation points-to states into
/// violations.
///
//===----------------------------------------------------------------------===//

#include "Checker.h"
#include "clang/AST/ASTContext.h"
#include "clang/AST/Expr.h"
#include "clang/Basic/SourceManager.h"

using namespace clang;

namespace clang::profiles::invalidation::detail {

namespace {

/// The replay of one body's facts.
class Checker {
  PointsToAnalysis &PT;
  BodyContext &Ctx;
  const SourceManager &SM;
  SmallVectorImpl<Violation> &Out;

  /// Name the object region \p R belongs to in \p V.
  void setSubject(RegionID R, Violation &V) const;
  /// Name the memory of region \p R, which outlives the body, as \p V's
  /// destination.
  void setDestination(RegionID R, Violation &V) const;
  /// Report a use at \p Site of the value \p Set if it holds a poisoned
  /// token.
  void checkValue(TokenSet Set, const Expr *Site);
  void checkStore(const PointsToState &S, const Fact &F);
  /// Report \p F if its value may point to a live local region.
  void checkEscape(const PointsToState &S, const Fact &F);

public:
  Checker(PointsToAnalysis &PT, BodyContext &Ctx,
          SmallVectorImpl<Violation> &Out)
      : PT(PT), Ctx(Ctx), SM(Ctx.AST.getSourceManager()), Out(Out) {}

  void replay(const CFG &Cfg);
};

} // namespace

void Checker::setSubject(RegionID R, Violation &V) const {
  const Locations &Locs = Ctx.Locs;
  RegionID Root = Locs.region(R).RootRegion;
  switch (Locs.region(Root).Root) {
  case RootKind::Local:
  case RootKind::Static:
  case RootKind::Capture:
    V.Kind = SubjectKind::Variable;
    V.Subject = Locs.getRootDecl(Root);
    return;
  case RootKind::Param:
  case RootKind::Ld:
    V.Kind = SubjectKind::ReachedThrough;
    V.Subject = Locs.getReachedThrough(Root);
    return;
  case RootKind::Heap:
    V.Kind = SubjectKind::Heap;
    return;
  case RootKind::Temp:
    V.Kind = SubjectKind::Temporary;
    return;
  case RootKind::Literal:
  case RootKind::This:
  case RootKind::Ret:
    V.Kind = SubjectKind::Object;
    return;
  }
}

void Checker::checkValue(TokenSet Set, const Expr *Site) {
  const Fact *Event = nullptr;
  TokenID Poisoned;
  bool AnyLive = false;
  for (TokenID T : Set) {
    const Token &Tk = Ctx.Locs.token(T);
    if (!Tk.Poison) {
      AnyLive = true;
      continue;
    }
    // The note names the earliest kill, by location, of the ones that reach
    // this use.
    const Fact &Ev = Ctx.Facts.get(Tk.Poison - 1);
    if (!Event || SM.isBeforeInTranslationUnit(Ev.Loc, Event->Loc) ||
        (Ev.Loc == Event->Loc && Ev.ID < Event->ID)) {
      Event = &Ev;
      Poisoned = T;
    }
  }
  if (!Event)
    return;
  Violation V;
  switch (Event->Event) {
  case EventKind::Delete:
  case EventKind::Destroy:
  case EventKind::StorageReuse:
    V.R = Rule::UseAfterDelete;
    V.Select = static_cast<unsigned>(Event->Event) -
               static_cast<unsigned>(EventKind::Delete);
    break;
  case EventKind::ScopeEnd:
  case EventKind::HandlerEntry:
    V.R = Rule::UseAfterScope;
    V.Select = 0;
    break;
  case EventKind::FullExprEnd:
    V.R = Rule::UseAfterScope;
    V.Select = 1;
    break;
  }
  V.Loc = Site->getExprLoc();
  V.EveryPath = !AnyLive;
  setSubject(Ctx.Locs.token(Poisoned).Target, V);
  V.Notes.push_back({Event->Event, Event->Loc, Event->Decl});
  Out.push_back(std::move(V));
}

void Checker::checkStore(const PointsToState &S, const Fact &F) {
  // Storing into memory the analysis does not track, or that outlives the
  // body, uses the stored value.
  bool UsesValue = false;
  RegionID Outliving;
  for (TokenID T : PT.getSet(S, F.Dst)) {
    const Token &Tk = Ctx.Locs.token(T);
    if (!Ctx.Locs.isLocal(Tk.Target))
      UsesValue = true;
    if (!Outliving && !Tk.Poison && Ctx.Locs.outlivesBody(Tk.Target))
      Outliving = Tk.Target;
  }
  TokenSet Value = PT.getSet(S, F.Src);
  if (UsesValue)
    checkValue(Value, F.E);
  if (!Outliving)
    return;
  // Storing a pointer to a live local region there lets it outlive its
  // object; a dead one is the use's to report.
  for (TokenID T : Value) {
    const Token &Tk = Ctx.Locs.token(T);
    if (Tk.Poison || !Ctx.Locs.isLocal(Tk.Target))
      continue;
    Violation V;
    V.R = Rule::DanglingStore;
    V.Loc = F.E->getExprLoc();
    setSubject(Tk.Target, V);
    setDestination(Outliving, V);
    Out.push_back(std::move(V));
    return;
  }
}

void Checker::setDestination(RegionID R, Violation &V) const {
  const Locations &Locs = Ctx.Locs;
  RegionID Root = Locs.region(R).RootRegion;
  switch (Locs.region(Root).Root) {
  case RootKind::This: {
    // The member of *this the first step names.
    while (Locs.region(R).Depth > 1)
      R = Locs.region(R).Parent;
    V.DestKind = DestinationKind::Member;
    V.Destination = Locs.region(R).Field;
    return;
  }
  case RootKind::Static:
  case RootKind::Capture:
    V.DestKind = DestinationKind::Variable;
    V.Destination = Locs.getRootDecl(Root);
    return;
  default:
    V.DestKind = DestinationKind::ReachedThrough;
    V.Destination = Locs.getReachedThrough(Root);
    return;
  }
}

void Checker::checkEscape(const PointsToState &S, const Fact &F) {
  // A dead local is reported by the use the escape also is.
  for (TokenID T : PT.getSet(S, F.Src)) {
    const Token &Tk = Ctx.Locs.token(T);
    if (Tk.Poison || !Ctx.Locs.isLocal(Tk.Target))
      continue;
    Violation V;
    V.R = Rule::DanglingReturn;
    V.Loc = F.E->getExprLoc();
    V.Select = F.Throw ? 1 : 0;
    setSubject(Tk.Target, V);
    Out.push_back(std::move(V));
    return;
  }
}

void Checker::replay(const CFG &Cfg) {
  PT.Replaying = true;
  for (const CFGBlock *B : Cfg) {
    std::optional<PointsToState> In = PT.getInState(B);
    if (!In)
      continue;
    PointsToState S = *In;
    for (const Fact *F : Ctx.Facts.getFacts(B)) {
      if (F->Kind == FactKind::Use)
        checkValue(PT.getSet(S, F->Src), F->E);
      else if (F->Kind == FactKind::Store)
        checkStore(S, *F);
      else if (F->Kind == FactKind::Escape)
        checkEscape(S, *F);
      S = PT.transfer(S, *F);
    }
  }
  PT.Replaying = false;
}

void checkViolations(PointsToAnalysis &PT, BodyContext &Ctx, const CFG &Cfg,
                     SmallVectorImpl<Violation> &Out) {
  Checker(PT, Ctx, Out).replay(Cfg);
}

} // namespace clang::profiles::invalidation::detail
