//===--- TypeKinds.cpp - std::invalidation type classifier ----------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
/// \file
/// The kinds the std::invalidation analysis gives types.
///
//===----------------------------------------------------------------------===//

#include "TypeKinds.h"

using namespace clang;

namespace clang::profiles::invalidation::detail {

TypeKind getTypeKind(QualType T) {
  if (T.isNull())
    return TypeKind::Value;
  T = T.getCanonicalType();
  if (T->isReferenceType())
    return TypeKind::Reference;
  if (T->isPointerType() && !T->getPointeeType()->isFunctionType())
    return TypeKind::RawPointer;
  return TypeKind::Value;
}

bool isPointerCapable(QualType T) {
  if (T.isNull())
    return false;
  T = T.getCanonicalType();
  while (const auto *AT = dyn_cast<ArrayType>(T.getTypePtr()))
    T = AT->getElementType().getCanonicalType();
  return getTypeKind(T) != TypeKind::Value;
}

} // namespace clang::profiles::invalidation::detail
