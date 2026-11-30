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

RegionID Locations::findRoot(RootKind K, const void *Key) const {
  auto It = RegionMap.find(std::make_tuple(static_cast<unsigned>(K), Key, 0u,
                                           static_cast<const void *>(nullptr)));
  return It == RegionMap.end() ? RegionID{} : It->second;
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
  R.LdDepth = B.LdDepth;
  R.Type = F->getType();
  return intern(R, FieldKeyKind, nullptr);
}

RegionID Locations::getLoad(RegionID From, bool &Collapsed) {
  const Region &F = region(From);
  if (F.LdDepth >= MaxLdDepth) {
    Collapsed = true;
    return F.RootRegion;
  }
  Region R;
  R.Root = RootKind::Ld;
  R.Parent = From;
  R.LdDepth = F.LdDepth + 1;
  if (!F.Type.isNull() &&
      (F.Type->isPointerType() || F.Type->isReferenceType()))
    R.Type = F.Type->getPointeeType();
  return intern(R, static_cast<unsigned>(RootKind::Ld), nullptr);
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
  case RootKind::Temp:
  case RootKind::This:
    return true;
  default:
    return false;
  }
}

bool Locations::isLocal(RegionID R) const {
  RootKind K = region(R).Root;
  return K == RootKind::Local || K == RootKind::Temp;
}

bool Locations::outlivesBody(RegionID R) const {
  switch (region(region(R).RootRegion).Root) {
  case RootKind::Static:
  case RootKind::This:
  case RootKind::Param:
  case RootKind::Capture:
  case RootKind::Ld:
    return true;
  default:
    return false;
  }
}

const NamedDecl *Locations::getReachedThrough(RegionID R) const {
  R = region(R).RootRegion;
  while (region(R).Root == RootKind::Ld) {
    RegionID From = region(R).Parent;
    if (region(region(From).RootRegion).Root == RootKind::This) {
      // The member of *this the first step names.
      while (region(From).Depth > 1)
        From = region(From).Parent;
      return region(From).Field;
    }
    R = region(From).RootRegion;
  }
  return getRootDecl(R);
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
