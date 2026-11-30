//===--- Utils.h - std::invalidation analysis utilities ---------*- C++ -*-===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
/// \file
/// Typed IDs and the joins of LLVM's immutable sets and maps that the
/// std::invalidation flow analysis uses, copied from
/// clang/include/clang/Analysis/Analyses/LifetimeSafety/Utils.h at
/// 2549a2c39b4b.
///
//===----------------------------------------------------------------------===//

#ifndef LLVM_CLANG_LIB_ANALYSIS_PROFILEINVALIDATION_UTILS_H
#define LLVM_CLANG_LIB_ANALYSIS_PROFILEINVALIDATION_UTILS_H

#include "llvm/ADT/DenseMapInfo.h"
#include "llvm/ADT/ImmutableMap.h"
#include "llvm/ADT/ImmutableSet.h"

namespace clang::profiles::invalidation::detail::utils {

/// A typed ID, distinguished by its \p Tag type. The value 0 is reserved for
/// "none".
template <typename Tag> struct ID {
  uint32_t Value = 0;

  bool operator==(const ID<Tag> &Other) const { return Value == Other.Value; }
  bool operator!=(const ID<Tag> &Other) const { return !(*this == Other); }
  bool operator<(const ID<Tag> &Other) const { return Value < Other.Value; }
  explicit operator bool() const { return Value != 0; }
  void Profile(llvm::FoldingSetNodeID &IDBuilder) const {
    IDBuilder.AddInteger(Value);
  }
};

/// An immutable set without canonicalization: the analysis compares states
/// only at block entries, where canonical trees would not pay for themselves.
template <typename T>
using SetTy =
    llvm::ImmutableSet<T, llvm::ImutContainerInfo<T>, /*Canonicalize=*/false>;

/// An immutable map without canonicalization; see SetTy.
template <typename KeyT, typename ValT>
using MapTy = llvm::ImmutableMap<KeyT, ValT, llvm::ImutKeyValueInfo<KeyT, ValT>,
                                 /*Canonicalize=*/false>;

/// The union of \p A and \p B.
template <typename T>
SetTy<T> join(SetTy<T> A, SetTy<T> B, typename SetTy<T>::Factory &F) {
  if (A.getRootWithoutRetain() == B.getRootWithoutRetain())
    return A;
  if (A.getHeight() < B.getHeight())
    std::swap(A, B);
  for (const auto &E : B)
    A = F.add(A, E);
  return A;
}

/// How a map join treats a key present in only one of the maps.
enum class JoinKind {
  /// \c JoinValues combines the value of a key unique to either map with
  /// nothing.
  Symmetric,
  /// A key unique to the first map keeps its value; only keys unique to the
  /// second map go through \c JoinValues. Valid when the value join has a
  /// left identity.
  Asymmetric,
};

/// The key-wise join of \p A and \p B, combining the values of a key with
/// \p JoinValues (called with a null pointer for a missing value).
template <typename KeyT, typename ValT, typename Joiner>
MapTy<KeyT, ValT> join(const MapTy<KeyT, ValT> &A, const MapTy<KeyT, ValT> &B,
                       typename MapTy<KeyT, ValT>::Factory &F,
                       Joiner JoinValues, JoinKind Kind) {
  if (A.getRootWithoutRetain() == B.getRootWithoutRetain())
    return A;
  if (A.getHeight() < B.getHeight())
    return join(B, A, F, JoinValues, Kind);

  MapTy<KeyT, ValT> Res = A;
  for (const auto &[Key, ValB] : B)
    Res = F.add(Res, Key, JoinValues(A.lookup(Key), &ValB));
  if (Kind == JoinKind::Symmetric) {
    for (const auto &[Key, ValA] : A)
      if (!B.contains(Key))
        Res = F.add(Res, Key, JoinValues(&ValA, nullptr));
  }
  return Res;
}

} // namespace clang::profiles::invalidation::detail::utils

namespace llvm {
template <typename Tag>
struct DenseMapInfo<clang::profiles::invalidation::detail::utils::ID<Tag>> {
  using ID = clang::profiles::invalidation::detail::utils::ID<Tag>;

  static unsigned getHashValue(const ID &Val) {
    return DenseMapInfo<uint32_t>::getHashValue(Val.Value);
  }
  static bool isEqual(const ID &LHS, const ID &RHS) { return LHS == RHS; }
};
} // namespace llvm

#endif // LLVM_CLANG_LIB_ANALYSIS_PROFILEINVALIDATION_UTILS_H
