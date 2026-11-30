//===--- FactGenerator.cpp - std::invalidation fact generator -------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
/// \file
/// The walk over a CFG that extracts the std::invalidation facts: one arm per
/// element and expression kind.
///
//===----------------------------------------------------------------------===//

#include "FactGenerator.h"
#include "TypeKinds.h"
#include "clang/AST/ASTContext.h"
#include "clang/AST/Decl.h"
#include "clang/AST/DeclCXX.h"
#include "clang/AST/DeclObjC.h"
#include "clang/AST/DeclTemplate.h"
#include "clang/AST/Expr.h"
#include "clang/AST/ExprCXX.h"
#include "clang/AST/ParentMap.h"
#include "clang/AST/StmtCXX.h"
#include "clang/Analysis/Analyses/PostOrderCFGView.h"
#include "clang/Analysis/AnalysisDeclContext.h"
#include "clang/Analysis/CFG.h"
#include "clang/Basic/Builtins.h"
#include "llvm/ADT/BitVector.h"
#include "llvm/ADT/DenseSet.h"
#include "llvm/ADT/SetVector.h"
#include "llvm/ADT/StringSwitch.h"

using namespace clang;

namespace clang::profiles::invalidation::detail {

namespace {

/// The parts of a call the call handling reads.
struct CallParts {
  const FunctionDecl *Callee = nullptr;
  /// The implicit object argument, if any.
  const Expr *Object = nullptr;
  /// The call goes through \c ->: the object argument is a pointer.
  bool ObjectIsPointer = false;
  SmallVector<const Expr *, 4> Args;
};

/// The fact generator of one body.
class Generator {
  BodyContext &Ctx;
  AnalysisDeclContext &AC;
  const CFG &Cfg;
  const Decl *D;

  /// The facts of the block being visited.
  SmallVector<const Fact *, 32> Cur;
  /// The ID of the block being visited.
  int CurBlock = -1;
  /// The origin of each canonical expression.
  llvm::DenseMap<const Expr *, OriginID> ExprOrigins;
  /// The block that last set each expression origin.
  llvm::DenseMap<OriginID, int> SetIn;
  /// The expression origins the current element read that another block set.
  SmallVector<OriginID, 4> CrossBlockReads;
  /// The return statement of each canonical return value.
  llvm::DenseMap<const Expr *, const ReturnStmt *> ReturnOf;
  /// The return statements already checked.
  llvm::DenseSet<const ReturnStmt *> ReturnsDone;
  /// The members of *this the body names, whose cells the entry block seeds.
  llvm::SetVector<RegionID> ThisMembers;
  /// The handler of each exception variable.
  llvm::DenseMap<const VarDecl *, const CXXCatchStmt *> HandlerOf;
  /// The handler blocks, in visiting order.
  SmallVector<std::pair<const CFGBlock *, const CXXCatchStmt *>, 2> Handlers;
  /// The temporaries each variable's initializer extends to its lifetime.
  llvm::DenseMap<const VarDecl *,
                 SmallVector<const MaterializeTemporaryExpr *, 1>>
      Extended;

  /// The expression whose origin stands for \p E: the expression without the
  /// wrappers that pass its value through unchanged.
  static const Expr *canon(const Expr *E);
  /// The origin of \p E, set by the current element.
  OriginID def(const Expr *E);
  /// The origin of \p E, read by the current element.
  OriginID get(const Expr *E);
  /// The origin of \p E's value: \p E's own for a prvalue, a load from the
  /// location it designates for a glvalue.
  OriginID value(const Expr *E);
  OriginID temp() { return Ctx.Origins.create(); }

  Fact &emit(FactKind K) {
    Fact &F = Ctx.Facts.create(K);
    Cur.push_back(&F);
    return F;
  }
  void issue(OriginID Dst, TokenID T, bool Overwrite = true) {
    Fact &F = emit(FactKind::Issue);
    F.Dst = Dst;
    F.Tok = T;
    F.Overwrite = Overwrite;
  }
  void copy(OriginID Dst, OriginID Src, bool Overwrite = true,
            bool Fresh = false) {
    Fact &F = emit(FactKind::Copy);
    F.Dst = Dst;
    F.Src = Src;
    F.Overwrite = Overwrite;
    F.Fresh = Fresh;
  }
  void field(OriginID Dst, OriginID Src, const FieldDecl *Member) {
    Fact &F = emit(FactKind::Field);
    F.Dst = Dst;
    F.Src = Src;
    F.Field = Member;
  }
  void load(OriginID Dst, OriginID Src) {
    Fact &F = emit(FactKind::Load);
    F.Dst = Dst;
    F.Src = Src;
  }
  void store(OriginID DstLoc, OriginID Src, bool Strong, const Expr *Site) {
    Fact &F = emit(FactKind::Store);
    F.Dst = DstLoc;
    F.Src = Src;
    F.Strong = Strong;
    F.E = Site;
  }
  void expire(OriginID Src, EventKind Event, SourceLocation Loc,
              const NamedDecl *Decl = nullptr) {
    Fact &F = emit(FactKind::Expire);
    F.Src = Src;
    F.Event = Event;
    F.Loc = Loc;
    F.Decl = Decl;
  }
  void expireRoot(RootKind Root, const void *Key, EventKind Event,
                  SourceLocation Loc, const NamedDecl *Decl = nullptr) {
    Fact &F = emit(FactKind::ExpireRoot);
    F.Root = Root;
    F.Key = Key;
    F.Event = Event;
    F.Loc = Loc;
    F.Decl = Decl;
  }
  void reset(RegionID R) {
    Fact &F = emit(FactKind::Reset);
    F.Reg = R;
  }
  void havoc(OriginID DstLoc) {
    Fact &F = emit(FactKind::Havoc);
    F.Dst = DstLoc;
  }
  void clear(OriginID Dst) {
    Fact &F = emit(FactKind::Clear);
    F.Dst = Dst;
  }
  void use(OriginID Src, const Expr *Site) {
    Fact &F = emit(FactKind::Use);
    F.Src = Src;
    F.E = Site;
  }
  void escape(OriginID Src, const Expr *Site, bool Throw) {
    Fact &F = emit(FactKind::Escape);
    F.Src = Src;
    F.E = Site;
    F.Throw = Throw;
  }

