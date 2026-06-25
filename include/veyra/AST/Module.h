//===--- Module.h - Veyra Module / Translation Unit AST -------------------===//
//
// This header file is part of the SalesAutoMate(TM) Veyra project
//
// Copyright (C) 2025-2026 SalesAutoMate(TM) / Rajdeep Chatterjee
// Authors: Rajdeep Chatterjee, ChatGPT
//
//===----------------------------------------------------------------------===//
//
// Public module / translation-unit AST declarations for the Veyra compiler
// toolchain. This subsystem defines the stable top-level AST container used by
// parsing, semantic analysis, diagnostics, and later VIR lowering.
//
//===----------------------------------------------------------------------===//

#ifndef VEYRA_AST_MODULE_H
#define VEYRA_AST_MODULE_H

#include "veyra/AST/Decl.h"
#include "veyra/Basic/SourceLocation.h"
#include "veyra/Basic/SourceManager.h"
#include "veyra/Basic/StringRef.h"

#include <memory>
#include <string>
#include <vector>

namespace veyra {
namespace ast {

class Module final {
public:
  Module() = default;

  explicit Module(basic::FileID fileID) noexcept
      : FileID_(fileID) {}

  Module(basic::FileID fileID, basic::SourceRange range) noexcept
      : FileID_(fileID), Range_(range) {}

  [[nodiscard]] basic::FileID getFileID() const noexcept {
    return FileID_;
  }

  void setFileID(basic::FileID fileID) noexcept {
    FileID_ = fileID;
  }

  [[nodiscard]] const basic::SourceRange &getSourceRange() const noexcept {
    return Range_;
  }

  void setSourceRange(basic::SourceRange range) noexcept {
    Range_ = range;
  }

  [[nodiscard]] basic::SourceLocation getBeginLoc() const noexcept {
    return Range_.getBegin();
  }

  [[nodiscard]] basic::SourceLocation getEndLoc() const noexcept {
    return Range_.getEnd();
  }

  [[nodiscard]] const ModuleDecl *getModuleDecl() const noexcept {
    return ModuleDecl_.get();
  }

  [[nodiscard]] ModuleDecl *getModuleDecl() noexcept {
    return ModuleDecl_.get();
  }

  void setModuleDecl(std::unique_ptr<ModuleDecl> moduleDecl) noexcept {
    ModuleDecl_ = std::move(moduleDecl);
  }

  [[nodiscard]] bool hasModuleDecl() const noexcept {
    return static_cast<bool>(ModuleDecl_);
  }

  [[nodiscard]] basic::StringRef getModuleName() const noexcept {
    if (!ModuleDecl_) {
      return basic::StringRef();
    }
    return ModuleDecl_->getQualifiedName();
  }

  [[nodiscard]] const std::vector<std::unique_ptr<ImportDecl>> &getImports() const noexcept {
    return Imports_;
  }

  [[nodiscard]] std::vector<std::unique_ptr<ImportDecl>> &getImports() noexcept {
    return Imports_;
  }

  void addImport(std::unique_ptr<ImportDecl> importDecl) {
    Imports_.push_back(std::move(importDecl));
  }

  [[nodiscard]] std::size_t getImportCount() const noexcept {
    return Imports_.size();
  }

  [[nodiscard]] ImportDecl *getImport(std::size_t index) noexcept {
    return index < Imports_.size() ? Imports_[index].get() : nullptr;
  }

  [[nodiscard]] const ImportDecl *getImport(std::size_t index) const noexcept {
    return index < Imports_.size() ? Imports_[index].get() : nullptr;
  }

  [[nodiscard]] const std::vector<std::unique_ptr<Decl>> &getTopLevelDecls() const noexcept {
    return TopLevelDecls_;
  }

  [[nodiscard]] std::vector<std::unique_ptr<Decl>> &getTopLevelDecls() noexcept {
    return TopLevelDecls_;
  }

  void addTopLevelDecl(std::unique_ptr<Decl> decl) {
    TopLevelDecls_.push_back(std::move(decl));
  }

  [[nodiscard]] std::size_t getTopLevelDeclCount() const noexcept {
    return TopLevelDecls_.size();
  }

  [[nodiscard]] std::size_t getDeclCount() const noexcept {
    return TopLevelDecls_.size();
  }

  [[nodiscard]] Decl *getDecl(std::size_t index) noexcept {
    return index < TopLevelDecls_.size() ? TopLevelDecls_[index].get() : nullptr;
  }

  [[nodiscard]] const Decl *getDecl(std::size_t index) const noexcept {
    return index < TopLevelDecls_.size() ? TopLevelDecls_[index].get() : nullptr;
  }

  [[nodiscard]] bool empty() const noexcept {
    return !ModuleDecl_ && Imports_.empty() && TopLevelDecls_.empty();
  }

  [[nodiscard]] std::string getDisplayName() const {
    if (ModuleDecl_) {
      return ModuleDecl_->getQualifiedName().str();
    }
    return "<anonymous-module>";
  }

private:
  basic::FileID FileID_ = 0;
  basic::SourceRange Range_;
  std::unique_ptr<ModuleDecl> ModuleDecl_;
  std::vector<std::unique_ptr<ImportDecl>> Imports_;
  std::vector<std::unique_ptr<Decl>> TopLevelDecls_;
};

} // namespace ast
} // namespace veyra

#endif // VEYRA_AST_MODULE_H