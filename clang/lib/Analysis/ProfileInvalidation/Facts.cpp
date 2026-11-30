//===--- Facts.cpp - std::invalidation facts and origins ------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
/// \file
/// The facts and origins of the std::invalidation analysis.
///
//===----------------------------------------------------------------------===//

#include "Facts.h"
#include "clang/AST/Decl.h"
#include "clang/AST/Expr.h"
#include "clang/Analysis/CFG.h"
#include "llvm/Support/raw_ostream.h"

using namespace clang;

namespace clang::profiles::invalidation::detail {

OriginID OriginTable::create() {
  Origins.emplace_back();
  return OriginID{static_cast<uint32_t>(Origins.size() - 1)};
}

OriginID OriginTable::getCell(RegionID R) {
  auto [It, Inserted] = CellOf.try_emplace(R);
  if (!Inserted)
    return It->second;
  OriginID O = create();
  OriginInfo &Info = info(O);
  Info.IsCell = true;
  Info.Cell = R;
  Info.Persistent = true;
  It->second = O;
  return O;
}

OriginID OriginTable::findCell(RegionID R) const {
  auto It = CellOf.find(R);
  return It == CellOf.end() ? OriginID{} : It->second;
}

Fact &FactManager::create(FactKind K) {
  Fact &F = Storage.emplace_back();
  F.Kind = K;
  F.ID = Storage.size() - 1;
  return F;
}

ArrayRef<const Fact *> FactManager::getFacts(const CFGBlock *B) const {
  return BlockFacts[B->getBlockID()];
}

/// Print region \p R as its root and member path.
static void printRegion(raw_ostream &OS, const Locations &Locs, RegionID R) {
  const Region &Rg = Locs.region(R);
  if (Rg.S == Step::Field) {
    printRegion(OS, Locs, Rg.Parent);
    OS << '.' << Rg.Field->getName();
    return;
  }
  switch (Rg.Root) {
  case RootKind::Local:
    OS << "Local";
    break;
  case RootKind::Param:
    OS << "Param";
    break;
  case RootKind::Static:
    OS << "Static";
    break;
  case RootKind::Literal:
    OS << "Literal";
    return;
  case RootKind::This:
    OS << "This";
    return;
  case RootKind::Heap:
    OS << "Heap#" << R.Value;
    return;
  case RootKind::Ret:
    OS << "Ret#" << R.Value;
    return;
  case RootKind::Capture:
    OS << "Capture";
    break;
  case RootKind::Ld:
    OS << "Ld(";
    printRegion(OS, Locs, Rg.Parent);
    OS << ')';
    return;
  case RootKind::Temp:
    OS << "Temp#" << R.Value;
    return;
  }
  if (const NamedDecl *D = Locs.getRootDecl(R))
    OS << '(' << D->getName() << ')';
}

/// Print token \p T as exact(R) or under(R), with its poison.
static void printToken(raw_ostream &OS, const Locations &Locs, TokenID T) {
  const Token &Tk = Locs.token(T);
  OS << (Tk.Approx ? "under(" : "exact(");
  printRegion(OS, Locs, Tk.Target);
  OS << ')';
  if (Tk.Poison)
    OS << "!" << (Tk.Poison - 1);
}

void dumpFact(raw_ostream &OS, const BodyContext &Ctx, const Fact &F) {
  OS << "  #" << F.ID << ' ';
  auto Origin = [&](OriginID O) {
    OS << 'o' << O.Value;
    const OriginInfo &Info = Ctx.Origins.info(O);
    if (Info.IsCell) {
      OS << '[';
      printRegion(OS, Ctx.Locs, Info.Cell);
      OS << ']';
    }
  };
  switch (F.Kind) {
  case FactKind::Issue:
    OS << "Issue ";
    Origin(F.Dst);
    OS << (F.Overwrite ? " := " : " += ");
    printToken(OS, Ctx.Locs, F.Tok);
    break;
  case FactKind::Copy:
    OS << "Copy ";
    Origin(F.Dst);
    OS << (F.Overwrite ? " := " : " += ");
    Origin(F.Src);
    if (F.Fresh)
      OS << " fresh";
    break;
  case FactKind::Field:
    OS << "Field ";
    Origin(F.Dst);
    OS << " := ";
    Origin(F.Src);
    OS << '.' << F.Field->getName();
    break;
  case FactKind::Load:
    OS << "Load ";
    Origin(F.Dst);
    OS << (F.Overwrite ? " := *" : " += *");
    Origin(F.Src);
    break;
  case FactKind::Store:
    OS << "Store *";
    Origin(F.Dst);
    OS << (F.Strong ? " := " : " += ");
    Origin(F.Src);
    break;
  case FactKind::Expire:
    OS << "Expire ";
    Origin(F.Src);
    break;
  case FactKind::ExpireRoot:
    OS << "ExpireRoot ";
    if (RegionID R = Ctx.Locs.findRoot(F.Root, F.Key))
      printRegion(OS, Ctx.Locs, R);
    else
      OS << "(unnamed)";
    break;
  case FactKind::Reset:
    OS << "Reset ";
    printRegion(OS, Ctx.Locs, F.Reg);
    break;
  case FactKind::Havoc:
    OS << "Havoc *";
    Origin(F.Dst);
    break;
  case FactKind::Clear:
    OS << "Clear ";
    Origin(F.Dst);
    break;
  case FactKind::Use:
    OS << "Use ";
    Origin(F.Src);
    break;
  case FactKind::Escape:
    OS << (F.Throw ? "Escape(throw) " : "Escape(return) ");
    Origin(F.Src);
    break;
  }
  OS << '\n';
}

} // namespace clang::profiles::invalidation::detail
