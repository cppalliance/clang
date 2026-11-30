add_clang_library(clangAnalysisProfileInvalidation
  Checker.cpp
  FactGenerator.cpp
  Facts.cpp
  InvalidationAnalysis.cpp
  Locations.cpp
  PointsTo.cpp
  TypeKinds.cpp

  LINK_LIBS
  clangAST
  clangAnalysis
  clangBasic
  )
