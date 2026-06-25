//===--- VIRFunction.h - Veyra Intermediate Representation Function --------===//
//
// This header file is part of the SalesAutoMate(TM) Veyra project
//
// Copyright (C) 2025-2026 SalesAutoMate(TM) / Rajdeep Chatterjee
// Authors: Rajdeep Chatterjee, ChatGPT
//
//===----------------------------------------------------------------------===//
//
// Public VIR function declarations for the Veyra compiler toolchain. This
// subsystem defines the stable VIR function container used after semantic
// analysis and before target lowering. It owns VIR parameters, basic blocks,
// function signature metadata, linkage, and declaration/definition state in a
// deterministic, typed, LLVM-friendly form.
//
//===----------------------------------------------------------------------===//

#ifndef VEYRA_VIR_VIRFUNCTION_H
#define VEYRA_VIR_VIRFUNCTION_H

#include "veyra/Basic/StringRef.h"
#include "veyra/VIR/VIRModule.h"
#include "veyra/VIR/VIRType.h"
#include "veyra/VIR/VIRLinkage.h"
#include "veyra/VIR/VIRBlock.h" 

#include <cstddef>
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

namespace veyra {
namespace vir {

class VIRBasicBlock;
class VIRValue;

//===----------------------------------------------------------------------===//
// VIR function parameter
//===----------------------------------------------------------------------===//

class VIRFunctionParam final {
public:
  VIRFunctionParam() = default;

  VIRFunctionParam(basic::StringRef name,
                   VIRType *type) noexcept
      : Name_(name.str()),
        Type_(type) {}

  [[nodiscard]] basic::StringRef getName() const noexcept {
    return basic::StringRef(Name_);
  }

  void setName(basic::StringRef name) {
    Name_ = name.str();
  }

  [[nodiscard]] VIRType *getType() noexcept {
    return Type_;
  }

  [[nodiscard]] const VIRType *getType() const noexcept {
    return Type_;
  }

  void setType(VIRType *type) noexcept {
    Type_ = type;
  }

  [[nodiscard]] bool hasName() const noexcept {
    return !Name_.empty();
  }

  [[nodiscard]] bool hasType() const noexcept {
    return Type_ != nullptr;
  }

  [[nodiscard]] bool isValid() const noexcept {
    return !Name_.empty() && Type_ != nullptr;
  }

private:
  std::string Name_;
  VIRType *Type_ = nullptr;
};

//===----------------------------------------------------------------------===//
// VIR function
//===----------------------------------------------------------------------===//

class VIRFunction final {
public:
  VIRFunction() = default;

  explicit VIRFunction(basic::StringRef name)
      : Name_(name.str()) {}

  VIRFunction(basic::StringRef name,
              VIRType *returnType) noexcept
      : Name_(name.str()),
        ReturnType_(returnType) {}

  VIRFunction(const VIRFunction &) = delete;
  VIRFunction &operator=(const VIRFunction &) = delete;

  VIRFunction(VIRFunction &&) noexcept = default;
  VIRFunction &operator=(VIRFunction &&) noexcept = default;

  ~VIRFunction() = default;

  //===--------------------------------------------------------------------===//
  // Identity / linkage
  //===--------------------------------------------------------------------===//

  [[nodiscard]] basic::StringRef getName() const noexcept {
    return basic::StringRef(Name_);
  }

  void setName(basic::StringRef name) {
    Name_ = name.str();
  }

  [[nodiscard]] bool hasName() const noexcept {
    return !Name_.empty();
  }

  [[nodiscard]] VIRLinkageKind getLinkage() const noexcept {
    return Linkage_ ;
  }

  void setLinkage(VIRLinkageKind linkage) noexcept {
    Linkage_ = linkage;
  }

  [[nodiscard]] bool isDeclaration() const noexcept {
    return IsDeclaration_;
  }

  void setDeclaration(bool value) noexcept {
    IsDeclaration_ = value;
  }

  [[nodiscard]] bool isDefinition() const noexcept {
    return !IsDeclaration_;
  }

  [[nodiscard]] bool isExternal() const noexcept {
    return Linkage_ == VIRLinkageKind::External;
  }

  [[nodiscard]] bool isInternal() const noexcept {
    return Linkage_ == VIRLinkageKind::Internal;
  }

  [[nodiscard]] bool isExported() const noexcept {
    return Linkage_ == VIRLinkageKind::Exported;
  }

  //===--------------------------------------------------------------------===//
  // Signature
  //===--------------------------------------------------------------------===//

  [[nodiscard]] VIRType *getReturnType() noexcept {
    return ReturnType_;
  }

  [[nodiscard]] const VIRType *getReturnType() const noexcept {
    return ReturnType_;
  }

  void setReturnType(VIRType *type) noexcept {
    ReturnType_ = type;
  }

  [[nodiscard]] bool hasReturnType() const noexcept {
    return ReturnType_ != nullptr;
  }

