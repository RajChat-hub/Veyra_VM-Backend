//===--- VIRModule.h - Veyra Intermediate Representation Module ------------===//
//
// This header file is part of the SalesAutoMate(TM) Veyra project
//
// Copyright (C) 2025-2026 SalesAutoMate(TM) / Rajdeep Chatterjee
// Authors: Rajdeep Chatterjee, ChatGPT
//
//===----------------------------------------------------------------------===//
//
// Public VIR module declarations for the Veyra compiler toolchain. This
// subsystem defines the stable top-level VIR container used after semantic
// analysis and before target lowering. It owns VIR functions, globals,
// structure layouts, external declarations, and module-level metadata in a
// deterministic, typed, LLVM-friendly form.
//
//===----------------------------------------------------------------------===//

#ifndef VEYRA_VIR_VIRMODULE_H
#define VEYRA_VIR_VIRMODULE_H

#include "veyra/Basic/StringRef.h"
#include "veyra/VIR/VIRFunction.h"
#include "veyra/VIR/VIRGlobal.h"
#include "veyra/VIR/VIRType.h"
#include "veyra/VIR/VIRLinkage.h" 
#include "veyra/VIR/VIRStructType.h"     

#include <cstddef>
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

namespace veyra {
namespace vir {

class VIRFunction;
class VIRGlobal;
class VIRStructType;

//===----------------------------------------------------------------------===//
// VIR linkage / visibility
//===----------------------------------------------------------------------===// 

[[nodiscard]] const char *toString(VIRLinkageKind kind) noexcept;

//===----------------------------------------------------------------------===//
// VIR module
//===----------------------------------------------------------------------===//

class VIRModule final {
public:
  VIRModule() = default;

  explicit VIRModule(basic::StringRef moduleName)
      : ModuleName_(moduleName.str()) {}

  VIRModule(const VIRModule &) = delete;
  VIRModule &operator=(const VIRModule &) = delete;

  VIRModule(VIRModule &&) noexcept = default;
  VIRModule &operator=(VIRModule &&) noexcept = default;

  ~VIRModule() = default;

  [[nodiscard]] basic::StringRef getModuleName() const noexcept {
    return basic::StringRef(ModuleName_);
  }

  void setModuleName(basic::StringRef moduleName) {
    ModuleName_ = moduleName.str();
  }

  [[nodiscard]] bool hasModuleName() const noexcept {
    return !ModuleName_.empty();
  }

  [[nodiscard]] basic::StringRef getTargetTriple() const noexcept {
    return basic::StringRef(TargetTriple_);
  }

  void setTargetTriple(basic::StringRef targetTriple) {
    TargetTriple_ = targetTriple.str();
  }

  [[nodiscard]] bool hasTargetTriple() const noexcept {
    return !TargetTriple_.empty();
  }

  [[nodiscard]] basic::StringRef getDataLayout() const noexcept {
    return basic::StringRef(DataLayout_);
  }

  void setDataLayout(basic::StringRef dataLayout) {
    DataLayout_ = dataLayout.str();
  }

  [[nodiscard]] bool hasDataLayout() const noexcept {
    return !DataLayout_.empty();
  }

  //===--------------------------------------------------------------------===//
  // Functions
  //===--------------------------------------------------------------------===//

  [[nodiscard]] const std::vector<std::unique_ptr<VIRFunction>> &getFunctions() const noexcept {
    return Functions_;
  }

  [[nodiscard]] std::vector<std::unique_ptr<VIRFunction>> &getFunctions() noexcept {
    return Functions_;
  }

  void addFunction(std::unique_ptr<VIRFunction> function) {
    if (function) {
      Functions_.push_back(std::move(function));
    }
  }

  [[nodiscard]] std::size_t getFunctionCount() const noexcept {
    return Functions_.size();
  }

  [[nodiscard]] VIRFunction *getFunction(std::size_t index) noexcept {
    if (index >= Functions_.size()) {
      return nullptr;
    }
    return Functions_[index].get();
  }