  TokenID exact(RegionID R) { return Ctx.Locs.getToken(R); }
  RegionID root(RootKind K, const void *Key, QualType Ty) {
    return Ctx.Locs.getRoot(K, Key, Ty);
  }
  /// The region of variable \p V as a body names it: \p InEnclosing when
  /// the name refers to a variable of an enclosing function.
  RegionID varRegion(const VarDecl *V, bool InEnclosing);
  RegionID thisRegion();
  /// Record the member of *this that \p ME names, if it names one without a
  /// load: \c this->m, \c this->a.b, or an implicit \c this.
  void noteThisMember(const MemberExpr *ME);
  QualType returnType() const;
  ArrayRef<ParmVarDecl *> parameters() const;

  void visitExpr(const Expr *E);
  void visitDeclRef(const DeclRefExpr *DRE);
  void visitBinding(const DeclRefExpr *DRE, const BindingDecl *B);
  void visitMember(const MemberExpr *ME);
  void visitUnary(const UnaryOperator *UO);
  void visitBinary(const BinaryOperator *BO);
  void visitCast(const CastExpr *CE);
  void visitInitList(const Expr *E, ArrayRef<Expr *> Inits, bool Transparent);
  void visitNew(const CXXNewExpr *NE);
  void visitTemporary(const MaterializeTemporaryExpr *MTE);
  void visitCompoundLiteral(const CompoundLiteralExpr *CLE);
  void visitCall(const Expr *E);
  /// Handle the calls whose callee the analysis knows; false for any other.
  bool visitKnownCall(const Expr *E, const CallParts &CP);
  void visitPseudoDestructorCall(const CallExpr *CE,
                                 const CXXPseudoDestructorExpr *PDE);

  void visitDeclStmt(const DeclStmt *DS);
  void visitReturn(const ReturnStmt *RS);
  void visitThrow(const CXXThrowExpr *TE);
  void visitInitializer(const CXXCtorInitializer *I);
  void visitHandler(const CXXCatchStmt *CS);
  /// The temporaries \p V's initializer extends to \p V's lifetime.
  ArrayRef<const MaterializeTemporaryExpr *> getExtended(const VarDecl *V);
  void visitLifetimeEnds(const CFGLifetimeEnds &LE);
  void visitCleanup(const CFGFullExprCleanup &C);
  void enterHandlers();
  void visitElement(const CFGElement &El);
  void visitBlock(const CFGBlock *B);
  void seedEntry();
  void markPersistentOrigins();

public:
  Generator(BodyContext &Ctx, AnalysisDeclContext &AC, const CFG &Cfg)
      : Ctx(Ctx), AC(AC), Cfg(Cfg), D(AC.getDecl()) {}

