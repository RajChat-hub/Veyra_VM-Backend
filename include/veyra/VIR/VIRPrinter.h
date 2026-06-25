//===--- VIRPrinter.h - Veyra Intermediate Representation Printer ----------===//
//
// This header file is part of the SalesAutoMate(TM) Veyra project
//
// Copyright (C) 2025-2026 SalesAutoMate(TM) / Rajdeep Chatterjee
// Authors: Rajdeep Chatterjee, ChatGPT
//
//===----------------------------------------------------------------------===//
//
// Public VIR printer declarations for the Veyra compiler toolchain. This
// subsystem defines the stable VIR text-printing interface used for debugging,
// diagnostics, IR inspection, snapshot testing, and later toolchain
// integration. It provides deterministic, readable, LLVM-friendly textual
// rendering of VIR modules, functions, blocks, instructions, types, and
// values.
//
//===----------------------------------------------------------------------===//

#ifndef VEYRA_VIR_VIRPRINTER_H
#define VEYRA_VIR_VIRPRINTER_H

#include "veyra/Basic/StringRef.h"
#include "veyra/VIR/VIRBlock.h"
#include "veyra/VIR/VIRFunction.h"
#include "veyra/VIR/VIRInst.h"
#include "veyra/VIR/VIRModule.h"
#include "veyra/VIR/VIRType.h"
#include "veyra/VIR/VIRValue.h"

#include <cstddef>
#include <cstdint>
#include <iosfwd>
#include <string>

namespace veyra {
namespace vir {

class VIRPrinter final {
public:
  VIRPrinter() = default;

  explicit VIRPrinter(std::ostream &os) noexcept
      : OS_(&os) {}

  VIRPrinter(const VIRPrinter &) = delete;
  VIRPrinter &operator=(const VIRPrinter &) = delete;

  VIRPrinter(VIRPrinter &&) = delete;
  VIRPrinter &operator=(VIRPrinter &&) = delete;

  ~VIRPrinter() = default;

  //===--------------------------------------------------------------------===//
  // Output stream state
  //===--------------------------------------------------------------------===//

  [[nodiscard]] std::ostream *getStream() noexcept {
    return OS_;
  }

  [[nodiscard]] const std::ostream *getStream() const noexcept {
    return OS_;
  }

  void setStream(std::ostream &os) noexcept {
    OS_ = &os;
  }

  [[nodiscard]] bool hasStream() const noexcept {
    return OS_ != nullptr;
  }

  //===--------------------------------------------------------------------===//
  // Indentation / formatting state
  //===--------------------------------------------------------------------===//

  [[nodiscard]] std::size_t getIndentWidth() const noexcept {
    return IndentWidth_;
  }

  void setIndentWidth(std::size_t width) noexcept {
    IndentWidth_ = width;
  }

  [[nodiscard]] std::size_t getCurrentIndentLevel() const noexcept {
    return CurrentIndentLevel_;
  }

  void setCurrentIndentLevel(std::size_t level) noexcept {
    CurrentIndentLevel_ = level;
  }

  void indent() noexcept {
    ++CurrentIndentLevel_;
  }

  void unindent() noexcept {
    if (CurrentIndentLevel_ > 0) {
      --CurrentIndentLevel_;
    }
  }

  [[nodiscard]] bool prettyPrintEnabled() const noexcept {
    return PrettyPrint_;
  }

  void setPrettyPrintEnabled(bool value) noexcept {
    PrettyPrint_ = value;
  }

  //===--------------------------------------------------------------------===//
  // Top-level print entry points
  //===--------------------------------------------------------------------===//

  void printModule(const VIRModule &module);
  void printFunction(const VIRFunction &function);
  void printBlock(const VIRBasicBlock &block);
  void printInst(const VIRInst &inst);
  void printType(const VIRType &type);
  void printValue(const VIRValue &value);

  //===--------------------------------------------------------------------===//
  // String rendering helpers
  //===--------------------------------------------------------------------===//

  [[nodiscard]] std::string toString(const VIRModule &module);
  [[nodiscard]] std::string toString(const VIRFunction &function);
  [[nodiscard]] std::string toString(const VIRBasicBlock &block);
  [[nodiscard]] std::string toString(const VIRInst &inst);
  [[nodiscard]] std::string toString(const VIRType &type);
  [[nodiscard]] std::string toString(const VIRValue &value);

  //===--------------------------------------------------------------------===//
  // Fine-grained print helpers
  //===--------------------------------------------------------------------===//

  void printModuleHeader(const VIRModule &module);
  void printModuleBody(const VIRModule &module);

  void printFunctionHeader(const VIRFunction &function);
  void printFunctionBody(const VIRFunction &function);

  void printBlockHeader(const VIRBasicBlock &block);
  void printBlockBody(const VIRBasicBlock &block);

  void printInstInline(const VIRInst &inst);
  void printTypeInline(const VIRType &type);
  void printValueInline(const VIRValue &value);

  //===--------------------------------------------------------------------===//
  // Low-level stream helpers
  //===--------------------------------------------------------------------===//

  void write(basic::StringRef text);
  void write(char ch);
  void writeNewline();
  void writeIndent();
  void writeLine(basic::StringRef text);

private:
  void printFunctionParams(const VIRFunction &function);
  void printInstOperands(const VIRInst &inst);
  void printStructFields(const VIRType &type);
  void printFunctionSignature(const VIRType &type);

private:
  std::ostream *OS_ = nullptr;
  std::size_t IndentWidth_ = 2;
  std::size_t CurrentIndentLevel_ = 0;
  bool PrettyPrint_ = true;
};

} // namespace vir
} // namespace veyra

#endif // VEYRA_VIR_VIRPRINTER_H