  [[nodiscard]] const VIRFunction *getFunction(std::size_t index) const noexcept {
    if (index >= Functions_.size()) {
      return nullptr;
    }
    return Functions_[index].get();
  }

  [[nodiscard]] VIRFunction *findFunction(basic::StringRef name) noexcept;
  [[nodiscard]] const VIRFunction *findFunction(basic::StringRef name) const noexcept;

  //===--------------------------------------------------------------------===//
  // Globals
  //===--------------------------------------------------------------------===//

  [[nodiscard]] const std::vector<std::unique_ptr<VIRGlobal>> &getGlobals() const noexcept {
    return Globals_;
  }

  [[nodiscard]] std::vector<std::unique_ptr<VIRGlobal>> &getGlobals() noexcept {
    return Globals_;
  }

  void addGlobal(std::unique_ptr<VIRGlobal> global) {
    if (global) {
      Globals_.push_back(std::move(global));
    }
  }

  [[nodiscard]] std::size_t getGlobalCount() const noexcept {
    return Globals_.size();
  }

  [[nodiscard]] VIRGlobal *getGlobal(std::size_t index) noexcept {
    if (index >= Globals_.size()) {
      return nullptr;
    }
    return Globals_[index].get();
  }

  [[nodiscard]] const VIRGlobal *getGlobal(std::size_t index) const noexcept {
    if (index >= Globals_.size()) {
      return nullptr;
    }
    return Globals_[index].get();
  }

  [[nodiscard]] VIRGlobal *findGlobal(basic::StringRef name) noexcept;
  [[nodiscard]] const VIRGlobal *findGlobal(basic::StringRef name) const noexcept;

  //===--------------------------------------------------------------------===//
  // Struct types
  //===--------------------------------------------------------------------===//

  [[nodiscard]] const std::vector<std::unique_ptr<VIRStructType>> &getStructTypes() const noexcept {
    return StructTypes_;
  }

  [[nodiscard]] std::vector<std::unique_ptr<VIRStructType>> &getStructTypes() noexcept {
    return StructTypes_;
  }

  void addStructType(std::unique_ptr<VIRStructType> structType) {
    if (structType) {
      StructTypes_.push_back(std::move(structType));
    }
  }

  [[nodiscard]] std::size_t getStructTypeCount() const noexcept {
    return StructTypes_.size();
  }

  [[nodiscard]] VIRStructType *getStructType(std::size_t index) noexcept {
    if (index >= StructTypes_.size()) {
      return nullptr;
    }
    return StructTypes_[index].get();
  }

  [[nodiscard]] const VIRStructType *getStructType(std::size_t index) const noexcept {
    if (index >= StructTypes_.size()) {
      return nullptr;
    }
    return StructTypes_[index].get();
  }

  [[nodiscard]] VIRStructType *findStructType(basic::StringRef name) noexcept;
  [[nodiscard]] const VIRStructType *findStructType(basic::StringRef name) const noexcept;

  //===--------------------------------------------------------------------===//
  // Queries
  //===--------------------------------------------------------------------===//

  [[nodiscard]] bool empty() const noexcept {
    return Functions_.empty() && Globals_.empty() && StructTypes_.empty();
  }

  void clear() noexcept {
    Functions_.clear();
    Globals_.clear();
    StructTypes_.clear();
  }

  [[nodiscard]] std::string getDisplayName() const {
    if (!ModuleName_.empty()) {
      return ModuleName_;
    }
    return "<anonymous-vir-module>";
  }

private:
  std::string ModuleName_;
  std::string TargetTriple_;
  std::string DataLayout_;
  std::vector<std::unique_ptr<VIRFunction>> Functions_;
  std::vector<std::unique_ptr<VIRGlobal>> Globals_;
  std::vector<std::unique_ptr<VIRStructType>> StructTypes_;
};

} // namespace vir
} // namespace veyra

#endif // VEYRA_VIR_VIRMODULE_H