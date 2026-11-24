add_clang_library(clangAnalysisProfileInvalidation
  InvalidationAnalysis.cpp

  LINK_LIBS
  clangAST
  clangAnalysis
  clangBasic
  )
