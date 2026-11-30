//===--- Locations.h - std::invalidation regions and tokens -----*- C++ -*-===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
/// \file
/// The abstract memory of the std::invalidation analysis: interned regions
/// (a root plus a path of member steps) and the tokens that designate them,
/// live or poisoned. See clang/docs/ProfilesFrameworkInternals.rst, "The
/// std::invalidation Flow Analysis".
///
//===----------------------------------------------------------------------===//

#ifndef LLVM_CLANG_LIB_ANALYSIS_PROFILEINVALIDATION_LOCATIONS_H
#define LLVM_CLANG_LIB_ANALYSIS_PROFILEINVALIDATION_LOCATIONS_H

#include "Utils.h"
#include "clang/AST/Type.h"
#include "llvm/ADT/ArrayRef.h"
#include "llvm/ADT/DenseMap.h"
#include "llvm/ADT/SmallVector.h"
#include <tuple>
#include <vector>

namespace clang {
class FieldDecl;
class NamedDecl;
} // namespace clang

namespace clang::profiles::invalidation::detail {

using RegionID = utils::ID<struct RegionTag>;
using TokenID = utils::ID<struct TokenTag>;

/// What a region's root is.
enum class RootKind : uint8_t {
  /// An automatic variable or parameter of the analyzed body (key: the
  /// VarDecl).
  Local,
  /// The object a parameter refers to or points to on entry (key: the
  /// ParmVarDecl).
  Param,
  /// A variable with static or thread storage duration, or another declared
  /// object of static storage duration (key: the declaration).
  Static,
  /// An object of static storage duration without a declaration: a string
  /// literal, a typeid result, __func__ (key: none).
  Literal,
  /// The object \c this points to (key: none).
  This,
  /// The object an allocating new-expression or allocation function creates
  /// (key: the expression).
  Heap,
  /// The object a call result or an integer-to-pointer conversion designates,
  /// unrelated to anything the analyzed body knows (key: the expression).
  Ret,
  /// A variable of an enclosing function that a lambda or block body names
  /// (key: the VarDecl).
  Capture,
  /// The object a load from an untracked region designates (key: none; the
  /// parent is the region loaded from).
  Ld,
  /// A temporary object (key: the MaterializeTemporaryExpr), the object of a
  /// compound literal (key: the CompoundLiteralExpr), or a handler's
  /// exception object (key: the CXXCatchStmt).
  Temp,
};

/// The step from a region's parent to the region.
enum class Step : uint8_t {
  /// None: the region is a root.
  Root,
  /// A non-static data member (\c Region::Field).
  Field,
};

/// A region: a root plus a path of steps, interned so that equal paths have
/// equal IDs.
struct Region {
  RootKind Root = RootKind::Local;
  /// The root's declaration or expression, per RootKind.
  const void *Key = nullptr;
  /// The region one step up; none for a root other than Ld, whose parent is
  /// the region it was loaded from.
  RegionID Parent;
  Step S = Step::Root;
  /// The member of a Step::Field step.
  const FieldDecl *Field = nullptr;
  /// The root this region's path starts at (the region itself for a root).
  RegionID RootRegion;
  /// The number of steps from the root.
  uint8_t Depth = 0;
  /// The number of Ld roots on the chain from a declared root to this region,
  /// counted through member steps.
  uint8_t LdDepth = 0;
  /// The type of the region's object; null when unknown.
  QualType Type;
};

/// A token designates a region; it is what a pointer-capable value holds.
struct Token {
  RegionID Target;
  /// Exact designates the target or a subobject of it; approximate designates
  /// somewhere in it.
  bool Approx = false;
  /// 0 for a live token; for a poisoned one, the ID plus one of the kill
  /// fact that poisoned it.
  uint32_t Poison = 0;
};

/// The steps a path holds; a deeper member designates its prefix
/// approximately.
constexpr unsigned MaxPathDepth = 8;
/// The Ld roots a chain holds; a deeper load designates the deepest one
/// approximately.
constexpr unsigned MaxLdDepth = 3;

/// The interned regions and tokens of one analyzed body.
class Locations {
  std::vector<Region> Regions;
  std::vector<Token> Tokens;
  /// Interning: (root kind or step, key, parent, field) to region.
  llvm::DenseMap<std::tuple<unsigned, const void *, unsigned, const void *>,
                 RegionID>
      RegionMap;
  /// Interning: (target, approximate, poison) to token.
  llvm::DenseMap<std::tuple<unsigned, unsigned, uint32_t>, TokenID> TokenMap;
  /// The live tokens of each root, in creation order: the candidates of a
  /// kill on a region with that root.
  llvm::DenseMap<RegionID, llvm::SmallVector<TokenID, 4>> LiveTokensByRoot;
  /// The member regions of each region, in creation order.
  llvm::DenseMap<RegionID, llvm::SmallVector<RegionID, 2>> Children;

  RegionID intern(const Region &R, unsigned KeyKind, const void *KeyPtr);

public:
  Locations();

  const Region &region(RegionID R) const { return Regions[R.Value]; }
  const Token &token(TokenID T) const { return Tokens[T.Value]; }
  unsigned getNumRegions() const { return Regions.size() - 1; }
  unsigned getNumTokens() const { return Tokens.size() - 1; }

  /// The root region of kind \p K for \p Key, whose object has type \p Ty.
  RegionID getRoot(RootKind K, const void *Key, QualType Ty);
  /// The root region of kind \p K for \p Key, or none if no fact named it.
  RegionID findRoot(RootKind K, const void *Key) const;
  /// The region of member \p F of the object of \p Base. The members of a
  /// union share the union's region.
  RegionID getField(RegionID Base, const FieldDecl *F);
  /// The region a load from the untracked region \p From designates. Past
  /// MaxLdDepth, it is the deepest Ld root of \p From's chain, and
  /// \p Collapsed is set.
  RegionID getLoad(RegionID From, bool &Collapsed);
  /// The token designating \p R.
  TokenID getToken(RegionID R, bool Approx = false, uint32_t Poison = 0);
  /// The live token with the target and precision of \p T.
  TokenID getLive(TokenID T);

  /// The live tokens whose target has root \p Root.
  llvm::ArrayRef<TokenID> getLiveTokensWithRoot(RegionID Root) const;
  /// The member regions of \p R created so far.
  llvm::ArrayRef<RegionID> getChildren(RegionID R) const;

  /// True if \p P is \p Q or a subobject of \p Q.
  bool extends(RegionID P, RegionID Q) const;
  /// True if the analysis tracks the values stored in \p R: its root is a
  /// local, a temporary, or \c *this.
  bool isTracked(RegionID R) const;
  /// True if \p R lives no longer than the analyzed body: its root is a
  /// local or a temporary.
  bool isLocal(RegionID R) const;
  /// True if \p R outlives the analyzed body and is not the body's to
  /// manage: its root is a static, \c *this, a parameter's object, a
  /// captured variable, or an object loaded from one of these.
  bool outlivesBody(RegionID R) const;
  /// The declaration that names \p R's root, if any.
  const NamedDecl *getRootDecl(RegionID R) const;
  /// The declaration a value reaching \p R was reached through: the root
  /// declaration of the region the first load of \p R's chain read, or the
  /// member of \c *this it read.
  const NamedDecl *getReachedThrough(RegionID R) const;
};

} // namespace clang::profiles::invalidation::detail

#endif // LLVM_CLANG_LIB_ANALYSIS_PROFILEINVALIDATION_LOCATIONS_H
