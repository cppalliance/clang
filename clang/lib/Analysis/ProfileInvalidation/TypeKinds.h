//===--- TypeKinds.h - std::invalidation type classifier --------*- C++ -*-===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
/// \file
/// The kinds the std::invalidation analysis gives types: what a value of a
/// type can point to. See clang/docs/ProfilesFrameworkInternals.rst, "The
/// std::invalidation Flow Analysis".
///
//===----------------------------------------------------------------------===//

#ifndef LLVM_CLANG_LIB_ANALYSIS_PROFILEINVALIDATION_TYPEKINDS_H
#define LLVM_CLANG_LIB_ANALYSIS_PROFILEINVALIDATION_TYPEKINDS_H

#include "clang/AST/Type.h"

namespace clang::profiles::invalidation::detail {

/// The kind of a type, which says how a value of the type can point to an
/// object.
enum class TypeKind : uint8_t {
  /// Points to nothing: arithmetic and enumeration types, std::nullptr_t,
  /// pointers to functions and to members, and every class and array type.
  Value,
  /// \c T& or \c T&&: designates one object.
  Reference,
  /// \c T* for an object type \c T, \c void* included.
  RawPointer,
};

/// The kind of \p T; see TypeKind.
TypeKind getTypeKind(QualType T);

/// True if an object of type \p T can hold a pointer: \p T is a reference, a
/// raw pointer, or an array of a type that can hold one. Only the values of
/// such objects are tracked.
bool isPointerCapable(QualType T);

} // namespace clang::profiles::invalidation::detail

#endif // LLVM_CLANG_LIB_ANALYSIS_PROFILEINVALIDATION_TYPEKINDS_H
