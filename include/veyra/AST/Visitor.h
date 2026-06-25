//===--- Visitor.h - Veyra AST Visitor Interfaces -------------------------===//
//
// This header file is part of the SalesAutoMate(TM) Veyra project
//
// Copyright (C) 2025-2026 SalesAutoMate(TM) / Rajdeep Chatterjee
// Authors: Rajdeep Chatterjee, ChatGPT
//
//===----------------------------------------------------------------------===//
//
// Public AST visitor declarations for the Veyra compiler toolchain. This
// subsystem defines stable traversal interfaces over the Veyra AST hierarchy
// used by parsing support utilities, semantic analysis, diagnostics, AST
// dumping, constant evaluation, and later VIR lowering.
//
//===----------------------------------------------------------------------===//

#ifndef VEYRA_AST_VISITOR_H
#define VEYRA_AST_VISITOR_H

#include "veyra/AST/ASTContext.h"
#include "veyra/AST/Attribute.h"
#include "veyra/AST/Decl.h"
#include "veyra/AST/Expr.h"
#include "veyra/AST/Module.h"
#include "veyra/AST/Stmt.h"
#include "veyra/AST/Type.h"

namespace veyra {
namespace ast {

class ASTVisitor {
public:
  virtual ~ASTVisitor() = default;

  //===--------------------------------------------------------------------===//
  // Top-level dispatch
  //===--------------------------------------------------------------------===//

  virtual void visitModule(Module &module);
  virtual void visitASTContext(ASTContext &context);
  virtual void visitNode(ASTNode &node);

  virtual void visitDecl(Decl &decl);
  virtual void visitStmt(Stmt &stmt);
  virtual void visitExpr(Expr &expr);
  virtual void visitTypeNode(TypeNode &typeNode);

  //===--------------------------------------------------------------------===//
  // Declaration nodes
  //===--------------------------------------------------------------------===//

  virtual void visitNamedDecl(NamedDecl &decl);

  virtual void visitModuleDecl(ModuleDecl &decl);
  virtual void visitImportDecl(ImportDecl &decl);
  virtual void visitTypeAliasDecl(TypeAliasDecl &decl);
  virtual void visitConstDecl(ConstDecl &decl);
  virtual void visitFieldDecl(FieldDecl &decl);
  virtual void visitParamDecl(ParamDecl &decl);
  virtual void visitFuncDecl(FuncDecl &decl);
  virtual void visitStructDecl(StructDecl &decl);
  virtual void visitEnumDecl(EnumDecl &decl);

  //===--------------------------------------------------------------------===//
  // Statement nodes
  //===--------------------------------------------------------------------===//

  virtual void visitBlockStmt(BlockStmt &stmt);
  virtual void visitIfStmt(IfStmt &stmt);
  virtual void visitWhileStmt(WhileStmt &stmt);
  virtual void visitForStmt(ForStmt &stmt);
  virtual void visitReturnStmt(ReturnStmt &stmt);
  virtual void visitBreakStmt(BreakStmt &stmt);
  virtual void visitContinueStmt(ContinueStmt &stmt);
  virtual void visitExprStmt(ExprStmt &stmt);
  virtual void visitLetStmt(LetStmt &stmt);
  virtual void visitVarStmt(VarStmt &stmt);

  //===--------------------------------------------------------------------===//
  // Expression nodes
  //===--------------------------------------------------------------------===//

  virtual void visitNameExpr(NameExpr &expr);
  virtual void visitLiteralExpr(LiteralExpr &expr);
  virtual void visitUnaryExpr(UnaryExpr &expr);
  virtual void visitBinaryExpr(BinaryExpr &expr);
  virtual void visitAssignExpr(AssignExpr &expr);
  virtual void visitCallExpr(CallExpr &expr);
  virtual void visitMemberExpr(MemberExpr &expr);
  virtual void visitIndexExpr(IndexExpr &expr);
  virtual void visitCastExpr(CastExpr &expr);
  virtual void visitStructInitExpr(StructInitExpr &expr);
  virtual void visitArrayExpr(ArrayExpr &expr);
  virtual void visitSizeofExpr(SizeofExpr &expr);

