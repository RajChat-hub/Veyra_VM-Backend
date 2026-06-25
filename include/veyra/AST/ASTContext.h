//===--- ASTContext.h - Veyra AST Ownership Context -----------------------===//
//
// This header file is part of the SalesAutoMate(TM) Veyra project
//
// Copyright (C) 2025-2026 SalesAutoMate(TM) / Rajdeep Chatterjee
// Authors: Rajdeep Chatterjee, ChatGPT
//
//===----------------------------------------------------------------------===//
//
// Public AST ownership-context declarations for the Veyra compiler toolchain.
// This subsystem defines the stable top-level AST lifetime and module ownership
// container used by parsing, semantic analysis, diagnostics, and later VIR
// lowering.
//
//===----------------------------------------------------------------------===//

#ifndef VEYRA_AST_ASTCONTEXT_H
#define VEYRA_AST_ASTCONTEXT_H

#include "veyra/AST/Module.h"
#include "veyra/Basic/SourceManager.h"

#include <memory>
#include <string>
#include <vector>

namespace veyra {
namespace ast {

class ASTContext final {
public:
  explicit ASTContext(basic::SourceManager &sourceManager) noexcept
      : SourceManager_(sourceManager) {}

  ASTContext(const ASTContext &) = delete;
  ASTContext &operator=(const ASTContext &) = delete;

  ASTContext(ASTContext &&) = delete;
  ASTContext &operator=(ASTContext &&) = delete;

  ~ASTContext() = default;

  [[nodiscard]] basic::SourceManager &getSourceManager() noexcept {
    return SourceManager_;
  }

  [[nodiscard]] const basic::SourceManager &getSourceManager() const noexcept {
    return SourceManager_;
  }

  [[nodiscard]] const std::vector<std::unique_ptr<Module>> &getModules() const noexcept {
    return Modules_;
  }

  [[nodiscard]] std::vector<std::unique_ptr<Module>> &getModules() noexcept {
    return Modules_;
  }

  [[nodiscard]] std::size_t getModuleCount() const noexcept {
    return Modules_.size();
  }

  [[nodiscard]] bool empty() const noexcept {
    return Modules_.empty();
  }

  void clear() noexcept {
    Modules_.clear();
  }

  [[nodiscard]] Module *createModule(basic::FileID fileID) {
    auto module = std::make_unique<Module>(fileID);
    Module *raw = module.get();
    Modules_.push_back(std::move(module));
    return raw;
  }

  [[nodiscard]] Module *createModule(basic::FileID fileID,
                                     basic::SourceRange range) {
    auto module = std::make_unique<Module>(fileID, range);
    Module *raw = module.get();
    Modules_.push_back(std::move(module));
    return raw;
  }

  void addModule(std::unique_ptr<Module> module) {
    if (module) {
      Modules_.push_back(std::move(module));
    }
  }

  [[nodiscard]] Module *getModule(std::size_t index) noexcept {
    if (index >= Modules_.size()) {
      return nullptr;
    }
    return Modules_[index].get();
  }

  [[nodiscard]] const Module *getModule(std::size_t index) const noexcept {
    if (index >= Modules_.size()) {
      return nullptr;
    }
    return Modules_[index].get();
  }

  [[nodiscard]] Module *getPrimaryModule() noexcept {
    if (Modules_.empty()) {
      return nullptr;
    }
    return Modules_.front().get();
  }

  [[nodiscard]] const Module *getPrimaryModule() const noexcept {
    if (Modules_.empty()) {
      return nullptr;
    }
    return Modules_.front().get();
  }

  [[nodiscard]] Module *findModuleByFileID(basic::FileID fileID) noexcept {
    for (const auto &module : Modules_) {
      if (module && module->getFileID() == fileID) {
        return module.get();
      }
    }
    return nullptr;
  }

  [[nodiscard]] const Module *findModuleByFileID(basic::FileID fileID) const noexcept {
    for (const auto &module : Modules_) {
      if (module && module->getFileID() == fileID) {
        return module.get();
      }
    }
    return nullptr;
  }

  [[nodiscard]] Module *findModuleByName(basic::StringRef moduleName) noexcept {
    for (const auto &module : Modules_) {
      if (module && module->getModuleName() == moduleName) {
        return module.get();
      }
    }
    return nullptr;
  }

  [[nodiscard]] const Module *findModuleByName(basic::StringRef moduleName) const noexcept {
    for (const auto &module : Modules_) {
      if (module && module->getModuleName() == moduleName) {
        return module.get();
      }
    }
    return nullptr;
  }

  [[nodiscard]] std::string getDisplayName() const {
    if (Modules_.empty()) {
      return "<empty-ast-context>";
    }

    if (Modules_.size() == 1 && Modules_.front()) {
      return Modules_.front()->getDisplayName();
    }

    return "<multi-module-ast-context>";
  }

private:
  basic::SourceManager &SourceManager_;
  std::vector<std::unique_ptr<Module>> Modules_;
};

} // namespace ast
} // namespace veyra

#endif // VEYRA_AST_ASTCONTEXT_H