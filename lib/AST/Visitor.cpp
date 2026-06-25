//===--- Visitor.cpp - Veyra AST Visitor Interfaces -----------------------===//
//
// This source file is part of the SalesAutoMate(TM) Veyra project
//
// Copyright (C) 2025-2026 SalesAutoMate(TM) / Rajdeep Chatterjee
// Authors: Rajdeep Chatterjee, ChatGPT
//
//===----------------------------------------------------------------------===//
//
// Implementation unit for AST visitor support in the Veyra compiler
// toolchain. This file provides stable dispatch and default recursive
// traversal over the Veyra AST hierarchy used by diagnostics, semantic
// analysis, AST dumping, constant evaluation, and later VIR lowering.
//
//===----------------------------------------------------------------------===//

#include "veyra/AST/Visitor.h"

namespace veyra {
namespace ast {

//===----------------------------------------------------------------------===//
// ASTVisitor
//===----------------------------------------------------------------------===//

void ASTVisitor::visitModule(Module &module) {
  (void)module;
}

void ASTVisitor::visitASTContext(ASTContext &context) {
  (void)context;
}

void ASTVisitor::visitNode(ASTNode &node) {
  switch (node.getCategory()) {
    case ASTNodeCategory::Decl:
      visitDecl(static_cast<Decl &>(node));
      return;
    case ASTNodeCategory::Stmt:
      visitStmt(static_cast<Stmt &>(node));
      return;
    case ASTNodeCategory::Expr:
      visitExpr(static_cast<Expr &>(node));
      return;
    case ASTNodeCategory::Type:
      visitTypeNode(static_cast<TypeNode &>(node));
      return;
    case ASTNodeCategory::Invalid:
    default:
      return;
  }
}

void ASTVisitor::visitDecl(Decl &decl) {
  switch (decl.getKind()) {
    case ASTNodeKind::ModuleDecl:
      visitModuleDecl(static_cast<ModuleDecl &>(decl));
      return;
    case ASTNodeKind::ImportDecl:
      visitImportDecl(static_cast<ImportDecl &>(decl));
      return;
    case ASTNodeKind::TypeAliasDecl:
      visitTypeAliasDecl(static_cast<TypeAliasDecl &>(decl));
      return;
    case ASTNodeKind::ConstDecl:
      visitConstDecl(static_cast<ConstDecl &>(decl));
      return;
    case ASTNodeKind::FuncDecl:
      visitFuncDecl(static_cast<FuncDecl &>(decl));
      return;
    case ASTNodeKind::StructDecl:
      visitStructDecl(static_cast<StructDecl &>(decl));
      return;
    case ASTNodeKind::EnumDecl:
      visitEnumDecl(static_cast<EnumDecl &>(decl));
      return;
    case ASTNodeKind::FieldDecl:
      visitFieldDecl(static_cast<FieldDecl &>(decl));
      return;
    case ASTNodeKind::ParamDecl:
      visitParamDecl(static_cast<ParamDecl &>(decl));
      return;
    default:
      return;
  }
}

void ASTVisitor::visitStmt(Stmt &stmt) {
  switch (stmt.getKind()) {
    case ASTNodeKind::BlockStmt:
      visitBlockStmt(static_cast<BlockStmt &>(stmt));
      return;
    case ASTNodeKind::IfStmt:
      visitIfStmt(static_cast<IfStmt &>(stmt));
      return;
    case ASTNodeKind::WhileStmt:
      visitWhileStmt(static_cast<WhileStmt &>(stmt));
      return;
    case ASTNodeKind::ForStmt:
      visitForStmt(static_cast<ForStmt &>(stmt));
      return;
    case ASTNodeKind::ReturnStmt:
      visitReturnStmt(static_cast<ReturnStmt &>(stmt));
      return;
    case ASTNodeKind::BreakStmt:
      visitBreakStmt(static_cast<BreakStmt &>(stmt));
      return;
    case ASTNodeKind::ContinueStmt:
      visitContinueStmt(static_cast<ContinueStmt &>(stmt));
      return;
    case ASTNodeKind::ExprStmt:
      visitExprStmt(static_cast<ExprStmt &>(stmt));
      return;
    case ASTNodeKind::LetStmt:
      visitLetStmt(static_cast<LetStmt &>(stmt));
      return;
    case ASTNodeKind::VarStmt:
      visitVarStmt(static_cast<VarStmt &>(stmt));
      return;
    default:
      return;
  }
}

void ASTVisitor::visitExpr(Expr &expr) {
  switch (expr.getKind()) {
    case ASTNodeKind::NameExpr:
      visitNameExpr(static_cast<NameExpr &>(expr));
      return;
    case ASTNodeKind::LiteralExpr:
      visitLiteralExpr(static_cast<LiteralExpr &>(expr));
      return;
    case ASTNodeKind::UnaryExpr:
      visitUnaryExpr(static_cast<UnaryExpr &>(expr));
      return;
    case ASTNodeKind::BinaryExpr:
      visitBinaryExpr(static_cast<BinaryExpr &>(expr));
      return;
    case ASTNodeKind::AssignExpr:
      visitAssignExpr(static_cast<AssignExpr &>(expr));
      return;
    case ASTNodeKind::CallExpr:
      visitCallExpr(static_cast<CallExpr &>(expr));
      return;
    case ASTNodeKind::MemberExpr:
      visitMemberExpr(static_cast<MemberExpr &>(expr));
      return;
    case ASTNodeKind::IndexExpr:
      visitIndexExpr(static_cast<IndexExpr &>(expr));
      return;
    case ASTNodeKind::CastExpr:
      visitCastExpr(static_cast<CastExpr &>(expr));
      return;
    case ASTNodeKind::StructInitExpr:
      visitStructInitExpr(static_cast<StructInitExpr &>(expr));
      return;
    case ASTNodeKind::ArrayExpr:
      visitArrayExpr(static_cast<ArrayExpr &>(expr));
      return;
    case ASTNodeKind::SizeofExpr:
      visitSizeofExpr(static_cast<SizeofExpr &>(expr));
      return;
    default:
      return;
  }
}

void ASTVisitor::visitTypeNode(TypeNode &typeNode) {
  switch (typeNode.getKind()) {
    case ASTNodeKind::BuiltinType:
      visitBuiltinTypeNode(static_cast<BuiltinTypeNode &>(typeNode));
      return;
    case ASTNodeKind::NamedType:
      visitNamedTypeNode(static_cast<NamedTypeNode &>(typeNode));
      return;
    case ASTNodeKind::PointerType:
      visitPointerTypeNode(static_cast<PointerTypeNode &>(typeNode));
      return;
    case ASTNodeKind::ArrayType:
      visitArrayTypeNode(static_cast<ArrayTypeNode &>(typeNode));
      return;
    case ASTNodeKind::FunctionType:
      visitFunctionTypeNode(static_cast<FunctionTypeNode &>(typeNode));
      return;
    default:
      return;
  }
}

void ASTVisitor::visitNamedDecl(NamedDecl &decl) {
  (void)decl;
}

void ASTVisitor::visitModuleDecl(ModuleDecl &decl) {
  (void)decl;
}

void ASTVisitor::visitImportDecl(ImportDecl &decl) {
  (void)decl;
}

void ASTVisitor::visitTypeAliasDecl(TypeAliasDecl &decl) {
  visitNamedDecl(decl);
}

void ASTVisitor::visitConstDecl(ConstDecl &decl) {
  visitNamedDecl(decl);
}

void ASTVisitor::visitFieldDecl(FieldDecl &decl) {
  visitNamedDecl(decl);
}

void ASTVisitor::visitParamDecl(ParamDecl &decl) {
  visitNamedDecl(decl);
}

void ASTVisitor::visitFuncDecl(FuncDecl &decl) {
  visitNamedDecl(decl);
}

void ASTVisitor::visitStructDecl(StructDecl &decl) {
  visitNamedDecl(decl);
}

void ASTVisitor::visitEnumDecl(EnumDecl &decl) {
  visitNamedDecl(decl);
}

void ASTVisitor::visitBlockStmt(BlockStmt &stmt) {
  (void)stmt;
}

void ASTVisitor::visitIfStmt(IfStmt &stmt) {
  (void)stmt;
}

void ASTVisitor::visitWhileStmt(WhileStmt &stmt) {
  (void)stmt;
}

void ASTVisitor::visitForStmt(ForStmt &stmt) {
  (void)stmt;
}

void ASTVisitor::visitReturnStmt(ReturnStmt &stmt) {
  (void)stmt;
}

void ASTVisitor::visitBreakStmt(BreakStmt &stmt) {
  (void)stmt;
}

void ASTVisitor::visitContinueStmt(ContinueStmt &stmt) {
  (void)stmt;
}

void ASTVisitor::visitExprStmt(ExprStmt &stmt) {
  (void)stmt;
}

void ASTVisitor::visitLetStmt(LetStmt &stmt) {
  (void)stmt;
}

void ASTVisitor::visitVarStmt(VarStmt &stmt) {
  (void)stmt;
}

void ASTVisitor::visitNameExpr(NameExpr &expr) {
  (void)expr;
}

void ASTVisitor::visitLiteralExpr(LiteralExpr &expr) {
  (void)expr;
}

void ASTVisitor::visitUnaryExpr(UnaryExpr &expr) {
  (void)expr;
}

void ASTVisitor::visitBinaryExpr(BinaryExpr &expr) {
  (void)expr;
}

void ASTVisitor::visitAssignExpr(AssignExpr &expr) {
  (void)expr;
}

void ASTVisitor::visitCallExpr(CallExpr &expr) {
  (void)expr;
}

void ASTVisitor::visitMemberExpr(MemberExpr &expr) {
  (void)expr;
}

void ASTVisitor::visitIndexExpr(IndexExpr &expr) {
  (void)expr;
}

void ASTVisitor::visitCastExpr(CastExpr &expr) {
  (void)expr;
}

void ASTVisitor::visitStructInitExpr(StructInitExpr &expr) {
  (void)expr;
}

void ASTVisitor::visitArrayExpr(ArrayExpr &expr) {
  (void)expr;
}

void ASTVisitor::visitSizeofExpr(SizeofExpr &expr) {
  (void)expr;
}

void ASTVisitor::visitBuiltinTypeNode(BuiltinTypeNode &typeNode) {
  (void)typeNode;
}

void ASTVisitor::visitNamedTypeNode(NamedTypeNode &typeNode) {
  (void)typeNode;
}

void ASTVisitor::visitPointerTypeNode(PointerTypeNode &typeNode) {
  (void)typeNode;
}

void ASTVisitor::visitArrayTypeNode(ArrayTypeNode &typeNode) {
  (void)typeNode;
}

void ASTVisitor::visitFunctionTypeNode(FunctionTypeNode &typeNode) {
  (void)typeNode;
}

void ASTVisitor::visitAttribute(Attribute &attribute) {
  (void)attribute;
}

void ASTVisitor::visitAttributeList(AttributeList &attributes) {
  (void)attributes;
}

void ASTVisitor::visitAttributeArgument(AttributeArgument &argument) {
  (void)argument;
}

//===----------------------------------------------------------------------===//
// RecursiveASTVisitor
//===----------------------------------------------------------------------===//

void RecursiveASTVisitor::visitModule(Module &module) {
  if (module.getModuleDecl() != nullptr) {
    visitModuleDecl(*module.getModuleDecl());
  }

  for (auto &importDecl : module.getImports()) {
    if (importDecl) {
      visitImportDecl(*importDecl);
    }
  }

  for (auto &decl : module.getTopLevelDecls()) {
    if (decl) {
      visitDecl(*decl);
    }
  }
}

void RecursiveASTVisitor::visitASTContext(ASTContext &context) {
  for (auto &module : context.getModules()) {
    if (module) {
      visitModule(*module);
    }
  }
}

void RecursiveASTVisitor::visitNode(ASTNode &node) {
  ASTVisitor::visitNode(node);
}

void RecursiveASTVisitor::visitDecl(Decl &decl) {
  ASTVisitor::visitDecl(decl);
}

void RecursiveASTVisitor::visitStmt(Stmt &stmt) {
  ASTVisitor::visitStmt(stmt);
}

void RecursiveASTVisitor::visitExpr(Expr &expr) {
  ASTVisitor::visitExpr(expr);
}

void RecursiveASTVisitor::visitTypeNode(TypeNode &typeNode) {
  ASTVisitor::visitTypeNode(typeNode);
}

void RecursiveASTVisitor::visitNamedDecl(NamedDecl &decl) {
  ASTVisitor::visitNamedDecl(decl);
}

void RecursiveASTVisitor::visitModuleDecl(ModuleDecl &decl) {
  ASTVisitor::visitModuleDecl(decl);
}

void RecursiveASTVisitor::visitImportDecl(ImportDecl &decl) {
  ASTVisitor::visitImportDecl(decl);
}

void RecursiveASTVisitor::visitTypeAliasDecl(TypeAliasDecl &decl) {
  ASTVisitor::visitTypeAliasDecl(decl);

  if (decl.getAliasedType() != nullptr) {
    visitTypeNode(*decl.getAliasedType());
  }
}

void RecursiveASTVisitor::visitConstDecl(ConstDecl &decl) {
  ASTVisitor::visitConstDecl(decl);

  if (decl.getType() != nullptr) {
    visitTypeNode(*decl.getType());
  }

  if (decl.getInitializer() != nullptr) {
    visitExpr(*decl.getInitializer());
  }
}

void RecursiveASTVisitor::visitFieldDecl(FieldDecl &decl) {
  ASTVisitor::visitFieldDecl(decl);

  if (decl.getType() != nullptr) {
    visitTypeNode(*decl.getType());
  }
}

void RecursiveASTVisitor::visitParamDecl(ParamDecl &decl) {
  ASTVisitor::visitParamDecl(decl);

  if (decl.getType() != nullptr) {
    visitTypeNode(*decl.getType());
  }
}

void RecursiveASTVisitor::visitFuncDecl(FuncDecl &decl) {
  ASTVisitor::visitFuncDecl(decl);

  for (auto &param : decl.getParams()) {
    if (param) {
      visitParamDecl(*param);
    }
  }

  if (decl.getReturnType() != nullptr) {
    visitTypeNode(*decl.getReturnType());
  }

  if (decl.getBody() != nullptr) {
    visitStmt(*decl.getBody());
  }
}

void RecursiveASTVisitor::visitStructDecl(StructDecl &decl) {
  ASTVisitor::visitStructDecl(decl);

  for (auto &field : decl.getFields()) {
    if (field) {
      visitFieldDecl(*field);
    }
  }
}

void RecursiveASTVisitor::visitEnumDecl(EnumDecl &decl) {
  ASTVisitor::visitEnumDecl(decl);

  for (auto &variant : decl.getVariants()) {
    for (auto &payloadType : variant.PayloadTypes) {
      if (payloadType) {
        visitTypeNode(*payloadType);
      }
    }
  }
}

void RecursiveASTVisitor::visitBlockStmt(BlockStmt &stmt) {
  ASTVisitor::visitBlockStmt(stmt);

  for (auto &childStmt : stmt.getStatements()) {
    if (childStmt) {
      visitStmt(*childStmt);
    }
  }
}

void RecursiveASTVisitor::visitIfStmt(IfStmt &stmt) {
  ASTVisitor::visitIfStmt(stmt);

  if (stmt.getCondition() != nullptr) {
    visitExpr(*stmt.getCondition());
  }

  if (stmt.getThenBranch() != nullptr) {
    visitStmt(*stmt.getThenBranch());
  }

  if (stmt.getElseBranch() != nullptr) {
    visitStmt(*stmt.getElseBranch());
  }
}

void RecursiveASTVisitor::visitWhileStmt(WhileStmt &stmt) {
  ASTVisitor::visitWhileStmt(stmt);

  if (stmt.getCondition() != nullptr) {
    visitExpr(*stmt.getCondition());
  }

  if (stmt.getBody() != nullptr) {
    visitStmt(*stmt.getBody());
  }
}

void RecursiveASTVisitor::visitForStmt(ForStmt &stmt) {
  ASTVisitor::visitForStmt(stmt);

  if (stmt.getIterableExpr() != nullptr) {
    visitExpr(*stmt.getIterableExpr());
  }

  if (stmt.getBody() != nullptr) {
    visitStmt(*stmt.getBody());
  }
}

void RecursiveASTVisitor::visitReturnStmt(ReturnStmt &stmt) {
  ASTVisitor::visitReturnStmt(stmt);

  if (stmt.getValue() != nullptr) {
    visitExpr(*stmt.getValue());
  }
}

void RecursiveASTVisitor::visitBreakStmt(BreakStmt &stmt) {
  ASTVisitor::visitBreakStmt(stmt);
}

void RecursiveASTVisitor::visitContinueStmt(ContinueStmt &stmt) {
  ASTVisitor::visitContinueStmt(stmt);
}

void RecursiveASTVisitor::visitExprStmt(ExprStmt &stmt) {
  ASTVisitor::visitExprStmt(stmt);

  if (stmt.getExpr() != nullptr) {
    visitExpr(*stmt.getExpr());
  }
}

void RecursiveASTVisitor::visitLetStmt(LetStmt &stmt) {
  ASTVisitor::visitLetStmt(stmt);

  if (stmt.getType() != nullptr) {
    visitTypeNode(*stmt.getType());
  }

  if (stmt.getInitializer() != nullptr) {
    visitExpr(*stmt.getInitializer());
  }
}

void RecursiveASTVisitor::visitVarStmt(VarStmt &stmt) {
  ASTVisitor::visitVarStmt(stmt);

  if (stmt.getType() != nullptr) {
    visitTypeNode(*stmt.getType());
  }

  if (stmt.getInitializer() != nullptr) {
    visitExpr(*stmt.getInitializer());
  }
}

void RecursiveASTVisitor::visitNameExpr(NameExpr &expr) {
  ASTVisitor::visitNameExpr(expr);
}

void RecursiveASTVisitor::visitLiteralExpr(LiteralExpr &expr) {
  ASTVisitor::visitLiteralExpr(expr);
}

void RecursiveASTVisitor::visitUnaryExpr(UnaryExpr &expr) {
  ASTVisitor::visitUnaryExpr(expr);

  if (expr.getOperand() != nullptr) {
    visitExpr(*expr.getOperand());
  }
}

void RecursiveASTVisitor::visitBinaryExpr(BinaryExpr &expr) {
  ASTVisitor::visitBinaryExpr(expr);

  if (expr.getLHS() != nullptr) {
    visitExpr(*expr.getLHS());
  }

  if (expr.getRHS() != nullptr) {
    visitExpr(*expr.getRHS());
  }
}

void RecursiveASTVisitor::visitAssignExpr(AssignExpr &expr) {
  ASTVisitor::visitAssignExpr(expr);

  if (expr.getLHS() != nullptr) {
    visitExpr(*expr.getLHS());
  }

  if (expr.getRHS() != nullptr) {
    visitExpr(*expr.getRHS());
  }
}

void RecursiveASTVisitor::visitCallExpr(CallExpr &expr) {
  ASTVisitor::visitCallExpr(expr);

  if (expr.getCallee() != nullptr) {
    visitExpr(*expr.getCallee());
  }

  for (auto &argument : expr.getArguments()) {
    if (argument) {
      visitExpr(*argument);
    }
  }
}

void RecursiveASTVisitor::visitMemberExpr(MemberExpr &expr) {
  ASTVisitor::visitMemberExpr(expr);

  if (expr.getBase() != nullptr) {
    visitExpr(*expr.getBase());
  }
}

void RecursiveASTVisitor::visitIndexExpr(IndexExpr &expr) {
  ASTVisitor::visitIndexExpr(expr);

  if (expr.getBase() != nullptr) {
    visitExpr(*expr.getBase());
  }

  if (expr.getIndex() != nullptr) {
    visitExpr(*expr.getIndex());
  }
}

void RecursiveASTVisitor::visitCastExpr(CastExpr &expr) {
  ASTVisitor::visitCastExpr(expr);

  if (expr.getValue() != nullptr) {
    visitExpr(*expr.getValue());
  }

  if (expr.getTargetType() != nullptr) {
    visitTypeNode(*expr.getTargetType());
  }
}

void RecursiveASTVisitor::visitStructInitExpr(StructInitExpr &expr) {
  ASTVisitor::visitStructInitExpr(expr);

  for (auto &fieldInit : expr.getFieldInits()) {
    if (fieldInit.Value) {
      visitExpr(*fieldInit.Value);
    }
  }
}

void RecursiveASTVisitor::visitArrayExpr(ArrayExpr &expr) {
  ASTVisitor::visitArrayExpr(expr);

  for (auto &element : expr.getElements()) {
    if (element) {
      visitExpr(*element);
    }
  }
}

void RecursiveASTVisitor::visitSizeofExpr(SizeofExpr &expr) {
  ASTVisitor::visitSizeofExpr(expr);

  if (expr.getQueriedType() != nullptr) {
    visitTypeNode(*expr.getQueriedType());
  }
}

void RecursiveASTVisitor::visitBuiltinTypeNode(BuiltinTypeNode &typeNode) {
  ASTVisitor::visitBuiltinTypeNode(typeNode);
}

void RecursiveASTVisitor::visitNamedTypeNode(NamedTypeNode &typeNode) {
  ASTVisitor::visitNamedTypeNode(typeNode);
}

void RecursiveASTVisitor::visitPointerTypeNode(PointerTypeNode &typeNode) {
  ASTVisitor::visitPointerTypeNode(typeNode);

  if (typeNode.getPointeeType() != nullptr) {
    visitTypeNode(*typeNode.getPointeeType());
  }
}

void RecursiveASTVisitor::visitArrayTypeNode(ArrayTypeNode &typeNode) {
  ASTVisitor::visitArrayTypeNode(typeNode);

  if (typeNode.getElementType() != nullptr) {
    visitTypeNode(*typeNode.getElementType());
  }
}

void RecursiveASTVisitor::visitFunctionTypeNode(FunctionTypeNode &typeNode) {
  ASTVisitor::visitFunctionTypeNode(typeNode);

  for (auto &paramType : typeNode.getParamTypes()) {
    if (paramType) {
      visitTypeNode(*paramType);
    }
  }

  if (typeNode.getReturnType() != nullptr) {
    visitTypeNode(*typeNode.getReturnType());
  }
}

void RecursiveASTVisitor::visitAttribute(Attribute &attribute) {
  ASTVisitor::visitAttribute(attribute);

  for (auto &argument : attribute.getArguments()) {
    visitAttributeArgument(argument);
  }
}

void RecursiveASTVisitor::visitAttributeList(AttributeList &attributes) {
  ASTVisitor::visitAttributeList(attributes);

  for (auto &attribute : attributes.getAttributes()) {
    visitAttribute(attribute);
  }
}

void RecursiveASTVisitor::visitAttributeArgument(AttributeArgument &argument) {
  ASTVisitor::visitAttributeArgument(argument);
}

} // namespace ast
} // namespace Veyra




