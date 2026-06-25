//===--- LowerToVIR.cpp - Veyra AST/Sema to VIR Lowering -------------------===//
//
// This file is part of the SalesAutoMate(TM) Veyra project
//
// Copyright (C) 2025-2026 SalesAutoMate(TM) / Rajdeep Chatterjee
// Authors: Rajdeep Chatterjee, ChatGPT
//
//===----------------------------------------------------------------------===//
//
// AST/sema to VIR lowering implementation.
//
//===----------------------------------------------------------------------===//

#include "veyra/VIR/LowerToVIR.h"

#include "veyra/AST/Decl.h"
#include "veyra/AST/Expr.h"
#include "veyra/AST/Module.h"
#include "veyra/AST/Stmt.h"
#include "veyra/AST/Type.h"
#include "veyra/Basic/SourceLocation.h"
#include "veyra/Basic/StringRef.h"
#include "veyra/VIR/VIRBlock.h"
#include "veyra/VIR/VIRFunction.h"
#include "veyra/VIR/VIRInst.h"
#include "veyra/VIR/VIRModule.h"
#include "veyra/VIR/VIRType.h"
#include "veyra/VIR/VIRValue.h"

#include <memory>
#include <string>
#include <utility>
#include <vector>

namespace veyra {
namespace vir {

namespace {

static basic::StringRef kAnonymousModuleName = "anonymous.module";

static VIRLinkageKind classifyLinkageFromFunction(const ast::FuncDecl &decl) noexcept {
  if (decl.isExtern()) {
    return VIRLinkageKind::External;
  }
  return VIRLinkageKind::Internal;
}

static VIRLinkageKind classifyLinkageFromConst(const ast::ConstDecl &) noexcept {
  return VIRLinkageKind::Internal;
}

static std::string makeBlockName(const char *prefix, std::size_t index) {
  std::string result(prefix);
  result += ".";
  result += std::to_string(index);
  return result;
}

} // namespace

LowerToVIR::LowerToVIR(ast::ASTContext &astContext,
                       sema::Sema &sema,
                       basic::DiagnosticEngine &diagnostics) noexcept
    : ASTContext_(astContext),
      Sema_(sema),
      Diagnostics_(diagnostics),
      Builder_(nullptr) {}

//===----------------------------------------------------------------------===//
// Top-level entry points
//===----------------------------------------------------------------------===//

std::unique_ptr<VIRModule> LowerToVIR::lower() {
  clearMaps();
  HadError_ = false;

  if (ASTContext_.empty()) {
    auto module = std::make_unique<VIRModule>(kAnonymousModuleName);
    setCurrentVIRModule(module.get());
    return module;
  }

  const ast::Module *primary = ASTContext_.getPrimaryModule();
  if (primary == nullptr) {
    auto module = std::make_unique<VIRModule>(kAnonymousModuleName);
    setCurrentVIRModule(module.get());
    return module;
  }

  ast::Module *mutablePrimary = ASTContext_.getPrimaryModule();
  if (mutablePrimary == nullptr) {
    auto module = std::make_unique<VIRModule>(kAnonymousModuleName);
    setCurrentVIRModule(module.get());
    return module;
  }

  return lowerModule(*mutablePrimary);
}

std::unique_ptr<VIRModule> LowerToVIR::lowerModule(ast::Module &module) {
  clearMaps();
  HadError_ = false;

  std::string moduleName = module.getModuleName().str();
  if (moduleName.empty()) {
    moduleName = kAnonymousModuleName.str();
  }

  auto virModule = std::make_unique<VIRModule>(moduleName);
  setCurrentVIRModule(virModule.get());

  if (!lowerModuleImpl(module)) {
    return virModule;
  }

  return virModule;
}

bool LowerToVIR::lowerDecl(ast::Decl &decl) {
  return lowerDeclImpl(decl);
}

bool LowerToVIR::lowerStmt(ast::Stmt &stmt) {
  return lowerStmtImpl(stmt);
}

VIRValue *LowerToVIR::lowerExpr(ast::Expr &expr) {
  return lowerExprImpl(expr);
}

VIRType *LowerToVIR::lowerType(ast::TypeNode &typeNode) {
  return lowerTypeImpl(typeNode);
}

//===----------------------------------------------------------------------===//
// Declaration lowering
//===----------------------------------------------------------------------===//

bool LowerToVIR::lowerModuleDecl(ast::ModuleDecl &decl) {
  if (CurrentModule_ == nullptr) {
    diagnoseError(decl, "no active VIR module for module declaration");
    return false;
  }

  if (!decl.getModuleName().empty()) {
    CurrentModule_->setModuleName(decl.getModuleName());
  }
  return true;
}

bool LowerToVIR::lowerImportDecl(ast::ImportDecl &decl) {
  (void)decl;
  return true;
}

bool LowerToVIR::lowerTypeAliasDecl(ast::TypeAliasDecl &decl) {
  if (decl.getAliasedType() == nullptr) {
    diagnoseError(decl, "type alias missing aliased type");
    return false;
  }

  VIRType *lowered = lowerType(*decl.getAliasedType());
  if (lowered == nullptr) {
    diagnoseError(decl, "failed to lower aliased type");
    return false;
  }

  mapType(decl.getAliasedType(), lowered);
  return true;
}

bool LowerToVIR::lowerConstDecl(ast::ConstDecl &decl) {
  if (CurrentModule_ == nullptr) {
    diagnoseError(decl, "no active VIR module for const declaration");
    return false;
  }

  ast::TypeNode *astType = decl.getType();
  if (astType == nullptr) {
    diagnoseError(decl, "const declaration missing type");
    return false;
  }

  VIRType *virType = lowerType(*astType);
  if (virType == nullptr) {
    diagnoseError(decl, "failed to lower const type");
    return false;
  }

  VIRValue *globalValue =
      Builder_.createValue(VIRValueKind::Global, virType, decl.getName());
  if (globalValue == nullptr) {
    diagnoseError(decl, "failed to create VIR const/global value");
    return false;
  }

  mapDecl(&decl, globalValue);

  if (decl.getInitializer() != nullptr) {
    VIRValue *initValue = lowerExpr(*decl.getInitializer());
    if (initValue == nullptr) {
      diagnoseError(decl, "failed to lower const initializer");
      return false;
    }
    (void)initValue;
  }

  return true;
}

bool LowerToVIR::lowerFuncDecl(ast::FuncDecl &decl) {
  if (CurrentModule_ == nullptr) {
    diagnoseError(decl, "no active VIR module for function declaration");
    return false;
  }

  ast::TypeNode *returnTypeNode = decl.getReturnType();
  VIRType *returnType = nullptr;

  if (returnTypeNode != nullptr) {
    returnType = lowerType(*returnTypeNode);
  } else {
    returnType = Builder_.getVoidType();
  }

  if (returnType == nullptr) {
    diagnoseError(decl, "failed to lower function return type");
    return false;
  }

  VIRFunction *function =
      Builder_.createFunction(decl.getName(),
                              returnType,
                              classifyLinkageFromFunction(decl),
                              decl.isExtern());

  if (function == nullptr) {
    diagnoseError(decl, "failed to create VIR function");
    return false;
  }

  mapDecl(&decl, Builder_.createValue(VIRValueKind::Global, returnType, decl.getName()));

  for (std::size_t i = 0; i < decl.getParamCount(); ++i) {
    ast::ParamDecl *param = decl.getParam(i);
    if (param == nullptr) {
      continue;
    }

    VIRType *paramType = nullptr;
    if (param->getType() != nullptr) {
      paramType = lowerType(*param->getType());
    }

    if (paramType == nullptr) {
      diagnoseError(*param, "failed to lower parameter type");
      return false;
    }

    Builder_.appendParam(*function, param->getName(), paramType);

    VIRValue *paramValue =
        Builder_.createParamValue(param->getName(), paramType);
    if (paramValue != nullptr) {
      mapDecl(param, paramValue);
    }
  }

  if (decl.isExtern()) {
    return true;
  }

  VIRFunction *savedFunction = CurrentFunction_;
  VIRBasicBlock *savedBreak = CurrentBreakTarget_;
  VIRBasicBlock *savedContinue = CurrentContinueTarget_;

  setCurrentVIRFunction(function);

  VIRBasicBlock *entry = Builder_.createBlock(function, "entry");
  if (entry == nullptr) {
    diagnoseError(decl, "failed to create function entry block");
    setCurrentVIRFunction(savedFunction);
    setCurrentBreakTarget(savedBreak);
    setCurrentContinueTarget(savedContinue);
    return false;
  }

  Builder_.setInsertBlock(entry);

  bool ok = true;
  if (decl.getBody() != nullptr) {
    ok = lowerStmt(*decl.getBody());
  }

  if (ok && entry->getInstructionCount() == 0) {
    if (returnType->isVoidType()) {
      Builder_.createRetInst(nullptr);
    }
  }

  setCurrentVIRFunction(savedFunction);
  Builder_.setInsertBlock(nullptr);
  setCurrentBreakTarget(savedBreak);
  setCurrentContinueTarget(savedContinue);
  return ok;
}

bool LowerToVIR::lowerStructDecl(ast::StructDecl &decl) {
  if (CurrentModule_ == nullptr) {
    diagnoseError(decl, "no active VIR module for struct declaration");
    return false;
  }

  VIRType *structType = Builder_.createStructType(decl.getName());
  if (structType == nullptr) {
    diagnoseError(decl, "failed to create VIR struct type");
    return false;
  }

  /* struct decl is not a TypeNode; mapping skipped for v0.1 */

  for (std::size_t i = 0; i < decl.getFieldCount(); ++i) {
    ast::FieldDecl *field = decl.getField(i);
    if (field == nullptr || field->getType() == nullptr) {
      continue;
    }

    VIRType *fieldType = lowerType(*field->getType());
    if (fieldType == nullptr) {
      diagnoseError(*field, "failed to lower struct field type");
      return false;
    }

    structType->addStructField(field->getName(), fieldType);
  }

  return true;
}

bool LowerToVIR::lowerEnumDecl(ast::EnumDecl &decl) {
  (void)decl;
  return true;
}

bool LowerToVIR::lowerFieldDecl(ast::FieldDecl &decl) {
  if (decl.getType() == nullptr) {
    diagnoseError(decl, "field declaration missing type");
    return false;
  }

  return lowerType(*decl.getType()) != nullptr;
}

bool LowerToVIR::lowerParamDecl(ast::ParamDecl &decl) {
  if (decl.getType() == nullptr) {
    diagnoseError(decl, "parameter declaration missing type");
    return false;
  }

  return lowerType(*decl.getType()) != nullptr;
}

//===----------------------------------------------------------------------===//
// Statement lowering
//===----------------------------------------------------------------------===//

bool LowerToVIR::lowerBlockStmt(ast::BlockStmt &stmt) {
  for (std::size_t i = 0; i < stmt.getStmtCount(); ++i) {
    ast::Stmt *child = stmt.getStmt(i);
    if (child == nullptr) {
      continue;
    }

    if (!lowerStmt(*child)) {
      return false;
    }
  }
  return true;
}

bool LowerToVIR::lowerIfStmt(ast::IfStmt &stmt) {
  if (CurrentFunction_ == nullptr) {
    diagnoseError(stmt, "if statement lowered outside function");
    return false;
  }

  VIRValue *condition = nullptr;
  if (stmt.getCondition() != nullptr) {
    condition = lowerExpr(*stmt.getCondition());
  }

  if (condition == nullptr) {
    diagnoseError(stmt, "failed to lower if condition");
    return false;
  }

  VIRBasicBlock *thenBlock = createBlockInCurrentFunction("if.then");
  VIRBasicBlock *elseBlock = createBlockInCurrentFunction("if.else");
  VIRBasicBlock *mergeBlock = createBlockInCurrentFunction("if.end");

  if (thenBlock == nullptr || mergeBlock == nullptr) {
    diagnoseError(stmt, "failed to create if blocks");
    return false;
  }

  if (elseBlock == nullptr && stmt.getElseClause() != nullptr) {
    diagnoseError(stmt, "failed to create else block");
    return false;
  }

  Builder_.createCondBrInst(condition,
                            thenBlock,
                            stmt.getElseClause() != nullptr ? elseBlock : mergeBlock);

  Builder_.setInsertBlock(thenBlock);
  if (stmt.getThenBlock() != nullptr && !lowerStmt(*stmt.getThenBlock())) {
    return false;
  }
  if (!thenBlock->hasTerminator()) {
    Builder_.createBrInst(mergeBlock);
  }

  if (stmt.getElseClause() != nullptr) {
    Builder_.setInsertBlock(elseBlock);
    if (!lowerStmt(*stmt.getElseClause())) {
      return false;
    }
    if (!elseBlock->hasTerminator()) {
      Builder_.createBrInst(mergeBlock);
    }
  }

  Builder_.setInsertBlock(mergeBlock);
  return true;
}

bool LowerToVIR::lowerWhileStmt(ast::WhileStmt &stmt) {
  if (CurrentFunction_ == nullptr) {
    diagnoseError(stmt, "while statement lowered outside function");
    return false;
  }

  VIRBasicBlock *condBlock = createBlockInCurrentFunction("while.cond");
  VIRBasicBlock *bodyBlock = createBlockInCurrentFunction("while.body");
  VIRBasicBlock *endBlock = createBlockInCurrentFunction("while.end");

  if (condBlock == nullptr || bodyBlock == nullptr || endBlock == nullptr) {
    diagnoseError(stmt, "failed to create while blocks");
    return false;
  }

  Builder_.createBrInst(condBlock);

  Builder_.setInsertBlock(condBlock);
  VIRValue *condition =
      stmt.getCondition() != nullptr ? lowerExpr(*stmt.getCondition()) : nullptr;
  if (condition == nullptr) {
    diagnoseError(stmt, "failed to lower while condition");
    return false;
  }
  Builder_.createCondBrInst(condition, bodyBlock, endBlock);

  VIRBasicBlock *savedBreak = CurrentBreakTarget_;
  VIRBasicBlock *savedContinue = CurrentContinueTarget_;
  setCurrentBreakTarget(endBlock);
  setCurrentContinueTarget(condBlock);

  Builder_.setInsertBlock(bodyBlock);
  if (stmt.getBody() != nullptr && !lowerStmt(*stmt.getBody())) {
    setCurrentBreakTarget(savedBreak);
    setCurrentContinueTarget(savedContinue);
    return false;
  }
  if (!bodyBlock->hasTerminator()) {
    Builder_.createBrInst(condBlock);
  }

  setCurrentBreakTarget(savedBreak);
  setCurrentContinueTarget(savedContinue);

  Builder_.setInsertBlock(endBlock);
  return true;
}

bool LowerToVIR::lowerForStmt(ast::ForStmt &stmt) {
  if (CurrentFunction_ == nullptr) {
    diagnoseError(stmt, "for statement lowered outside function");
    return false;
  }

  if (stmt.getRangeExpr() != nullptr) {
    VIRValue *rangeValue = lowerExpr(*stmt.getRangeExpr());
    if (rangeValue == nullptr) {
      diagnoseError(stmt, "failed to lower for-range expression");
      return false;
    }
  }

  VIRBasicBlock *bodyBlock = createBlockInCurrentFunction("for.body");
  VIRBasicBlock *stepBlock = createBlockInCurrentFunction("for.step");
  VIRBasicBlock *endBlock = createBlockInCurrentFunction("for.end");

  if (bodyBlock == nullptr || stepBlock == nullptr || endBlock == nullptr) {
    diagnoseError(stmt, "failed to create for blocks");
    return false;
  }

  Builder_.createBrInst(bodyBlock);

  VIRBasicBlock *savedBreak = CurrentBreakTarget_;
  VIRBasicBlock *savedContinue = CurrentContinueTarget_;
  setCurrentBreakTarget(endBlock);
  setCurrentContinueTarget(stepBlock);

  Builder_.setInsertBlock(bodyBlock);
  if (stmt.getBody() != nullptr && !lowerStmt(*stmt.getBody())) {
    setCurrentBreakTarget(savedBreak);
    setCurrentContinueTarget(savedContinue);
    return false;
  }
  if (!bodyBlock->hasTerminator()) {
    Builder_.createBrInst(stepBlock);
  }

  Builder_.setInsertBlock(stepBlock);
  Builder_.createBrInst(endBlock);

  setCurrentBreakTarget(savedBreak);
  setCurrentContinueTarget(savedContinue);

  Builder_.setInsertBlock(endBlock);
  return true;
}

bool LowerToVIR::lowerReturnStmt(ast::ReturnStmt &stmt) {
  VIRValue *value = nullptr;
  if (stmt.getValue() != nullptr) {
    value = lowerExpr(*stmt.getValue());
    if (value == nullptr) {
      diagnoseError(stmt, "failed to lower return expression");
      return false;
    }
  }

  if (Builder_.createRetInst(value) == nullptr) {
    diagnoseError(stmt, "failed to create return instruction");
    return false;
  }

  return true;
}

bool LowerToVIR::lowerBreakStmt(ast::BreakStmt &stmt) {
  if (CurrentBreakTarget_ == nullptr) {
    diagnoseError(stmt, "break used outside loop during VIR lowering");
    return false;
  }

  return Builder_.createBrInst(CurrentBreakTarget_) != nullptr;
}

bool LowerToVIR::lowerContinueStmt(ast::ContinueStmt &stmt) {
  if (CurrentContinueTarget_ == nullptr) {
    diagnoseError(stmt, "continue used outside loop during VIR lowering");
    return false;
  }

  return Builder_.createBrInst(CurrentContinueTarget_) != nullptr;
}

bool LowerToVIR::lowerExprStmt(ast::ExprStmt &stmt) {
  if (stmt.getExpr() == nullptr) {
    return true;
  }

  return lowerExpr(*stmt.getExpr()) != nullptr;
}

bool LowerToVIR::lowerLetStmt(ast::LetStmt &stmt) {
  if (stmt.getInitializer() == nullptr) {
    diagnoseError(stmt, "let statement missing initializer");
    return false;
  }

  VIRType *type = nullptr;
  if (stmt.getType() != nullptr) {
    type = lowerType(*stmt.getType());
  }

  VIRValue *init = lowerExpr(*stmt.getInitializer());
  if (init == nullptr) {
    diagnoseError(stmt, "failed to lower let initializer");
    return false;
  }

  if (type == nullptr) {
    type = init->getType();
  }

  VIRValue *local = Builder_.createValue(VIRValueKind::Local, type, stmt.getName());
  if (local == nullptr) {
    diagnoseError(stmt, "failed to create VIR local for let statement");
    return false;
  }

  mapDecl(reinterpret_cast<const ast::Decl *>(&stmt), local);
  return true;
}

bool LowerToVIR::lowerVarStmt(ast::VarStmt &stmt) {
  VIRType *type = nullptr;
  if (stmt.getType() != nullptr) {
    type = lowerType(*stmt.getType());
  }

  VIRValue *init = nullptr;
  if (stmt.getInitializer() != nullptr) {
    init = lowerExpr(*stmt.getInitializer());
    if (init == nullptr) {
      diagnoseError(stmt, "failed to lower var initializer");
      return false;
    }
    if (type == nullptr) {
      type = init->getType();
    }
  }

  if (type == nullptr) {
    diagnoseError(stmt, "var statement missing type and initializer");
    return false;
  }

  VIRValue *local = Builder_.createValue(VIRValueKind::Local, type, stmt.getName());
  if (local == nullptr) {
    diagnoseError(stmt, "failed to create VIR local for var statement");
    return false;
  }

  mapDecl(reinterpret_cast<const ast::Decl *>(&stmt), local);
  return true;
}

//===----------------------------------------------------------------------===//
// Expression lowering
//===----------------------------------------------------------------------===//

VIRValue *LowerToVIR::lowerNameExpr(ast::NameExpr &expr) {
  if (VIRValue *mapped = lookupExpr(&expr)) {
    return mapped;
  }

  const sema::Symbol *symbol = Sema_.lookup(expr.getName());
  if (symbol != nullptr && symbol->getDecl() != nullptr) {
    if (VIRValue *mappedDecl = lookupDecl(symbol->getDecl())) {
      mapExpr(&expr, mappedDecl);
      return mappedDecl;
    }
  }

  diagnoseError(expr, "unable to resolve name during VIR lowering");
  return nullptr;
}

VIRValue *LowerToVIR::lowerLiteralExpr(ast::LiteralExpr &expr) {
  VIRType *type = nullptr;

  switch (expr.getLiteralKind()) {
  case ast::LiteralKind::Integer:
    type = Builder_.getI32Type();
    break;
  case ast::LiteralKind::Float:
    type = Builder_.getF64Type();
    break;
  case ast::LiteralKind::Boolean:
    type = Builder_.getBoolType();
    break;
  case ast::LiteralKind::String:
    type = Builder_.getStrType();
    break;
  default:
    diagnoseError(expr, "unsupported literal kind in VIR lowering");
    return nullptr;
  }

  VIRValue *value = nullptr;
  switch (expr.getLiteralKind()) {
  case ast::LiteralKind::Integer:
    value = Builder_.getConstInt(type, expr.getLiteralText());
    break;
  case ast::LiteralKind::Float:
    value = Builder_.getConstFloat(type, expr.getLiteralText());
    break;
  case ast::LiteralKind::Boolean:
    value = Builder_.getConstBool(expr.getLiteralText() == "true");
    break;
  case ast::LiteralKind::String:
    value = Builder_.getConstString(expr.getLiteralText());
    break;
  default:
    break;
  }

  if (value != nullptr) {
    mapExpr(&expr, value);
  }
  return value;
}

VIRValue *LowerToVIR::lowerUnaryExpr(ast::UnaryExpr &expr) {
  VIRValue *operand = expr.getOperand() != nullptr ? lowerExpr(*expr.getOperand()) : nullptr;
  if (operand == nullptr) {
    diagnoseError(expr, "failed to lower unary operand");
    return nullptr;
  }

  VIRInstKind kind = VIRInstKind::Invalid;
  switch (expr.getOperator()) {
  case ast::UnaryOperatorKind::Plus:
    mapExpr(&expr, operand);
    return operand;
  case ast::UnaryOperatorKind::Minus:
    kind = VIRInstKind::Neg;
    break;
  case ast::UnaryOperatorKind::LogicalNot:
    kind = VIRInstKind::Not;
    break;
  case ast::UnaryOperatorKind::AddressOf:
    return materializeAddressOf(operand);
  case ast::UnaryOperatorKind::Dereference:
    return materializeLoad(operand, "deref");
  default:
    diagnoseError(expr, "unsupported unary operator in VIR lowering");
    return nullptr;
  }

  VIRInst *inst = Builder_.createUnaryInst(kind, operand->getType(), operand, "tmp.unary");
  if (inst == nullptr) {
    diagnoseError(expr, "failed to create unary VIR instruction");
    return nullptr;
  }

  VIRValue *result = createTemporaryValue(inst->getResultType(), inst->getResultName());
  if (result != nullptr) {
    result->setDefiningInst(inst);
    mapExpr(&expr, result);
  }
  return result;
}

VIRValue *LowerToVIR::lowerBinaryExpr(ast::BinaryExpr &expr) {
  VIRValue *lhs = expr.getLHS() != nullptr ? lowerExpr(*expr.getLHS()) : nullptr;
  VIRValue *rhs = expr.getRHS() != nullptr ? lowerExpr(*expr.getRHS()) : nullptr;

  if (lhs == nullptr || rhs == nullptr) {
    diagnoseError(expr, "failed to lower binary operands");
    return nullptr;
  }

  VIRInstKind kind = VIRInstKind::Invalid;
  switch (expr.getOperator()) {
  case ast::BinaryOperatorKind::Add: kind = VIRInstKind::Add; break;
  case ast::BinaryOperatorKind::Sub: kind = VIRInstKind::Sub; break;
  case ast::BinaryOperatorKind::Mul: kind = VIRInstKind::Mul; break;
  case ast::BinaryOperatorKind::Div: kind = VIRInstKind::Div; break;
  case ast::BinaryOperatorKind::Mod: kind = VIRInstKind::Mod; break;
  case ast::BinaryOperatorKind::Equal: kind = VIRInstKind::ICmpEQ; break;
  case ast::BinaryOperatorKind::NotEqual: kind = VIRInstKind::ICmpNE; break;
  case ast::BinaryOperatorKind::Less: kind = VIRInstKind::ICmpLT; break;
  case ast::BinaryOperatorKind::LessEqual: kind = VIRInstKind::ICmpLE; break;
  case ast::BinaryOperatorKind::Greater: kind = VIRInstKind::ICmpGT; break;
  case ast::BinaryOperatorKind::GreaterEqual: kind = VIRInstKind::ICmpGE; break;
  case ast::BinaryOperatorKind::LogicalAnd: kind = VIRInstKind::And; break;
  case ast::BinaryOperatorKind::LogicalOr: kind = VIRInstKind::Or; break;
  default:
    diagnoseError(expr, "unsupported binary operator in VIR lowering");
    return nullptr;
  }

  VIRType *resultType =
      (kind == VIRInstKind::ICmpEQ || kind == VIRInstKind::ICmpNE ||
       kind == VIRInstKind::ICmpLT || kind == VIRInstKind::ICmpLE ||
       kind == VIRInstKind::ICmpGT || kind == VIRInstKind::ICmpGE ||
       kind == VIRInstKind::And || kind == VIRInstKind::Or)
          ? Builder_.getBoolType()
          : lhs->getType();

  VIRInst *inst =
      Builder_.createBinaryInst(kind, resultType, lhs, rhs, "tmp.bin");
  if (inst == nullptr) {
    diagnoseError(expr, "failed to create binary VIR instruction");
    return nullptr;
  }

  VIRValue *result = createTemporaryValue(resultType, inst->getResultName());
  if (result != nullptr) {
    result->setDefiningInst(inst);
    mapExpr(&expr, result);
  }
  return result;
}

VIRValue *LowerToVIR::lowerAssignExpr(ast::AssignExpr &expr) {
  VIRValue *target = expr.getLHS() != nullptr ? lowerExpr(*expr.getLHS()) : nullptr;
  VIRValue *value = expr.getValue() != nullptr ? lowerExpr(*expr.getValue()) : nullptr;

  if (target == nullptr || value == nullptr) {
    diagnoseError(expr, "failed to lower assignment operands");
    return nullptr;
  }

  VIRValue *stored = materializeStore(target, value);
  if (stored != nullptr) {
    mapExpr(&expr, value);
  }
  return value;
}

VIRValue *LowerToVIR::lowerCallExpr(ast::CallExpr &expr) {
  VIRValue *callee = expr.getCallee() != nullptr ? lowerExpr(*expr.getCallee()) : nullptr;
  if (callee == nullptr) {
    diagnoseError(expr, "failed to lower call callee");
    return nullptr;
  }

  std::vector<VIRValue *> args;
  args.reserve(expr.getArgumentCount());

  for (std::size_t i = 0; i < expr.getArgumentCount(); ++i) {
    ast::Expr *arg = expr.getArgument(i);
    if (arg == nullptr) {
      continue;
    }

    VIRValue *loweredArg = lowerExpr(*arg);
    if (loweredArg == nullptr) {
      diagnoseError(expr, "failed to lower call argument");
      return nullptr;
    }
    args.push_back(loweredArg);
  }

  VIRType *resultType = Builder_.getVoidType();
  VIRInst *inst = Builder_.createCallInst(resultType, callee, args, "tmp.call");
  if (inst == nullptr) {
    diagnoseError(expr, "failed to create call instruction");
    return nullptr;
  }

  if (resultType->isVoidType()) {
    return Builder_.getUndef(resultType);
  }

  VIRValue *result = createTemporaryValue(resultType, inst->getResultName());
  if (result != nullptr) {
    result->setDefiningInst(inst);
    mapExpr(&expr, result);
  }
  return result;
}

VIRValue *LowerToVIR::lowerMemberExpr(ast::MemberExpr &expr) {
  VIRValue *base = expr.getBase() != nullptr ? lowerExpr(*expr.getBase()) : nullptr;
  if (base == nullptr) {
    diagnoseError(expr, "failed to lower member base expression");
    return nullptr;
  }

  mapExpr(&expr, base);
  return base;
}

VIRValue *LowerToVIR::lowerIndexExpr(ast::IndexExpr &expr) {
  VIRValue *base = expr.getBase() != nullptr ? lowerExpr(*expr.getBase()) : nullptr;
  VIRValue *index = expr.getIndex() != nullptr ? lowerExpr(*expr.getIndex()) : nullptr;

  if (base == nullptr || index == nullptr) {
    diagnoseError(expr, "failed to lower index expression");
    return nullptr;
  }

  VIRInst *inst =
      Builder_.createBinaryInst(VIRInstKind::GetElementPtr,
                                base->getType(),
                                base,
                                index,
                                "tmp.index");
  if (inst == nullptr) {
    diagnoseError(expr, "failed to create index instruction");
    return nullptr;
  }

  VIRValue *result = createTemporaryValue(base->getType(), inst->getResultName());
  if (result != nullptr) {
    result->setDefiningInst(inst);
    mapExpr(&expr, result);
  }
  return result;
}

VIRValue *LowerToVIR::lowerCastExpr(ast::CastExpr &expr) {
  VIRValue *value = expr.getValue() != nullptr ? lowerExpr(*expr.getValue()) : nullptr;
  if (value == nullptr) {
    diagnoseError(expr, "failed to lower cast source expression");
    return nullptr;
  }

  if (expr.getTargetType() == nullptr) {
    diagnoseError(expr, "cast expression missing target type");
    return nullptr;
  }

  VIRType *targetType = lowerType(*expr.getTargetType());
  if (targetType == nullptr) {
    diagnoseError(expr, "failed to lower cast target type");
    return nullptr;
  }

  VIRInst *inst =
      Builder_.createCastInst(VIRInstKind::BitCast, targetType, value, "tmp.cast");
  if (inst == nullptr) {
    diagnoseError(expr, "failed to create cast instruction");
    return nullptr;
  }

  VIRValue *result = createTemporaryValue(targetType, inst->getResultName());
  if (result != nullptr) {
    result->setDefiningInst(inst);
    mapExpr(&expr, result);
  }
  return result;
}

VIRValue *LowerToVIR::lowerStructInitExpr(ast::StructInitExpr &expr) {
  VIRType *type = nullptr;
  if (expr.getStructType() != nullptr) {
    type = lowerType(*expr.getStructType());
  }

  if (type == nullptr) {
    diagnoseError(expr, "failed to lower struct-init target type");
    return nullptr;
  }

  VIRValue *result = createTemporaryValue(type, "tmp.struct");
  if (result != nullptr) {
    mapExpr(&expr, result);
  }
  return result;
}

VIRValue *LowerToVIR::lowerArrayExpr(ast::ArrayExpr &expr) {
  VIRType *elementType = Builder_.getI32Type();
  if (expr.getElementCount() > 0) {
    ast::Expr *first = expr.getElement(0);
    if (first != nullptr) {
      VIRValue *firstValue = lowerExpr(*first);
      if (firstValue == nullptr) {
        diagnoseError(expr, "failed to lower first array element");
        return nullptr;
      }
      elementType = firstValue->getType();
    }
  }

  VIRType *arrayType =
      Builder_.createArrayType(elementType,
                               static_cast<std::uint64_t>(expr.getElementCount()));
  if (arrayType == nullptr) {
    diagnoseError(expr, "failed to create VIR array type");
    return nullptr;
  }

  VIRValue *result = createTemporaryValue(arrayType, "tmp.array");
  if (result != nullptr) {
    mapExpr(&expr, result);
  }
  return result;
}

VIRValue *LowerToVIR::lowerSizeofExpr(ast::SizeofExpr &expr) {
  if (expr.getTypeNode() == nullptr) {
    diagnoseError(expr, "sizeof expression missing type");
    return nullptr;
  }

  VIRType *type = lowerType(*expr.getTypeNode());
  if (type == nullptr) {
    diagnoseError(expr, "failed to lower sizeof type");
    return nullptr;
  }

  (void)type;
  VIRValue *value = Builder_.getConstInt(Builder_.getU64Type(), "8");
  if (value != nullptr) {
    mapExpr(&expr, value);
  }
  return value;
}

//===----------------------------------------------------------------------===//
// Type lowering
//===----------------------------------------------------------------------===//

VIRType *LowerToVIR::lowerBuiltinType(ast::BuiltinTypeNode &typeNode) {
  VIRType *type = getOrCreateBuiltinType(typeNode.getBuiltinKind());
  if (type != nullptr) {
    mapType(&typeNode, type);
  }
  return type;
}

VIRType *LowerToVIR::lowerNamedType(ast::NamedTypeNode &typeNode) {
  if (VIRType *cached = lookupType(&typeNode)) {
    return cached;
  }

  const sema::Symbol *symbol = Sema_.lookupType(typeNode.getName());
  if (symbol != nullptr && symbol->getDecl() != nullptr) {
    if (const ast::Decl *decl = symbol->getDecl()) {
      if (const auto *structDecl = dynamic_cast<const ast::StructDecl *>(decl)) {
        VIRType *type = Builder_.createStructType(structDecl->getName());
        mapType(&typeNode, type);
        return type;
      }
    }
  }

  VIRType *fallback = Builder_.createNamedType(VIRTypeKind::Struct, typeNode.getName());
  mapType(&typeNode, fallback);
  return fallback;
}

VIRType *LowerToVIR::lowerPointerType(ast::PointerTypeNode &typeNode) {
  if (typeNode.getPointeeType() == nullptr) {
    diagnoseError(typeNode, "pointer type missing pointee");
    return nullptr;
  }

  VIRType *pointee = lowerType(*typeNode.getPointeeType());
  if (pointee == nullptr) {
    return nullptr;
  }

  VIRType *type = Builder_.createPointerType(pointee);
  mapType(&typeNode, type);
  return type;
}

VIRType *LowerToVIR::lowerArrayType(ast::ArrayTypeNode &typeNode) {
  if (typeNode.getElementType() == nullptr) {
    diagnoseError(typeNode, "array type missing element type");
    return nullptr;
  }

  VIRType *elementType = lowerType(*typeNode.getElementType());
  if (elementType == nullptr) {
    return nullptr;
  }

  VIRType *type =
      Builder_.createArrayType(elementType, typeNode.getElementCount());
  mapType(&typeNode, type);
  return type;
}

VIRType *LowerToVIR::lowerFunctionType(ast::FunctionTypeNode &typeNode) {
  VIRFunctionSignature signature;

  for (std::size_t i = 0; i < typeNode.getParamTypeCount(); ++i) {
    ast::TypeNode *param = typeNode.getParamType(i);
    if (param == nullptr) {
      continue;
    }

    VIRType *paramType = lowerType(*param);
    if (paramType == nullptr) {
      return nullptr;
    }
    signature.addParamType(paramType);
  }

  if (typeNode.getReturnType() != nullptr) {
    VIRType *returnType = lowerType(*typeNode.getReturnType());
    if (returnType == nullptr) {
      return nullptr;
    }
    signature.setReturnType(returnType);
  } else {
    signature.setReturnType(Builder_.getVoidType());
  }

  VIRType *type = Builder_.createFunctionType(signature);
  mapType(&typeNode, type);
  return type;
}

//===----------------------------------------------------------------------===//
// Mapping helpers
//===----------------------------------------------------------------------===//

void LowerToVIR::mapDecl(const ast::Decl *decl, VIRValue *value) noexcept {
  if (decl != nullptr && value != nullptr) {
    DeclValueMap_[decl] = value;
  }
}

VIRValue *LowerToVIR::lookupDecl(const ast::Decl *decl) noexcept {
  if (decl == nullptr) {
    return nullptr;
  }

  auto it = DeclValueMap_.find(decl);
  if (it == DeclValueMap_.end()) {
    return nullptr;
  }
  return it->second;
}

const VIRValue *LowerToVIR::lookupDecl(const ast::Decl *decl) const noexcept {
  if (decl == nullptr) {
    return nullptr;
  }

  auto it = DeclValueMap_.find(decl);
  if (it == DeclValueMap_.end()) {
    return nullptr;
  }
  return it->second;
}

void LowerToVIR::mapExpr(const ast::Expr *expr, VIRValue *value) noexcept {
  if (expr != nullptr && value != nullptr) {
    ExprValueMap_[expr] = value;
  }
}

VIRValue *LowerToVIR::lookupExpr(const ast::Expr *expr) noexcept {
  if (expr == nullptr) {
    return nullptr;
  }

  auto it = ExprValueMap_.find(expr);
  if (it == ExprValueMap_.end()) {
    return nullptr;
  }
  return it->second;
}

const VIRValue *LowerToVIR::lookupExpr(const ast::Expr *expr) const noexcept {
  if (expr == nullptr) {
    return nullptr;
  }

  auto it = ExprValueMap_.find(expr);
  if (it == ExprValueMap_.end()) {
    return nullptr;
  }
  return it->second;
}

void LowerToVIR::mapType(const ast::TypeNode *typeNode, VIRType *type) noexcept {
  if (typeNode != nullptr && type != nullptr) {
    TypeMap_[typeNode] = type;
  }
}

VIRType *LowerToVIR::lookupType(const ast::TypeNode *typeNode) noexcept {
  if (typeNode == nullptr) {
    return nullptr;
  }

  auto it = TypeMap_.find(typeNode);
  if (it == TypeMap_.end()) {
    return nullptr;
  }
  return it->second;
}

const VIRType *LowerToVIR::lookupType(const ast::TypeNode *typeNode) const noexcept {
  if (typeNode == nullptr) {
    return nullptr;
  }

  auto it = TypeMap_.find(typeNode);
  if (it == TypeMap_.end()) {
    return nullptr;
  }
  return it->second;
}

void LowerToVIR::clearMaps() noexcept {
  DeclValueMap_.clear();
  ExprValueMap_.clear();
  TypeMap_.clear();
  Builder_.clearOwnedObjects();
}

//===----------------------------------------------------------------------===//
// Diagnostics helpers
//===----------------------------------------------------------------------===//

void LowerToVIR::diagnoseError(const ast::ASTNode &node, const char *message) {
  (void)node;
  HadError_ = true;
  if (message != nullptr) {
    Diagnostics_.reportError(message);
  } else {
    Diagnostics_.reportError("VIR lowering error");
  }
}

void LowerToVIR::diagnoseError(const char *message) {
  HadError_ = true;
  if (message != nullptr) {
    Diagnostics_.reportError(message);
  } else {
    Diagnostics_.reportError("VIR lowering error");
  }
}

//===----------------------------------------------------------------------===//
// Internal lowering dispatch
//===----------------------------------------------------------------------===//

bool LowerToVIR::lowerModuleImpl(ast::Module &module) {
  if (module.getModuleDecl() != nullptr) {
    if (!lowerModuleDecl(*module.getModuleDecl())) {
      return false;
    }
  }

  for (std::size_t i = 0; i < module.getImportCount(); ++i) {
    ast::ImportDecl *importDecl = module.getImport(i);
    if (importDecl != nullptr && !lowerImportDecl(*importDecl)) {
      return false;
    }
  }

  for (std::size_t i = 0; i < module.getDeclCount(); ++i) {
    ast::Decl *decl = module.getDecl(i);
    if (decl == nullptr) {
      continue;
    }

    if (!lowerDecl(*decl)) {
      return false;
    }
  }

  return true;
}

bool LowerToVIR::lowerDeclImpl(ast::Decl &decl) {
  switch (decl.getKind()) {
  case ast::DeclKind::ModuleDecl:
    return lowerModuleDecl(static_cast<ast::ModuleDecl &>(decl));
  case ast::DeclKind::ImportDecl:
    return lowerImportDecl(static_cast<ast::ImportDecl &>(decl));
  case ast::DeclKind::TypeAliasDecl:
    return lowerTypeAliasDecl(static_cast<ast::TypeAliasDecl &>(decl));
  case ast::DeclKind::ConstDecl:
    return lowerConstDecl(static_cast<ast::ConstDecl &>(decl));
  case ast::DeclKind::FuncDecl:
    return lowerFuncDecl(static_cast<ast::FuncDecl &>(decl));
  case ast::DeclKind::StructDecl:
    return lowerStructDecl(static_cast<ast::StructDecl &>(decl));
  case ast::DeclKind::EnumDecl:
    return lowerEnumDecl(static_cast<ast::EnumDecl &>(decl));
  case ast::DeclKind::FieldDecl:
    return lowerFieldDecl(static_cast<ast::FieldDecl &>(decl));
  case ast::DeclKind::ParamDecl:
    return lowerParamDecl(static_cast<ast::ParamDecl &>(decl));
  default:
    diagnoseError(decl, "unsupported declaration kind in VIR lowering");
    return false;
  }
}

bool LowerToVIR::lowerStmtImpl(ast::Stmt &stmt) {
  switch (stmt.getKind()) {
  case ast::StmtKind::BlockStmt:
    return lowerBlockStmt(static_cast<ast::BlockStmt &>(stmt));
  case ast::StmtKind::IfStmt:
    return lowerIfStmt(static_cast<ast::IfStmt &>(stmt));
  case ast::StmtKind::WhileStmt:
    return lowerWhileStmt(static_cast<ast::WhileStmt &>(stmt));
  case ast::StmtKind::ForStmt:
    return lowerForStmt(static_cast<ast::ForStmt &>(stmt));
  case ast::StmtKind::ReturnStmt:
    return lowerReturnStmt(static_cast<ast::ReturnStmt &>(stmt));
  case ast::StmtKind::BreakStmt:
    return lowerBreakStmt(static_cast<ast::BreakStmt &>(stmt));
  case ast::StmtKind::ContinueStmt:
    return lowerContinueStmt(static_cast<ast::ContinueStmt &>(stmt));
  case ast::StmtKind::ExprStmt:
    return lowerExprStmt(static_cast<ast::ExprStmt &>(stmt));
  case ast::StmtKind::LetStmt:
    return lowerLetStmt(static_cast<ast::LetStmt &>(stmt));
  case ast::StmtKind::VarStmt:
    return lowerVarStmt(static_cast<ast::VarStmt &>(stmt));
  default:
    diagnoseError(stmt, "unsupported statement kind in VIR lowering");
    return false;
  }
}

VIRValue *LowerToVIR::lowerExprImpl(ast::Expr &expr) {
  if (VIRValue *cached = lookupExpr(&expr)) {
    return cached;
  }

  switch (expr.getKind()) {
  case ast::ExprKind::NameExpr:
    return lowerNameExpr(static_cast<ast::NameExpr &>(expr));
  case ast::ExprKind::LiteralExpr:
    return lowerLiteralExpr(static_cast<ast::LiteralExpr &>(expr));
  case ast::ExprKind::UnaryExpr:
    return lowerUnaryExpr(static_cast<ast::UnaryExpr &>(expr));
  case ast::ExprKind::BinaryExpr:
    return lowerBinaryExpr(static_cast<ast::BinaryExpr &>(expr));
  case ast::ExprKind::AssignExpr:
    return lowerAssignExpr(static_cast<ast::AssignExpr &>(expr));
  case ast::ExprKind::CallExpr:
    return lowerCallExpr(static_cast<ast::CallExpr &>(expr));
  case ast::ExprKind::MemberExpr:
    return lowerMemberExpr(static_cast<ast::MemberExpr &>(expr));
  case ast::ExprKind::IndexExpr:
    return lowerIndexExpr(static_cast<ast::IndexExpr &>(expr));
  case ast::ExprKind::CastExpr:
    return lowerCastExpr(static_cast<ast::CastExpr &>(expr));
  case ast::ExprKind::StructInitExpr:
    return lowerStructInitExpr(static_cast<ast::StructInitExpr &>(expr));
  case ast::ExprKind::ArrayExpr:
    return lowerArrayExpr(static_cast<ast::ArrayExpr &>(expr));
  case ast::ExprKind::SizeofExpr:
    return lowerSizeofExpr(static_cast<ast::SizeofExpr &>(expr));
  default:
    diagnoseError(expr, "unsupported expression kind in VIR lowering");
    return nullptr;
  }
}

VIRType *LowerToVIR::lowerTypeImpl(ast::TypeNode &typeNode) {
  if (VIRType *cached = lookupType(&typeNode)) {
    return cached;
  }

  switch (typeNode.getKind()) {
  case ast::TypeNodeKind::BuiltinType:
    return lowerBuiltinType(static_cast<ast::BuiltinTypeNode &>(typeNode));
  case ast::TypeNodeKind::NamedType:
    return lowerNamedType(static_cast<ast::NamedTypeNode &>(typeNode));
  case ast::TypeNodeKind::PointerType:
    return lowerPointerType(static_cast<ast::PointerTypeNode &>(typeNode));
  case ast::TypeNodeKind::ArrayType:
    return lowerArrayType(static_cast<ast::ArrayTypeNode &>(typeNode));
  case ast::TypeNodeKind::FunctionType:
    return lowerFunctionType(static_cast<ast::FunctionTypeNode &>(typeNode));
  default:
    diagnoseError(typeNode, "unsupported type node kind in VIR lowering");
    return nullptr;
  }
}

//===----------------------------------------------------------------------===//
// Materialization helpers
//===----------------------------------------------------------------------===//

VIRType *LowerToVIR::getOrCreateBuiltinType(ast::BuiltinTypeKind kind) {
  switch (kind) {
  case ast::BuiltinTypeKind::Void: return Builder_.getVoidType();
  case ast::BuiltinTypeKind::Bool: return Builder_.getBoolType();
  case ast::BuiltinTypeKind::I8:   return Builder_.getI8Type();
  case ast::BuiltinTypeKind::I16:  return Builder_.getI16Type();
  case ast::BuiltinTypeKind::I32:  return Builder_.getI32Type();
  case ast::BuiltinTypeKind::I64:  return Builder_.getI64Type();
  case ast::BuiltinTypeKind::U8:   return Builder_.getU8Type();
  case ast::BuiltinTypeKind::U16:  return Builder_.getU16Type();
  case ast::BuiltinTypeKind::U32:  return Builder_.getU32Type();
  case ast::BuiltinTypeKind::U64:  return Builder_.getU64Type();
  case ast::BuiltinTypeKind::F32:  return Builder_.getF32Type();
  case ast::BuiltinTypeKind::F64:  return Builder_.getF64Type();
  case ast::BuiltinTypeKind::Str:  return Builder_.getStrType();
  default:
    return nullptr;
  }
}

VIRValue *LowerToVIR::materializeAddressOf(VIRValue *value) {
  if (value == nullptr || value->getType() == nullptr) {
    return nullptr;
  }

  VIRType *ptrType = Builder_.createPointerType(value->getType());
  if (ptrType == nullptr) {
    return nullptr;
  }

  VIRInst *inst =
      Builder_.createUnaryInst(VIRInstKind::AddrOf, ptrType, value, "tmp.addrof");
  if (inst == nullptr) {
    return nullptr;
  }

  VIRValue *result = createTemporaryValue(ptrType, inst->getResultName());
  if (result != nullptr) {
    result->setDefiningInst(inst);
  }
  return result;
}

VIRValue *LowerToVIR::materializeLoad(VIRValue *address, basic::StringRef resultName) {
  if (address == nullptr || address->getType() == nullptr) {
    return nullptr;
  }

  VIRType *resultType = address->getType()->getPointeeType();
  if (resultType == nullptr) {
    resultType = address->getType();
  }

  VIRInst *inst = Builder_.createLoadInst(resultType, address, resultName);
  if (inst == nullptr) {
    return nullptr;
  }

  VIRValue *result = createTemporaryValue(resultType, inst->getResultName());
  if (result != nullptr) {
    result->setDefiningInst(inst);
  }
  return result;
}

VIRValue *LowerToVIR::materializeStore(VIRValue *address, VIRValue *value) {
  if (address == nullptr || value == nullptr) {
    return nullptr;
  }

  VIRInst *inst = Builder_.createStoreInst(address, value);
  if (inst == nullptr) {
    return nullptr;
  }

  VIRValue *result = Builder_.getUndef(Builder_.getVoidType());
  if (result != nullptr) {
    result->setDefiningInst(inst);
  }
  return result;
}

VIRBasicBlock *LowerToVIR::createBlockInCurrentFunction(basic::StringRef name) {
  if (CurrentFunction_ == nullptr) {
    return nullptr;
  }
  return Builder_.createBlock(CurrentFunction_, name);
}

VIRValue *LowerToVIR::createTemporaryValue(VIRType *type, basic::StringRef name) {
  if (type == nullptr) {
    return nullptr;
  }

  VIRValue *value = Builder_.createValue(VIRValueKind::Temporary, type, name);
  return value;
}

} // namespace vir
} // namespace veyra