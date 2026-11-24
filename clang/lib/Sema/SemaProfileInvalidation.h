//===--- SemaProfileInvalidation.h - std::invalidation checks ---*- C++ -*-===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
/// \file
/// The Sema side of the std::invalidation profile: runs the flow analysis of
/// clangAnalysisProfileInvalidation over a body and reports its results. See
/// clang/docs/ProfilesFrameworkInternals.rst, "The std::invalidation
/// Implementation Map".
///
//===----------------------------------------------------------------------===//

#ifndef LLVM_CLANG_LIB_SEMA_SEMAPROFILEINVALIDATION_H
#define LLVM_CLANG_LIB_SEMA_SEMAPROFILEINVALIDATION_H

#include "llvm/ADT/StringRef.h"

namespace clang {

class Decl;
class Sema;

namespace sema {

/// Run the std::invalidation flow analysis over the body of \p D, a
/// definition in a non-dependent context, and report its results under
/// \p Profile, the profile's name. Does nothing unless \p Profile is live.
void runStdInvalidationChecks(Sema &S, const Decl *D, llvm::StringRef Profile);

} // namespace sema
} // namespace clang

#endif // LLVM_CLANG_LIB_SEMA_SEMAPROFILEINVALIDATION_H
