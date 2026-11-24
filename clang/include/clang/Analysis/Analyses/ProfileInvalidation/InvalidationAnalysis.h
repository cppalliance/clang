//===--- InvalidationAnalysis.h - std::invalidation analysis ----*- C++ -*-===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
/// \file
/// The entry point of the std::invalidation profile's flow analysis. The
/// analysis depends on no Sema interface: its caller gates and emits the
/// results. See clang/docs/ProfilesFrameworkInternals.rst, "The
/// std::invalidation Implementation Map".
///
//===----------------------------------------------------------------------===//

#ifndef LLVM_CLANG_ANALYSIS_ANALYSES_PROFILEINVALIDATION_INVALIDATIONANALYSIS_H
#define LLVM_CLANG_ANALYSIS_ANALYSES_PROFILEINVALIDATION_INVALIDATIONANALYSIS_H

namespace clang {

class AnalysisDeclContext;

namespace profiles::invalidation {

/// Run the std::invalidation flow analysis over the body of \p AC's
/// declaration, on the CFG it builds through \p AC. \p AC is private to the
/// analysis: its CFG is not yet built, and the analysis sets its build
/// options.
void analyzeInvalidation(AnalysisDeclContext &AC);

} // namespace profiles::invalidation
} // namespace clang

#endif // LLVM_CLANG_ANALYSIS_ANALYSES_PROFILEINVALIDATION_INVALIDATIONANALYSIS_H
