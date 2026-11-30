//===--- Checker.h - std::invalidation violation checker --------*- C++ -*-===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
/// \file
/// The replay that turns the std::invalidation points-to states into
/// violations. See clang/docs/ProfilesFrameworkInternals.rst, "The
/// std::invalidation Flow Analysis".
///
//===----------------------------------------------------------------------===//

#ifndef LLVM_CLANG_LIB_ANALYSIS_PROFILEINVALIDATION_CHECKER_H
#define LLVM_CLANG_LIB_ANALYSIS_PROFILEINVALIDATION_CHECKER_H

#include "PointsTo.h"

namespace clang::profiles::invalidation::detail {

/// Replay the facts of every block \p PT reached, from the block's entry
/// state, and append to \p Out a violation for each use or store whose value
/// is dead on some path.
void checkViolations(PointsToAnalysis &PT, BodyContext &Ctx, const CFG &Cfg,
                     llvm::SmallVectorImpl<Violation> &Out);

} // namespace clang::profiles::invalidation::detail

#endif // LLVM_CLANG_LIB_ANALYSIS_PROFILEINVALIDATION_CHECKER_H
