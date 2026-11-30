//===--- FactGenerator.h - std::invalidation fact generator -----*- C++ -*-===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
/// \file
/// The walk over a CFG that extracts the std::invalidation facts. See
/// clang/docs/ProfilesFrameworkInternals.rst, "The std::invalidation Flow
/// Analysis".
///
//===----------------------------------------------------------------------===//

#ifndef LLVM_CLANG_LIB_ANALYSIS_PROFILEINVALIDATION_FACTGENERATOR_H
#define LLVM_CLANG_LIB_ANALYSIS_PROFILEINVALIDATION_FACTGENERATOR_H

#include "Facts.h"

namespace clang {
class AnalysisDeclContext;
class CFG;
} // namespace clang

namespace clang::profiles::invalidation::detail {

/// Extract the facts of every block of \p Cfg, the CFG of \p AC's body, into
/// \p Ctx, in the order each block evaluates its elements, and decide which
/// origins are persistent.
void generateFacts(BodyContext &Ctx, AnalysisDeclContext &AC, const CFG &Cfg);

} // namespace clang::profiles::invalidation::detail

#endif // LLVM_CLANG_LIB_ANALYSIS_PROFILEINVALIDATION_FACTGENERATOR_H