  //===--------------------------------------------------------------------===//
  // Type nodes
  //===--------------------------------------------------------------------===//

  virtual void visitBuiltinTypeNode(BuiltinTypeNode &typeNode);
  virtual void visitNamedTypeNode(NamedTypeNode &typeNode);
  virtual void visitPointerTypeNode(PointerTypeNode &typeNode);
  virtual void visitArrayTypeNode(ArrayTypeNode &typeNode);
  virtual void visitFunctionTypeNode(FunctionTypeNode &typeNode);

  //===--------------------------------------------------------------------===//
  // Attribute nodes
  //===--------------------------------------------------------------------===//

  virtual void visitAttribute(Attribute &attribute);
  virtual void visitAttributeList(AttributeList &attributes);
  virtual void visitAttributeArgument(AttributeArgument &argument);

protected:
  ASTVisitor() = default;
};

//===----------------------------------------------------------------------===//
// Recursive AST visitor
//===----------------------------------------------------------------------===//

class RecursiveASTVisitor : public ASTVisitor {
public:
  ~RecursiveASTVisitor() override = default;

  void visitModule(Module &module) override;
  void visitASTContext(ASTContext &context) override;
  void visitNode(ASTNode &node) override;

  void visitDecl(Decl &decl) override;
  void visitStmt(Stmt &stmt) override;
  void visitExpr(Expr &expr) override;
  void visitTypeNode(TypeNode &typeNode) override;

  void visitNamedDecl(NamedDecl &decl) override;

  void visitModuleDecl(ModuleDecl &decl) override;
  void visitImportDecl(ImportDecl &decl) override;
  void visitTypeAliasDecl(TypeAliasDecl &decl) override;
  void visitConstDecl(ConstDecl &decl) override;
  void visitFieldDecl(FieldDecl &decl) override;
  void visitParamDecl(ParamDecl &decl) override;
  void visitFuncDecl(FuncDecl &decl) override;
  void visitStructDecl(StructDecl &decl) override;
  void visitEnumDecl(EnumDecl &decl) override;

  void visitBlockStmt(BlockStmt &stmt) override;
  void visitIfStmt(IfStmt &stmt) override;
  void visitWhileStmt(WhileStmt &stmt) override;
  void visitForStmt(ForStmt &stmt) override;
  void visitReturnStmt(ReturnStmt &stmt) override;
  void visitBreakStmt(BreakStmt &stmt) override;
  void visitContinueStmt(ContinueStmt &stmt) override;
  void visitExprStmt(ExprStmt &stmt) override;
  void visitLetStmt(LetStmt &stmt) override;
  void visitVarStmt(VarStmt &stmt) override;

  void visitNameExpr(NameExpr &expr) override;
  void visitLiteralExpr(LiteralExpr &expr) override;
  void visitUnaryExpr(UnaryExpr &expr) override;
  void visitBinaryExpr(BinaryExpr &expr) override;
  void visitAssignExpr(AssignExpr &expr) override;
  void visitCallExpr(CallExpr &expr) override;
  void visitMemberExpr(MemberExpr &expr) override;
  void visitIndexExpr(IndexExpr &expr) override;
  void visitCastExpr(CastExpr &expr) override;
  void visitStructInitExpr(StructInitExpr &expr) override;
  void visitArrayExpr(ArrayExpr &expr) override;
  void visitSizeofExpr(SizeofExpr &expr) override;

  void visitBuiltinTypeNode(BuiltinTypeNode &typeNode) override;
  void visitNamedTypeNode(NamedTypeNode &typeNode) override;
  void visitPointerTypeNode(PointerTypeNode &typeNode) override;
  void visitArrayTypeNode(ArrayTypeNode &typeNode) override;
  void visitFunctionTypeNode(FunctionTypeNode &typeNode) override;

  void visitAttribute(Attribute &attribute) override;
  void visitAttributeList(AttributeList &attributes) override;
  void visitAttributeArgument(AttributeArgument &argument) override;

protected:
  RecursiveASTVisitor() = default;
};

} // namespace ast
} // namespace veyra

#endif // VEYRA_AST_VISITOR_H