  void run();
};

} // namespace

const Expr *Generator::canon(const Expr *E) {
  while (E) {
    E = E->IgnoreParens();
    if (const auto *FE = dyn_cast<FullExpr>(E))
      E = FE->getSubExpr();
    else if (const auto *BTE = dyn_cast<CXXBindTemporaryExpr>(E))
      E = BTE->getSubExpr();
    else if (const auto *OVE = dyn_cast<OpaqueValueExpr>(E);
             OVE && OVE->getSourceExpr())
      E = OVE->getSourceExpr();
    else if (const auto *DIE = dyn_cast<CXXDefaultInitExpr>(E);
             DIE && DIE->getExpr())
      E = DIE->getExpr();
    else if (const auto *SNTTP = dyn_cast<SubstNonTypeTemplateParmExpr>(E))
      E = SNTTP->getReplacement();
    else if (const auto *CE = dyn_cast<ChooseExpr>(E))
      E = CE->getChosenSubExpr();
    else if (const auto *GSE = dyn_cast<GenericSelectionExpr>(E);
             GSE && !GSE->isResultDependent())
      E = GSE->getResultExpr();
    else
      break;
  }
  return E;
}

OriginID Generator::def(const Expr *E) {
  E = canon(E);
  OriginID &O = ExprOrigins[E];
  if (!O)
    O = temp();
  SetIn[O] = CurBlock;
  return O;
}

OriginID Generator::get(const Expr *E) {
  E = canon(E);
  OriginID &O = ExprOrigins[E];
  if (!O)
    O = temp();
  auto It = SetIn.find(O);
  if (It != SetIn.end() && It->second != CurBlock)
    CrossBlockReads.push_back(O);
  return O;
}

OriginID Generator::value(const Expr *E) {
  OriginID O = get(E);
  if (!canon(E)->isGLValue())
    return O;
  OriginID V = temp();
  load(V, O);
  return V;
}

RegionID Generator::varRegion(const VarDecl *V, bool InEnclosing) {
  QualType T = V->getType();
  if (InEnclosing)
    return root(RootKind::Capture, V, T);
  if (V->hasLocalStorage())
    return root(RootKind::Local, V, T);
  return root(RootKind::Static, V, T);
}

RegionID Generator::thisRegion() {
  QualType T;
  if (const auto *MD = dyn_cast<CXXMethodDecl>(D))
    T = MD->getFunctionObjectParameterType();
  return root(RootKind::This, nullptr, T);
}

/// \p E without the parentheses and the implicit casts that keep the
/// object it designates: derived-to-base and no-op conversions.
static const Expr *skipObjectCasts(const Expr *E) {
  while (true) {
    E = E->IgnoreParens();
    const auto *ICE = dyn_cast<ImplicitCastExpr>(E);
    if (!ICE || (ICE->getCastKind() != CK_DerivedToBase &&
                 ICE->getCastKind() != CK_UncheckedDerivedToBase &&
                 ICE->getCastKind() != CK_NoOp))
      return E;
    E = ICE->getSubExpr();
  }
}

void Generator::noteThisMember(const MemberExpr *ME) {
  SmallVector<const FieldDecl *, 4> Fields;
  for (const MemberExpr *M = ME;;) {
    const auto *F = dyn_cast<FieldDecl>(M->getMemberDecl());
    if (!F)
      return;
    Fields.push_back(F);
    const Expr *Base = skipObjectCasts(M->getBase());
    if (M->isArrow()) {
      if (!isa<CXXThisExpr>(Base))
        return;
      break;
    }
    M = dyn_cast<MemberExpr>(Base);
    if (!M)
      return;
  }
  RegionID R = thisRegion();
  for (const FieldDecl *F : llvm::reverse(Fields))
    R = Ctx.Locs.getField(R, F);
  ThisMembers.insert(R);
}

QualType Generator::returnType() const {
  if (const auto *FD = dyn_cast<FunctionDecl>(D))
    return FD->getReturnType();
  if (const auto *MD = dyn_cast<ObjCMethodDecl>(D))
    return MD->getReturnType();
  if (const auto *BD = dyn_cast<BlockDecl>(D))
    if (const TypeSourceInfo *TSI = BD->getSignatureAsWritten())
      if (const auto *FT = TSI->getType()->getAs<FunctionType>())
        return FT->getReturnType();
  return QualType();
}

ArrayRef<ParmVarDecl *> Generator::parameters() const {
  if (const auto *FD = dyn_cast<FunctionDecl>(D))
    return FD->parameters();
  if (const auto *MD = dyn_cast<ObjCMethodDecl>(D))
    return MD->parameters();
  if (const auto *BD = dyn_cast<BlockDecl>(D))
    return BD->parameters();
  return {};
}

//===----------------------------------------------------------------------===//
// Expressions
//===----------------------------------------------------------------------===//

void Generator::visitDeclRef(const DeclRefExpr *DRE) {
  const ValueDecl *VD = DRE->getDecl();
  if (const auto *V = dyn_cast<VarDecl>(VD)) {
    RegionID R = varRegion(V, DRE->refersToEnclosingVariableOrCapture());
    if (!V->getType()->isReferenceType()) {
      issue(def(DRE), exact(R));
      return;
    }
    // A reference designates the object its cell holds; evaluating it uses
    // that object.
    OriginID Ref = temp();
    issue(Ref, exact(R));
    OriginID O = def(DRE);
    load(O, Ref);
    use(O, DRE);
    return;
  }
  if (const auto *B = dyn_cast<BindingDecl>(VD)) {
    visitBinding(DRE, B);
    return;
  }
  if (isa<TemplateParamObjectDecl, MSGuidDecl, UnnamedGlobalConstantDecl>(VD))
    issue(def(DRE), exact(root(RootKind::Static, VD, VD->getType())));
}

void Generator::visitBinding(const DeclRefExpr *DRE, const BindingDecl *B) {
  bool InEnclosing = DRE->refersToEnclosingVariableOrCapture();
  // A tuple-like binding is a reference variable.
  if (const VarDecl *Holder = B->getHoldingVar()) {
    OriginID Ref = temp();
    issue(Ref, exact(varRegion(Holder, InEnclosing)));
    OriginID O = def(DRE);
    load(O, Ref);
    use(O, DRE);
    return;
  }
  // Any other binding designates a member or an element of the object of
  // the hidden variable.
  const auto *Hidden = dyn_cast_or_null<VarDecl>(B->getDecomposedDecl());
  if (!Hidden)
    return;
  OriginID Base = temp();
  issue(Base, exact(varRegion(Hidden, InEnclosing)));
  if (Hidden->getType()->isReferenceType()) {
    OriginID Obj = temp();
    load(Obj, Base);
    Base = Obj;
  }
  SmallVector<const FieldDecl *, 2> Path;
  const FieldDecl *Own = nullptr;
  for (const Expr *E = B->getBinding(); E;) {
    E = E->IgnoreImplicit();
    if (const auto *ME = dyn_cast<MemberExpr>(E)) {
      const auto *F = dyn_cast<FieldDecl>(ME->getMemberDecl());
      if (!F)
        return;
      Path.push_back(F);
      if (!Own)
        Own = F;
      E = ME->getBase();
    } else if (const auto *ASE = dyn_cast<ArraySubscriptExpr>(E)) {
      E = ASE->getBase();
    } else {
      break;
    }
  }
  for (const FieldDecl *F : llvm::reverse(Path)) {
    OriginID Next = temp();
    field(Next, Base, F);
    Base = Next;
  }
  if (Own && Own->getType()->isReferenceType()) {
    OriginID O = def(DRE);
    load(O, Base);
    use(O, DRE);
    return;
  }
  copy(def(DRE), Base);
}

void Generator::visitMember(const MemberExpr *ME) {
  const ValueDecl *Member = ME->getMemberDecl();
  if (const auto *F = dyn_cast<FieldDecl>(Member)) {
    noteThisMember(ME);
    OriginID Base = get(ME->getBase());
    if (ME->isArrow())
      use(Base, ME);
    if (!F->getType()->isReferenceType()) {
      field(def(ME), Base, F);
      return;
    }
    // A reference member designates the object its cell holds.
    OriginID Ref = temp();
    field(Ref, Base, F);
    OriginID O = def(ME);
    load(O, Ref);
    use(O, ME);
    return;
  }
  if (const auto *V = dyn_cast<VarDecl>(Member)) {
    if (ME->isArrow())
      use(get(ME->getBase()), ME);
    RegionID R = root(RootKind::Static, V, V->getType());
    if (!V->getType()->isReferenceType()) {
      issue(def(ME), exact(R));
      return;
    }
    OriginID Ref = temp();
    issue(Ref, exact(R));
    OriginID O = def(ME);
    load(O, Ref);
    use(O, ME);
  }
}

void Generator::visitUnary(const UnaryOperator *UO) {
  const Expr *Sub = UO->getSubExpr();
  switch (UO->getOpcode()) {
  case UO_AddrOf:
    if (UO->getType()->isMemberPointerType() ||
        Sub->getType()->isFunctionType())
      return;
    copy(def(UO), get(Sub));
    return;
  case UO_Deref:
    if (Sub->getType()->isFunctionPointerType())
      return;
    copy(def(UO), get(Sub));
    use(get(Sub), UO);
    return;
  case UO_PreInc:
  case UO_PreDec:
  case UO_Real:
  case UO_Imag:
  case UO_Extension:
  case UO_Plus:
    // Pointer arithmetic keeps the pointer's targets.
    if (UO->isGLValue() || isPointerCapable(UO->getType()))
      copy(def(UO), get(Sub));
    return;
  case UO_PostInc:
  case UO_PostDec:
    if (isPointerCapable(UO->getType()))
      load(def(UO), get(Sub));
    return;
  default:
    return;
  }
}

void Generator::visitBinary(const BinaryOperator *BO) {
  const Expr *LHS = BO->getLHS();
  const Expr *RHS = BO->getRHS();
  switch (BO->getOpcode()) {
  case BO_Assign:
    if (isPointerCapable(LHS->getType()))
      store(get(LHS), value(RHS), /*Strong=*/true, RHS);
    copy(def(BO), get(LHS));
    return;
  case BO_AddAssign:
  case BO_SubAssign:
    if (LHS->getType()->isPointerType())
      copy(def(BO), get(LHS));
    return;
  case BO_Comma:
    if (BO->isGLValue() || isPointerCapable(BO->getType()))
      copy(def(BO), get(RHS));
    return;
  case BO_Add:
  case BO_Sub:
    if (BO->getType()->isPointerType())
      copy(def(BO), get(LHS->getType()->isPointerType() ? LHS : RHS));
    return;
  case BO_PtrMemD:
    // A pointer to data member selects some subobject of the object.
    copy(def(BO), get(LHS));
    return;
  case BO_PtrMemI:
    copy(def(BO), get(LHS));
    use(get(LHS), BO);
    return;
  default:
    return;
  }
}

void Generator::visitCast(const CastExpr *CE) {
  const Expr *Sub = CE->getSubExpr();
  switch (CE->getCastKind()) {
  case CK_LValueToRValue:
    if (isPointerCapable(CE->getType()))
      load(def(CE), get(Sub));
    return;
  case CK_ArrayToPointerDecay:
    copy(def(CE), get(Sub));
    return;
  case CK_IntegralToPointer:
    issue(def(CE), exact(root(RootKind::Ret, CE, QualType())));
    return;
  case CK_NoOp:
  case CK_DerivedToBase:
  case CK_UncheckedDerivedToBase:
  case CK_BaseToDerived:
  case CK_Dynamic:
  case CK_BitCast:
  case CK_LValueBitCast:
  case CK_LValueToRValueBitCast:
  case CK_AddressSpaceConversion:
  case CK_AtomicToNonAtomic:
  case CK_NonAtomicToAtomic:
  case CK_UserDefinedConversion:
  case CK_ConstructorConversion:
    if (CE->isGLValue() || isPointerCapable(CE->getType()))
      copy(def(CE), get(Sub));
    return;
  default:
    return;
  }
}

void Generator::visitInitList(const Expr *E, ArrayRef<Expr *> Inits,
                              bool Transparent) {
  if (Transparent && Inits.size() == 1) {
    copy(def(E), get(Inits[0]));
    return;
  }
  if (!isPointerCapable(E->getType()))
    return;
  // One region stands for every element of an array: the array's value is
  // every element's.
  OriginID O = def(E);
  clear(O);
  for (const Expr *I : Inits)
    if (I && (canon(I)->isGLValue() || isPointerCapable(I->getType())))
      copy(O, value(I), /*Overwrite=*/false);
}

void Generator::visitNew(const CXXNewExpr *NE) {
  const FunctionDecl *OpNew = NE->getOperatorNew();
  if (NE->getNumPlacementArgs() == 1 && OpNew &&
      OpNew->isReservedGlobalPlacementOperator()) {
    // The new object reuses the storage: whatever lived there dies, and the
    // result designates the storage anew.
    OriginID Storage = get(NE->getPlacementArg(0));
    expire(Storage, EventKind::StorageReuse, NE->getBeginLoc());
    copy(def(NE), Storage, /*Overwrite=*/true, /*Fresh=*/true);
    return;
  }
  bool Allocating = NE->getNumPlacementArgs() == 0 ||
                    (OpNew && OpNew->isReplaceableGlobalAllocationFunction());
  if (!Allocating) {
    issue(def(NE), exact(root(RootKind::Ret, NE, NE->getAllocatedType())));
    return;
  }
  RegionID Heap = root(RootKind::Heap, NE, NE->getAllocatedType());
  OriginID O = def(NE);
  issue(O, exact(Heap));
  // The initializer of a single object stores into it.
  if (const Expr *Init = NE->getInitializer();
      Init && !NE->isArray() && isPointerCapable(NE->getAllocatedType()))
    store(O, value(Init), /*Strong=*/true, Init);
}

void Generator::visitTemporary(const MaterializeTemporaryExpr *MTE) {
  const Expr *Sub = MTE->getSubExpr();
  if (MTE->getStorageDuration() == SD_Static ||
      MTE->getStorageDuration() == SD_Thread) {
    issue(def(MTE), exact(root(RootKind::Literal, nullptr, QualType())));
    return;
  }
  RegionID R = root(RootKind::Temp, MTE, MTE->getType());
  if (Sub->getType()->isReferenceType() || isPointerCapable(Sub->getType()))
    copy(Ctx.Origins.getCell(R), value(Sub));
  issue(def(MTE), exact(R));
}

void Generator::visitCompoundLiteral(const CompoundLiteralExpr *CLE) {
  const Expr *Init = CLE->getInitializer();
  if (!CLE->isGLValue()) {
    if (isPointerCapable(CLE->getType()))
      copy(def(CLE), value(Init));
    return;
  }
  RegionID R = CLE->isFileScope() ? root(RootKind::Literal, nullptr, QualType())
                                  : root(RootKind::Temp, CLE, CLE->getType());
  if (!CLE->isFileScope() && isPointerCapable(CLE->getType()))
    copy(Ctx.Origins.getCell(R), value(Init));
  issue(def(CLE), exact(R));
}

/// True if \p FD is the C library function \p Name: a function of that name
/// with C language linkage, or declared in the global namespace or in std.
static bool isCLibraryFunction(const FunctionDecl *FD, StringRef Name) {
  const IdentifierInfo *II = FD->getIdentifier();
  if (!II || II->getName() != Name)
    return false;
  return FD->isExternC() || FD->isInStdNamespace() ||
         FD->getDeclContext()->getRedeclContext()->isTranslationUnit();
}

/// True if \p FD returns its first argument unchanged: std::move,
/// std::forward, std::addressof, and the other functions that only change a
/// value's category, type, or provenance.
static bool isIdentityFunction(const FunctionDecl *FD) {
  switch (FD->getBuiltinID()) {
  case Builtin::BI__builtin_addressof:
  case Builtin::BI__builtin_launder:
    return true;
  default:
    break;
  }
  const IdentifierInfo *II = FD->getIdentifier();
  if (!II || !FD->isInStdNamespace() || isa<CXXMethodDecl>(FD))
    return false;
  return llvm::StringSwitch<bool>(II->getName())
      .Cases({"move", "forward", "move_if_noexcept", "as_const"}, true)
      .Cases({"forward_like", "launder", "to_address", "addressof"}, true)
      .Case("__addressof", true)
      .Default(false);
}

/// True if \p FD is a global deallocation function a call names directly.
static bool isDirectDeallocation(const FunctionDecl *FD) {
  if (FD->getBuiltinID() == Builtin::BI__builtin_operator_delete)
    return true;
  OverloadedOperatorKind OO = FD->getOverloadedOperator();
  return (OO == OO_Delete || OO == OO_Array_Delete) &&
         FD->isReplaceableGlobalAllocationFunction();
}

bool Generator::visitKnownCall(const Expr *E, const CallParts &CP) {
  const FunctionDecl *Callee = CP.Callee;
  if (!Callee)
    return false;
  SourceLocation Loc = E->getExprLoc();
  if (isa<CXXDestructorDecl>(Callee) && CP.Object) {
    expire(get(CP.Object), EventKind::Destroy, Loc);
    return true;
  }
  if (!CP.Object && !CP.Args.empty() && isIdentityFunction(Callee)) {
    copy(def(E), get(CP.Args[0]));
    return true;
  }
  if (CP.Object)
    return false;
  if (isCLibraryFunction(Callee, "malloc") ||
      isCLibraryFunction(Callee, "calloc") ||
      isCLibraryFunction(Callee, "aligned_alloc")) {
    issue(def(E), exact(root(RootKind::Heap, E, QualType())));
    return true;
  }
  // Like a delete-expression's operand, the pointer free and realloc
  // release is not used.
  if (isCLibraryFunction(Callee, "realloc") && CP.Args.size() == 2) {
    expire(get(CP.Args[0]), EventKind::Delete, Loc);
    issue(def(E), exact(root(RootKind::Heap, E, QualType())));
    return true;
  }
  if (isCLibraryFunction(Callee, "free") && CP.Args.size() == 1) {
    expire(get(CP.Args[0]), EventKind::Delete, Loc);
    return true;
  }
  if (isDirectDeallocation(Callee) && !CP.Args.empty()) {
    for (const Expr *A : CP.Args)
      if (isPointerCapable(A->getType()))
        use(value(A), A);
    expire(get(CP.Args[0]), EventKind::Delete, Loc);
    return true;
  }
  return false;
}

void Generator::visitPseudoDestructorCall(const CallExpr *CE,
                                          const CXXPseudoDestructorExpr *PDE) {
  OriginID Base = get(PDE->getBase());
  if (PDE->isArrow())
    use(Base, CE);
  expire(Base, EventKind::Destroy, CE->getExprLoc());
}

void Generator::visitCall(const Expr *E) {
  CallParts CP;
  if (const auto *CE = dyn_cast<CXXConstructExpr>(E)) {
    CP.Callee = CE->getConstructor();
    CP.Args.append(CE->arg_begin(), CE->arg_end());
  } else if (const auto *MCE = dyn_cast<CXXMemberCallExpr>(E)) {
    CP.Callee = MCE->getMethodDecl();
    CP.Object = MCE->getImplicitObjectArgument();
    if (const auto *ME = dyn_cast<MemberExpr>(MCE->getCallee()->IgnoreParens()))
      CP.ObjectIsPointer = ME->isArrow();
    else
      CP.ObjectIsPointer = CP.Object && CP.Object->getType()->isPointerType();
    CP.Args.append(MCE->arg_begin(), MCE->arg_end());
  } else if (const auto *CE = dyn_cast<CallExpr>(E)) {
    if (const auto *PDE = dyn_cast<CXXPseudoDestructorExpr>(
            CE->getCallee()->IgnoreParens())) {
      visitPseudoDestructorCall(CE, PDE);
      return;
    }
    CP.Callee = CE->getDirectCallee();
    unsigned First = 0;
    if (const auto *MD = dyn_cast_or_null<CXXMethodDecl>(CP.Callee);
        MD && isa<CXXOperatorCallExpr>(CE) &&
        MD->isImplicitObjectMemberFunction() && CE->getNumArgs() > 0) {
      CP.Object = CE->getArg(0);
      First = 1;
    }
    for (unsigned I = First, N = CE->getNumArgs(); I < N; ++I)
      CP.Args.push_back(CE->getArg(I));
  } else {
    return;
  }

  if (CP.Object && CP.ObjectIsPointer)
    use(get(CP.Object), E);
  if (visitKnownCall(E, CP))
    return;
  // Passing a value that can hold a pointer uses it.
  for (const Expr *A : CP.Args)
    if (isPointerCapable(A->getType()))
      use(value(A), A);
  // An implicit or defaulted copy or move assignment writes the whole
  // object with values the analysis does not follow.
  if (const auto *MD = dyn_cast_or_null<CXXMethodDecl>(CP.Callee);
      MD && CP.Object && !MD->isUserProvided() &&
      (MD->isCopyAssignmentOperator() || MD->isMoveAssignmentOperator())) {
    OriginID Obj = get(CP.Object);
    havoc(Obj);
    copy(def(E), Obj);
    return;
  }
  // A call's pointer or reference result designates an object of its own.
  if (E->isGLValue() || isPointerCapable(E->getType()))
    issue(def(E), exact(root(RootKind::Ret, E, QualType())));
}

void Generator::visitExpr(const Expr *E) {
  switch (E->getStmtClass()) {
  case Stmt::DeclRefExprClass:
    return visitDeclRef(cast<DeclRefExpr>(E));
  case Stmt::MemberExprClass:
    return visitMember(cast<MemberExpr>(E));
  case Stmt::UnaryOperatorClass:
    return visitUnary(cast<UnaryOperator>(E));
  case Stmt::BinaryOperatorClass:
  case Stmt::CompoundAssignOperatorClass:
    return visitBinary(cast<BinaryOperator>(E));
  case Stmt::ArraySubscriptExprClass: {
    const Expr *Base = cast<ArraySubscriptExpr>(E)->getBase();
    if (!Base->getType()->isPointerType())
      return;
    copy(def(E), get(Base));
    use(get(Base), E);
    return;
  }
  case Stmt::ImplicitCastExprClass:
  case Stmt::CStyleCastExprClass:
  case Stmt::CXXStaticCastExprClass:
  case Stmt::CXXDynamicCastExprClass:
  case Stmt::CXXReinterpretCastExprClass:
  case Stmt::CXXConstCastExprClass:
  case Stmt::CXXFunctionalCastExprClass:
  case Stmt::CXXAddrspaceCastExprClass:
  case Stmt::BuiltinBitCastExprClass:
    return visitCast(cast<CastExpr>(E));
  case Stmt::InitListExprClass: {
    const auto *ILE = cast<InitListExpr>(E);
    return visitInitList(E, ILE->inits(), ILE->isTransparent());
  }
  case Stmt::CXXParenListInitExprClass:
    return visitInitList(E, cast<CXXParenListInitExpr>(E)->getInitExprs(),
                         /*Transparent=*/false);
  case Stmt::ConditionalOperatorClass:
  case Stmt::BinaryConditionalOperatorClass: {
    if (!E->isGLValue() && !isPointerCapable(E->getType()))
      return;
    const auto *CO = cast<AbstractConditionalOperator>(E);
    OriginID O = def(E);
    copy(O, get(CO->getTrueExpr()));
    copy(O, get(CO->getFalseExpr()), /*Overwrite=*/false);
    return;
  }
  case Stmt::StmtExprClass: {
    if (!E->isGLValue() && !isPointerCapable(E->getType()))
      return;
    const CompoundStmt *CS = cast<StmtExpr>(E)->getSubStmt();
    if (const auto *Last = dyn_cast_or_null<Expr>(CS->body_back()))
      copy(def(E), get(Last));
    return;
  }
  case Stmt::CXXThisExprClass:
    issue(def(E), exact(thisRegion()));
    return;
  case Stmt::StringLiteralClass:
  case Stmt::PredefinedExprClass:
  case Stmt::ObjCEncodeExprClass:
  case Stmt::CXXTypeidExprClass:
  case Stmt::CXXUuidofExprClass:
    issue(def(E), exact(root(RootKind::Literal, nullptr, QualType())));
    return;
  case Stmt::MaterializeTemporaryExprClass:
    return visitTemporary(cast<MaterializeTemporaryExpr>(E));
  case Stmt::CompoundLiteralExprClass:
    return visitCompoundLiteral(cast<CompoundLiteralExpr>(E));
  case Stmt::CXXNewExprClass:
    return visitNew(cast<CXXNewExpr>(E));
  case Stmt::CXXDeleteExprClass: {
    // The operand of a delete-expression is not used.
    const auto *DE = cast<CXXDeleteExpr>(E);
    expire(get(DE->getArgument()), EventKind::Delete, DE->getBeginLoc());
    return;
  }
  case Stmt::CallExprClass:
  case Stmt::CXXMemberCallExprClass:
  case Stmt::CXXOperatorCallExprClass:
  case Stmt::UserDefinedLiteralClass:
  case Stmt::CUDAKernelCallExprClass:
  case Stmt::CXXConstructExprClass:
  case Stmt::CXXTemporaryObjectExprClass:
    return visitCall(E);
  case Stmt::CXXThrowExprClass:
    return visitThrow(cast<CXXThrowExpr>(E));
  case Stmt::VAArgExprClass:
    if (isPointerCapable(E->getType()))
      issue(def(E), exact(root(RootKind::Ret, E, QualType())));
    return;
  default:
    return;
  }
}

//===----------------------------------------------------------------------===//
// Statements and other elements
//===----------------------------------------------------------------------===//

void Generator::visitDeclStmt(const DeclStmt *DS) {
  for (const Decl *Dc : DS->decls()) {
    const auto *V = dyn_cast<VarDecl>(Dc);
    if (!V)
      continue;
    QualType T = V->getType();
    const Expr *Init = V->getInit();
    bool Ref = T->isReferenceType();
    if (V->hasLocalStorage()) {
      RegionID R = root(RootKind::Local, V, T);
      // The object's lifetime begins: nothing stored in an earlier one
      // remains.
      if (!Ref && (T->isRecordType() || T->isArrayType()))
        reset(R);
      if (Init && (Ref || isPointerCapable(T)))
        copy(Ctx.Origins.getCell(R), Ref ? get(Init) : value(Init));
      continue;
    }
    // A static local's initializer stores into its static object.
    if (Init && V->isLocalVarDecl() && (Ref || isPointerCapable(T))) {
      OriginID Loc = temp();
      issue(Loc, exact(root(RootKind::Static, V, T)));
      store(Loc, Ref ? get(Init) : value(Init), /*Strong=*/true, Init);
    }
  }
}

void Generator::visitReturn(const ReturnStmt *RS) {
  if (!ReturnsDone.insert(RS).second)
    return;
  const Expr *RV = RS->getRetValue();
  QualType RT = returnType();
  if (!RV || RT.isNull())
    return;
  OriginID V;
  if (RT->isReferenceType())
    V = get(RV);
  else if (isPointerCapable(RT))
    V = value(RV);
  else
    return;
  use(V, RV);
  escape(V, RV, /*Throw=*/false);
}

void Generator::visitThrow(const CXXThrowExpr *TE) {
  const Expr *Sub = TE->getSubExpr();
  if (!Sub || !isPointerCapable(Sub->getType()))
    return;
  OriginID V = value(Sub);
  use(V, Sub);
  escape(V, Sub, /*Throw=*/true);
}

void Generator::visitInitializer(const CXXCtorInitializer *I) {
  const Expr *Init = I->getInit();
  const FieldDecl *F = I->getAnyMember();
  if (!Init || !F)
    return;
  RegionID R = thisRegion();
  if (const IndirectFieldDecl *IFD = I->getIndirectMember()) {
    for (const NamedDecl *ND : IFD->chain())
      if (const auto *Step = dyn_cast<FieldDecl>(ND))
        R = Ctx.Locs.getField(R, Step);
  } else {
    R = Ctx.Locs.getField(R, F);
  }
  QualType T = F->getType();
  bool Ref = T->isReferenceType();
  if (!Ref && !isPointerCapable(T))
    return;
  OriginID Loc = temp();
  issue(Loc, exact(R));
  store(Loc, Ref ? get(Init) : value(Init), /*Strong=*/true, Init);
}

void Generator::visitHandler(const CXXCatchStmt *CS) {
  // A reference exception variable designates the exception object, which
  // lives until the variable's lifetime ends.
  const VarDecl *V = CS->getExceptionDecl();
  if (!V || !V->getType()->isReferenceType())
    return;
  RegionID Obj = root(RootKind::Temp, CS, V->getType().getNonReferenceType());
  issue(Ctx.Origins.getCell(root(RootKind::Local, V, V->getType())),
        exact(Obj));
}

ArrayRef<const MaterializeTemporaryExpr *>
Generator::getExtended(const VarDecl *V) {
  auto [It, Inserted] = Extended.try_emplace(V);
  if (Inserted && V->getInit()) {
    SmallVector<const Stmt *, 16> Worklist{V->getInit()};
    while (!Worklist.empty()) {
      const Stmt *S = Worklist.pop_back_val();
      if (!S || isa<LambdaExpr, BlockExpr>(S))
        continue;
      if (const auto *MTE = dyn_cast<MaterializeTemporaryExpr>(S);
          MTE && MTE->getExtendingDecl() == V &&
          MTE->getStorageDuration() == SD_Automatic)
        It->second.push_back(MTE);
      for (const Stmt *Child : S->children())
        Worklist.push_back(Child);
    }
  }
  return It->second;
}

void Generator::visitLifetimeEnds(const CFGLifetimeEnds &LE) {
  const VarDecl *V = LE.getVarDecl();
  if (!V || !V->hasLocalStorage())
    return;
  SourceLocation Loc = LE.getTriggerStmt()->getEndLoc();
  expireRoot(RootKind::Local, V, EventKind::ScopeEnd, Loc, V);
  for (const MaterializeTemporaryExpr *MTE : getExtended(V))
    expireRoot(RootKind::Temp, MTE, EventKind::ScopeEnd, Loc, V);
  if (const CXXCatchStmt *CS = HandlerOf.lookup(V))
    expireRoot(RootKind::Temp, CS, EventKind::ScopeEnd, Loc, V);
}

void Generator::visitCleanup(const CFGFullExprCleanup &C) {
  for (const MaterializeTemporaryExpr *MTE : C.getExpiringMTEs())
    if (!MTE->getExtendingDecl() &&
        MTE->getStorageDuration() == SD_FullExpression)
      expireRoot(RootKind::Temp, MTE, EventKind::FullExprEnd,
                 C.getCleanupLoc());
}

void Generator::enterHandlers() {
  // Entering a handler ends every automatic object of its try block: the
  // exception edges that reach it skip their lifetime ends.
  for (auto [B, CS] : Handlers) {
    const auto *Try =
        dyn_cast_or_null<CXXTryStmt>(AC.getParentMap().getParent(CS));
    if (!Try)
      continue;
    Cur.clear();
    CurBlock = B->getBlockID();
    SourceLocation Loc = CS->getCatchLoc();
    SmallVector<const Stmt *, 32> Worklist{Try->getTryBlock()};
    while (!Worklist.empty()) {
      const Stmt *S = Worklist.pop_back_val();
      if (!S || isa<LambdaExpr, BlockExpr>(S))
        continue;
      if (const auto *DS = dyn_cast<DeclStmt>(S)) {
        for (const Decl *Dc : DS->decls())
          if (const auto *V = dyn_cast<VarDecl>(Dc); V && V->hasLocalStorage())
            expireRoot(RootKind::Local, V, EventKind::HandlerEntry, Loc, V);
      } else if (const auto *MTE = dyn_cast<MaterializeTemporaryExpr>(S)) {
        if (MTE->getStorageDuration() == SD_FullExpression ||
            MTE->getStorageDuration() == SD_Automatic)
          expireRoot(RootKind::Temp, MTE, EventKind::HandlerEntry, Loc);
      } else if (const auto *Inner = dyn_cast<CXXCatchStmt>(S)) {
        if (const VarDecl *V = Inner->getExceptionDecl())
          expireRoot(RootKind::Local, V, EventKind::HandlerEntry, Loc, V);
        expireRoot(RootKind::Temp, Inner, EventKind::HandlerEntry, Loc);
      }
      for (const Stmt *Child : S->children())
        Worklist.push_back(Child);
    }
    auto &Facts = Ctx.Facts.getBlockFacts(B->getBlockID());
    Facts.insert(Facts.begin(), Cur.begin(), Cur.end());
  }
}

void Generator::visitElement(const CFGElement &El) {
  if (std::optional<CFGStmt> CS = El.getAs<CFGStmt>()) {
    const Stmt *S = CS->getStmt();
    if (const auto *E = dyn_cast<Expr>(S)) {
      visitExpr(E);
      // A return is checked at its value's own element, before the cleanups
      // of the full-expression that precede the ReturnStmt element.
      if (canon(E) == E)
        if (auto It = ReturnOf.find(E); It != ReturnOf.end())
          visitReturn(It->second);
    } else if (const auto *DS = dyn_cast<DeclStmt>(S)) {
      visitDeclStmt(DS);
    } else if (const auto *RS = dyn_cast<ReturnStmt>(S)) {
      visitReturn(RS);
    } else if (const auto *CS = dyn_cast<CXXCatchStmt>(S)) {
      visitHandler(CS);
    }
  } else if (std::optional<CFGInitializer> I = El.getAs<CFGInitializer>()) {
    visitInitializer(I->getInitializer());
  } else if (std::optional<CFGLifetimeEnds> LE = El.getAs<CFGLifetimeEnds>()) {
    visitLifetimeEnds(*LE);
  } else if (std::optional<CFGFullExprCleanup> C =
                 El.getAs<CFGFullExprCleanup>()) {
    visitCleanup(*C);
  }
  // A value another block set is consumed here; clearing it keeps the value
  // of an earlier iteration from reaching a later join.
  for (OriginID O : CrossBlockReads)
    clear(O);
  CrossBlockReads.clear();
}

void Generator::visitBlock(const CFGBlock *B) {
  Cur.clear();
  CurBlock = B->getBlockID();
  if (const auto *CS = dyn_cast_or_null<CXXCatchStmt>(B->getLabel()))
    Handlers.push_back({B, CS});
  for (const CFGElement &El : *B)
    visitElement(El);
  Ctx.Facts.getBlockFacts(B->getBlockID()).append(Cur.begin(), Cur.end());
}

void Generator::seedEntry() {
  Cur.clear();
  CurBlock = Cfg.getEntry().getBlockID();
  // A reference parameter designates, and a pointer parameter holds, the
  // object the caller passed.
  for (const ParmVarDecl *P : parameters()) {
    QualType T = P->getType();
    TypeKind K = getTypeKind(T);
    if (K == TypeKind::Value)
      continue;
    RegionID Local = root(RootKind::Local, P, T);
    RegionID Param = root(RootKind::Param, P, T->getPointeeType());
    issue(Ctx.Origins.getCell(Local), exact(Param));
  }
  // A member of *this holds, on entry, a pointer to an object the body knows
  // only as that member's pointee; a constructor's own members hold nothing
  // until their member initializer.
  const auto *Ctor = dyn_cast<CXXConstructorDecl>(D);
  if (Ctor && Ctor->isDelegatingConstructor())
    Ctor = nullptr;
  for (RegionID R : ThisMembers) {
    const Region &Member = Ctx.Locs.region(R);
    if (Member.S != Step::Field ||
        (!Member.Type->isReferenceType() && !isPointerCapable(Member.Type)))
      continue;
    RegionID Top = R;
    while (Ctx.Locs.region(Top).Depth > 1)
      Top = Ctx.Locs.region(Top).Parent;
    OriginID Cell = Ctx.Origins.getCell(R);
    if (Ctor && Ctx.Locs.region(Top).Field->getParent() == Ctor->getParent()) {
      clear(Cell);
      continue;
    }
    bool Collapsed = false;
    issue(Cell, Ctx.Locs.getToken(Ctx.Locs.getLoad(R, Collapsed), Collapsed));
  }
  auto &Facts = Ctx.Facts.getBlockFacts(Cfg.getEntry().getBlockID());
  Facts.insert(Facts.begin(), Cur.begin(), Cur.end());
}

void Generator::markPersistentOrigins() {
  for (const CFGBlock *B : Cfg) {
    int ID = B->getBlockID();
    auto Note = [&](OriginID O) {
      if (!O)
        return;
      OriginInfo &Info = Ctx.Origins.info(O);
      if (Info.Persistent)
        return;
      if (Info.FirstBlock < 0)
        Info.FirstBlock = ID;
      else if (Info.FirstBlock != ID)
        Info.Persistent = true;
    };
    for (const Fact *F : Ctx.Facts.getFacts(B)) {
      Note(F->Dst);
      Note(F->Src);
    }
  }
}

void Generator::run() {
  // Map each return value to its statement; lambda bodies are separate.
  if (const Stmt *Body = D->getBody()) {
    SmallVector<const Stmt *, 32> Worklist{Body};
    while (!Worklist.empty()) {
      const Stmt *S = Worklist.pop_back_val();
      if (!S || isa<LambdaExpr, BlockExpr>(S))
        continue;
      if (const auto *RS = dyn_cast<ReturnStmt>(S))
        if (const Expr *RV = RS->getRetValue())
          ReturnOf[canon(RV)] = RS;
      if (const auto *CS = dyn_cast<CXXCatchStmt>(S))
        if (const VarDecl *V = CS->getExceptionDecl();
            V && V->getType()->isReferenceType())
          HandlerOf[V] = CS;
      for (const Stmt *Child : S->children())
        Worklist.push_back(Child);
    }
  }
  // The reachable blocks in reverse post-order, then the unreachable ones.
  llvm::BitVector Visited(Cfg.getNumBlockIDs());
  for (const CFGBlock *B : *AC.getAnalysis<PostOrderCFGView>()) {
    visitBlock(B);
    Visited.set(B->getBlockID());
  }
  for (const CFGBlock *B : llvm::reverse(Cfg))
    if (!Visited.test(B->getBlockID()))
      visitBlock(B);
  enterHandlers();
  seedEntry();
  markPersistentOrigins();
}

void generateFacts(BodyContext &Ctx, AnalysisDeclContext &AC, const CFG &Cfg) {
  Generator(Ctx, AC, Cfg).run();
}

} // namespace clang::profiles::invalidation::detail
