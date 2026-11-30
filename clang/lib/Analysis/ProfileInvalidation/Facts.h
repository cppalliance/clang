//===--- Facts.h - std::invalidation facts and origins ----------*- C++ -*-===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
/// \file
/// The facts the std::invalidation fact generator extracts from a CFG and the
/// origins they read and write. See clang/docs/ProfilesFrameworkInternals.rst,
/// "The std::invalidation Flow Analysis".
///
//===----------------------------------------------------------------------===//

#ifndef LLVM_CLANG_LIB_ANALYSIS_PROFILEINVALIDATION_FACTS_H
#define LLVM_CLANG_LIB_ANALYSIS_PROFILEINVALIDATION_FACTS_H

#include "Locations.h"
#include "clang/Analysis/Analyses/ProfileInvalidation/InvalidationAnalysis.h"
#include "clang/Basic/SourceLocation.h"
#include "llvm/ADT/ArrayRef.h"
#include "llvm/ADT/DenseMap.h"
#include "llvm/ADT/SmallVector.h"
#include <deque>
#include <vector>

namespace clang {
class ASTContext;
class CFGBlock;
class Expr;
class FieldDecl;
class NamedDecl;
} // namespace clang

namespace llvm {
class raw_ostream;
} // namespace llvm

namespace clang::profiles::invalidation::detail {

using OriginID = utils::ID<struct OriginTag>;

/// What an origin holds the value of.
struct OriginInfo {
  /// A cell holds the value stored in a tracked region; any other origin
  /// holds the value of one expression.
  bool IsCell = false;
  /// The region of a cell.
  RegionID Cell;
  /// The origin's value survives the end of a block: a cell, or an
  /// expression origin read in a block other than the one that sets it.
  bool Persistent = false;
  /// The first block whose facts name the origin; -1 before any.
  int FirstBlock = -1;
};

/// The origins of one analyzed body.
class OriginTable {
  std::vector<OriginInfo> Origins;
  llvm::DenseMap<RegionID, OriginID> CellOf;

public:
  OriginTable() { Origins.emplace_back(); }

  /// A new expression origin.
  OriginID create();
  /// The cell of \p R, created on first request.
  OriginID getCell(RegionID R);
  /// The cell of \p R, or none if it was never requested.
  OriginID findCell(RegionID R) const;

  OriginInfo &info(OriginID O) { return Origins[O.Value]; }
  const OriginInfo &info(OriginID O) const { return Origins[O.Value]; }
  bool isPersistent(OriginID O) const { return Origins[O.Value].Persistent; }
  unsigned size() const { return Origins.size() - 1; }
};

/// The kinds of facts.
enum class FactKind : uint8_t {
  /// \c Dst receives the token \c Tok.
  Issue,
  /// \c Dst receives the tokens of \c Src; with \c Fresh, their live forms.
  Copy,
  /// \c Dst receives the tokens of \c Src stepped into member \c Field.
  Field,
  /// \c Dst receives the values stored in the regions \c Src designates.
  Load,
  /// The tracked regions \c Dst designates receive the value \c Src, at the
  /// site \c E.
  Store,
  /// The objects \c Src designates die (\c Event, at \c Loc).
  Expire,
  /// The root region of kind \c Root for \c Key dies, if a fact named it
  /// (\c Event, at \c Loc).
  ExpireRoot,
  /// The cells of region \c Reg and its members leave the state: the
  /// object's lifetime begins, or ends.
  Reset,
  /// The cells of the single tracked object \c Dst designates, and of its
  /// members, become empty: an operation the analysis does not model wrote
  /// the whole object.
  Havoc,
  /// \c Dst becomes empty.
  Clear,
  /// The value \c Src is used at \c E.
  Use,
  /// The value \c Src leaves the body at \c E: by a return or, with
  /// \c Throw, a throw.
  Escape,
};

/// One fact. Which fields a fact reads depends on its kind; see FactKind.
struct Fact {
  FactKind Kind = FactKind::Clear;
  /// The fact's index in its FactManager.
  uint32_t ID = 0;
  OriginID Dst;
  OriginID Src;
  TokenID Tok;
  RegionID Reg;
  /// The root of an ExpireRoot.
  RootKind Root = RootKind::Local;
  const void *Key = nullptr;
  const FieldDecl *Field = nullptr;
  /// Issue, Copy, Field, and Load replace \c Dst's value instead of adding
  /// to it.
  bool Overwrite = true;
  /// Copy forms its tokens live: a value a kill cannot have reached.
  bool Fresh = false;
  /// Store may replace the stored value: an initialization or a built-in
  /// assignment.
  bool Strong = false;
  /// Escape is a throw, not a return.
  bool Throw = false;
  /// The event of an Expire or ExpireRoot.
  EventKind Event = EventKind::Delete;
  /// The location of the event.
  SourceLocation Loc;
  /// The declaration the event's note names, if any.
  const NamedDecl *Decl = nullptr;
  /// The site of a Use, Store, or Escape.
  const Expr *E = nullptr;
};

/// The facts of one analyzed body, per CFG block.
class FactManager {
  std::deque<Fact> Storage;
  std::vector<llvm::SmallVector<const Fact *, 8>> BlockFacts;

public:
  explicit FactManager(unsigned NumBlocks) : BlockFacts(NumBlocks) {}

  /// A new fact of kind \p K, not yet in any block.
  Fact &create(FactKind K);
  const Fact &get(uint32_t ID) const { return Storage[ID]; }
  llvm::ArrayRef<const Fact *> getFacts(const CFGBlock *B) const;
  llvm::SmallVectorImpl<const Fact *> &getBlockFacts(unsigned BlockID) {
    return BlockFacts[BlockID];
  }
  unsigned size() const { return Storage.size(); }
};

/// The state every stage of the analysis of one body shares.
struct BodyContext {
  ASTContext &AST;
  Locations Locs;
  OriginTable Origins;
  FactManager Facts;

  BodyContext(ASTContext &AST, unsigned NumBlocks)
      : AST(AST), Facts(NumBlocks) {}
};

/// Print \p F to \p OS, for -debug-only=std-invalidation.
void dumpFact(llvm::raw_ostream &OS, const BodyContext &Ctx, const Fact &F);

} // namespace clang::profiles::invalidation::detail

#endif // LLVM_CLANG_LIB_ANALYSIS_PROFILEINVALIDATION_FACTS_H
