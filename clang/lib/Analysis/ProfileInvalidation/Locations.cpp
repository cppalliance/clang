//===--- Locations.cpp - std::invalidation regions and tokens -------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
/// \file
/// The interned regions and tokens of the std::invalidation analysis.
///
//===----------------------------------------------------------------------===//

#include "Locations.h"
#include "clang/AST/Decl.h"

using namespace clang;

namespace clang::profiles::invalidation::detail {

/// The interning key kind of a member step; root kinds use their RootKind.
static constexpr unsigned FieldKeyKind = 255;

Locations::Locations() {
  // ID 0 is "none" for both.
  Regions.emplace_back();
  Tokens.emplace_back();
}

RegionID Locations::intern(const Region &R, unsigned KeyKind,
                           const void *KeyPtr) {
  auto [It, Inserted] =
      RegionMap.try_emplace(std::make_tuple(KeyKind, KeyPtr, R.Parent.Value,
                                            static_cast<const void *>(R.Field)),
                            RegionID{static_cast<uint32_t>(Regions.size())});
  if (!Inserted)
    return It->second;
  RegionID ID = It->second;
  Regions.push_back(R);
  Region &New = Regions.back();
  if (!New.RootRegion)
    New.RootRegion = ID;
  if (New.S != Step::Root)
    Children[New.Parent].push_back(ID);
  return ID;
}

RegionID Locations::getRoot(RootKind K, const void *Key, QualType Ty) {
  Region R;
  R.Root = K;
  R.Key = Key;
  R.Type = Ty;
  return intern(R, static_cast<unsigned>(K), Key);
}

RegionID Locations::getField(RegionID Base, const FieldDecl *F) {
  if (F->getParent()->isUnion())
    return Base;
  const Region &B = region(Base);
  Region R;
  R.Root = B.Root;
  R.Key = B.Key;
  R.Parent = Base;
  R.S = Step::Field;
  R.Field = F;
  R.RootRegion = B.RootRegion;
  R.Depth = B.Depth + 1;
  R.Type = F->getType();
  return intern(R, FieldKeyKind, nullptr);
}

TokenID Locations::getToken(RegionID R, bool Approx, uint32_t Poison) {
  auto [It, Inserted] = TokenMap.try_emplace(
      std::make_tuple(R.Value, static_cast<unsigned>(Approx), Poison),
      TokenID{static_cast<uint32_t>(Tokens.size())});
  if (!Inserted)
    return It->second;
  Tokens.push_back({R, Approx, Poison});
  if (!Poison)
    LiveTokensByRoot[region(R).RootRegion].push_back(It->second);
  return It->second;
}

TokenID Locations::getLive(TokenID T) {
  const Token &Tk = token(T);
  if (!Tk.Poison)
    return T;
  return getToken(Tk.Target, Tk.Approx);
}

ArrayRef<TokenID> Locations::getLiveTokensWithRoot(RegionID Root) const {
  auto It = LiveTokensByRoot.find(Root);
  if (It == LiveTokensByRoot.end())
    return {};
  return It->second;
}

ArrayRef<RegionID> Locations::getChildren(RegionID R) const {
  auto It = Children.find(R);
  if (It == Children.end())
    return {};
  return It->second;
}

bool Locations::extends(RegionID P, RegionID Q) const {
  if (region(P).RootRegion != region(Q).RootRegion)
    return false;
  unsigned QDepth = region(Q).Depth;
  while (region(P).Depth > QDepth)
    P = region(P).Parent;
  return P == Q;
}

bool Locations::isTracked(RegionID R) const {
  switch (region(R).Root) {
  case RootKind::Local:
  case RootKind::This:
    return true;
  default:
    return false;
  }
}

bool Locations::isLocal(RegionID R) const {
  return region(R).Root == RootKind::Local;
}

const NamedDecl *Locations::getRootDecl(RegionID R) const {
  const Region &Root = region(region(R).RootRegion);
  switch (Root.Root) {
  case RootKind::Local:
  case RootKind::Param:
  case RootKind::Static:
  case RootKind::Capture:
    return static_cast<const NamedDecl *>(Root.Key);
  default:
    return nullptr;
  }
}

} // namespace clang::profiles::invalidation::detail