  [[nodiscard]] const std::vector<VIRFunctionParam> &getParams() const noexcept {
    return Params_;
  }

  [[nodiscard]] std::vector<VIRFunctionParam> &getParams() noexcept {
    return Params_;
  }

  void addParam(const VIRFunctionParam &param) {
    Params_.push_back(param);
  }

  void addParam(VIRFunctionParam &&param) {
    Params_.push_back(std::move(param));
  }

  void addParam(basic::StringRef name, VIRType *type) {
    Params_.emplace_back(name, type);
  }

  [[nodiscard]] std::size_t getParamCount() const noexcept {
    return Params_.size();
  }

  [[nodiscard]] bool hasParams() const noexcept {
    return !Params_.empty();
  }

  [[nodiscard]] VIRFunctionParam *getParam(std::size_t index) noexcept {
    if (index >= Params_.size()) {
      return nullptr;
    }
    return &Params_[index];
  }

  [[nodiscard]] const VIRFunctionParam *getParam(std::size_t index) const noexcept {
    if (index >= Params_.size()) {
      return nullptr;
    }
    return &Params_[index];
  }

  [[nodiscard]] VIRFunctionParam *findParam(basic::StringRef name) noexcept {
    for (auto &param : Params_) {
      if (param.getName() == name) {
        return &param;
      }
    }
    return nullptr;
  }

  [[nodiscard]] const VIRFunctionParam *findParam(basic::StringRef name) const noexcept {
    for (const auto &param : Params_) {
      if (param.getName() == name) {
        return &param;
      }
    }
    return nullptr;
  }

  //===--------------------------------------------------------------------===//
  // Basic blocks
  //===--------------------------------------------------------------------===//

  [[nodiscard]] const std::vector<std::unique_ptr<VIRBasicBlock>> &getBlocks() const noexcept {
    return Blocks_;
  }

  [[nodiscard]] std::vector<std::unique_ptr<VIRBasicBlock>> &getBlocks() noexcept {
    return Blocks_;
  }

  void addBlock(std::unique_ptr<VIRBasicBlock> block) {
    if (block) {
      Blocks_.push_back(std::move(block));
    }
  }

  [[nodiscard]] std::size_t getBlockCount() const noexcept {
    return Blocks_.size();
  }

  [[nodiscard]] bool hasBlocks() const noexcept {
    return !Blocks_.empty();
  }

  [[nodiscard]] VIRBasicBlock *getBlock(std::size_t index) noexcept {
    if (index >= Blocks_.size()) {
      return nullptr;
    }
    return Blocks_[index].get();
  }

  [[nodiscard]] const VIRBasicBlock *getBlock(std::size_t index) const noexcept {
    if (index >= Blocks_.size()) {
      return nullptr;
    }
    return Blocks_[index].get();
  }

  [[nodiscard]] VIRBasicBlock *getEntryBlock() noexcept {
    if (Blocks_.empty()) {
      return nullptr;
    }
    return Blocks_.front().get();
  }

  [[nodiscard]] const VIRBasicBlock *getEntryBlock() const noexcept {
    if (Blocks_.empty()) {
      return nullptr;
    }
    return Blocks_.front().get();
  }

  [[nodiscard]] VIRBasicBlock *getLastBlock() noexcept {
    if (Blocks_.empty()) {
      return nullptr;
    }
    return Blocks_.back().get();
  }

  [[nodiscard]] const VIRBasicBlock *getLastBlock() const noexcept {
    if (Blocks_.empty()) {
      return nullptr;
    }
    return Blocks_.back().get();
  }

  [[nodiscard]] VIRBasicBlock *findBlock(basic::StringRef name) noexcept;
  [[nodiscard]] const VIRBasicBlock *findBlock(basic::StringRef name) const noexcept;

  //===--------------------------------------------------------------------===//
  // Properties
  //===--------------------------------------------------------------------===//

  [[nodiscard]] bool isValid() const noexcept {
    return !Name_.empty() && ReturnType_ != nullptr &&
           Linkage_ != VIRLinkageKind::Invalid;
  }

  [[nodiscard]] bool empty() const noexcept {
    return Blocks_.empty();
  }

  void clearBlocks() noexcept {
    Blocks_.clear();
  }

  [[nodiscard]] std::string getDisplayName() const {
    if (!Name_.empty()) {
      return Name_;
    }
    return "<anonymous-vir-function>";
  }

private:
  std::string Name_;
  VIRType *ReturnType_ = nullptr;
  VIRLinkageKind Linkage_ = VIRLinkageKind::Internal;
  bool IsDeclaration_ = false;
  std::vector<VIRFunctionParam> Params_;
  std::vector<std::unique_ptr<VIRBasicBlock>> Blocks_;
};

} // namespace vir
} // namespace veyra

#endif // VEYRA_VIR_VIRFUNCTION_H