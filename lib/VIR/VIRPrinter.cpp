//===--- VIRPrinter.cpp - Veyra Intermediate Representation Printer --------===//
//
// This header file is part of the SalesAutoMate(TM) Veyra project
//
// Copyright (C) 2025-2026 SalesAutoMate(TM) / Rajdeep Chatterjee
// Authors: Rajdeep Chatterjee, ChatGPT
//
//===----------------------------------------------------------------------===//

#include "veyra/VIR/VIRPrinter.h"

#include <ostream>
#include <sstream>
#include <utility>

namespace veyra {
namespace vir {

namespace {

static void printLinkageToStream(std::ostream &os,
                                 VIRLinkageKind linkage) {
  os << toString(linkage);
}

} // namespace

void VIRPrinter::printModule(const VIRModule &module) {
  printModuleHeader(module);
  printModuleBody(module);
}

void VIRPrinter::printFunction(const VIRFunction &function) {
  printFunctionHeader(function);
  printFunctionBody(function);
}

void VIRPrinter::printBlock(const VIRBasicBlock &block) {
  printBlockHeader(block);
  printBlockBody(block);
}

void VIRPrinter::printInst(const VIRInst &inst) {
  writeIndent();
  printInstInline(inst);
  writeNewline();
}

void VIRPrinter::printType(const VIRType &type) {
  writeIndent();
  printTypeInline(type);
  writeNewline();
}

void VIRPrinter::printValue(const VIRValue &value) {
  writeIndent();
  printValueInline(value);
  writeNewline();
}

std::string VIRPrinter::toString(const VIRModule &module) {
  std::ostringstream os;
  VIRPrinter printer(os);
  printer.setIndentWidth(IndentWidth_);
  printer.setPrettyPrintEnabled(PrettyPrint_);
  printer.printModule(module);
  return os.str();
}

std::string VIRPrinter::toString(const VIRFunction &function) {
  std::ostringstream os;
  VIRPrinter printer(os);
  printer.setIndentWidth(IndentWidth_);
  printer.setPrettyPrintEnabled(PrettyPrint_);
  printer.printFunction(function);
  return os.str();
}

std::string VIRPrinter::toString(const VIRBasicBlock &block) {
  std::ostringstream os;
  VIRPrinter printer(os);
  printer.setIndentWidth(IndentWidth_);
  printer.setPrettyPrintEnabled(PrettyPrint_);
  printer.printBlock(block);
  return os.str();
}

std::string VIRPrinter::toString(const VIRInst &inst) {
  std::ostringstream os;
  VIRPrinter printer(os);
  printer.setIndentWidth(IndentWidth_);
  printer.setPrettyPrintEnabled(PrettyPrint_);
  printer.printInstInline(inst);
  return os.str();
}

std::string VIRPrinter::toString(const VIRType &type) {
  std::ostringstream os;
  VIRPrinter printer(os);
  printer.setIndentWidth(IndentWidth_);
  printer.setPrettyPrintEnabled(PrettyPrint_);
  printer.printTypeInline(type);
  return os.str();
}

std::string VIRPrinter::toString(const VIRValue &value) {
  std::ostringstream os;
  VIRPrinter printer(os);
  printer.setIndentWidth(IndentWidth_);
  printer.setPrettyPrintEnabled(PrettyPrint_);
  printer.printValueInline(value);
  return os.str();
}

void VIRPrinter::printModuleHeader(const VIRModule &module) {
  write("module ");
  write(module.getModuleName().empty() ? basic::StringRef("<anonymous>")
                                       : module.getModuleName());

  if (module.hasTargetTriple()) {
    write(" target=");
    write(module.getTargetTriple());
  }

  if (module.hasDataLayout()) {
    write(" datalayout=");
    write(module.getDataLayout());
  }

  writeNewline();
}

void VIRPrinter::printModuleBody(const VIRModule &module) {
  writeLine("{");
  indent();

  for (std::size_t i = 0; i < module.getStructTypeCount(); ++i) {
    const VIRStructType *structType = module.getStructType(i);
    if (structType == nullptr) {
      continue;
    }

    writeIndent();
    write(structType->getDisplayName());
    writeNewline();
  }

  if (module.getStructTypeCount() > 0 &&
      (module.getGlobalCount() > 0 || module.getFunctionCount() > 0)) {
    writeNewline();
  }

  for (std::size_t i = 0; i < module.getGlobalCount(); ++i) {
    const VIRGlobal *global = module.getGlobal(i);
    if (global == nullptr) {
      continue;
    }

    writeIndent();
    write("global ");
    write(global->getName());
    writeNewline();
  }

  if (module.getGlobalCount() > 0 && module.getFunctionCount() > 0) {
    writeNewline();
  }

  for (std::size_t i = 0; i < module.getFunctionCount(); ++i) {
    const VIRFunction *function = module.getFunction(i);
    if (function == nullptr) {
      continue;
    }

    printFunction(*function);
    if (i + 1 < module.getFunctionCount()) {
      writeNewline();
    }
  }

  unindent();
  writeLine("}");
}

void VIRPrinter::printFunctionHeader(const VIRFunction &function) {
  writeIndent();

  if (function.isDeclaration()) {
    write("declare ");
  } else {
    write("func ");
  }

  write(function.getName());
  write("(");
  printFunctionParams(function);
  write(")");

  if (function.hasReturnType()) {
    write(" -> ");
    printTypeInline(*function.getReturnType());
  }

  write(" [");
  if (OS_ != nullptr) {
    printLinkageToStream(*OS_, function.getLinkage());
  }
  write("]");

  if (function.isDeclaration()) {
    writeNewline();
  }
}

void VIRPrinter::printFunctionBody(const VIRFunction &function) {
  if (function.isDeclaration()) {
    return;
  }

  if (PrettyPrint_) {
    write(" ");
  }

  writeLine("{");
  indent();

  for (std::size_t i = 0; i < function.getBlockCount(); ++i) {
    const VIRBasicBlock *block = function.getBlock(i);
    if (block == nullptr) {
      continue;
    }

    printBlock(*block);
  }

  unindent();
  writeIndent();
  writeLine("}");
}

void VIRPrinter::printBlockHeader(const VIRBasicBlock &block) {
  writeIndent();
  write(block.getName().empty() ? basic::StringRef("<anon-block>")
                                : block.getName());
  writeLine(":");
}

void VIRPrinter::printBlockBody(const VIRBasicBlock &block) {
  indent();

  for (std::size_t i = 0; i < block.getInstructionCount(); ++i) {
    const VIRInst *inst = block.getInstruction(i);
    if (inst == nullptr) {
      continue;
    }

    printInst(*inst);
  }

  unindent();
}

void VIRPrinter::printInstInline(const VIRInst &inst) {
  if (inst.hasResultName()) {
    write(inst.getResultName());
    write(" = ");
  }

  write(::veyra::vir::toString(inst.getKind()));

  if (inst.hasResult()) {
    write(" ");
    printTypeInline(*inst.getResultType());
  }

  if (inst.hasOperands()) {
    write(" ");
    printInstOperands(inst);
  }

  if (inst.hasTrueTarget()) {
    write(" true=");
    write(inst.getTrueTarget()->getName());
  }

  if (inst.hasFalseTarget()) {
    write(" false=");
    write(inst.getFalseTarget()->getName());
  }
}

void VIRPrinter::printTypeInline(const VIRType &type) {
  if (type.isPointerType()) {
    if (type.getPointeeType() != nullptr) {
      printTypeInline(*type.getPointeeType());
    } else {
      write("invalid");
    }
    write("*");
    return;
  }

  if (type.isArrayType()) {
    write("[");
    if (OS_ != nullptr) {
      *OS_ << type.getElementCount();
    }
    write(" x ");
    if (type.getElementType() != nullptr) {
      printTypeInline(*type.getElementType());
    } else {
      write("invalid");
    }
    write("]");
    return;
  }

  if (type.isFunctionType()) {
    printFunctionSignature(type);
    return;
  }

  if (type.isStructType()) {
    write("struct ");
    write(type.getName().empty() ? basic::StringRef("<anon-struct>")
                                 : type.getName());

    if (type.hasStructFields()) {
      write(" ");
      printStructFields(type);
    }
    return;
  }

  if (type.hasName() &&
      (type.getKind() == VIRTypeKind::Struct ||
       type.getKind() == VIRTypeKind::Function)) {
    write(type.getName());
    return;
  }

  write(::veyra::vir::toString(type.getKind()));
}

void VIRPrinter::printValueInline(const VIRValue &value) {
  if (value.hasName()) {
    write(value.getName());
    if (value.hasType()) {
      write(": ");
      printTypeInline(*value.getType());
    }
    return;
  }

  if (value.hasLiteralText()) {
    write(value.getLiteralText());
    if (value.hasType()) {
      write(": ");
      printTypeInline(*value.getType());
    }
    return;
  }

  write(::veyra::vir::toString(value.getKind()));
  if (value.hasType()) {
    write(": ");
    printTypeInline(*value.getType());
  }
}

void VIRPrinter::write(basic::StringRef text) {
  if (OS_ == nullptr) {
    return;
  }
  *OS_ << text.str();
}

void VIRPrinter::write(char ch) {
  if (OS_ == nullptr) {
    return;
  }
  *OS_ << ch;
}

void VIRPrinter::writeNewline() {
  if (OS_ == nullptr) {
    return;
  }
  *OS_ << '\n';
}

void VIRPrinter::writeIndent() {
  if (OS_ == nullptr) {
    return;
  }

  const std::size_t count = CurrentIndentLevel_ * IndentWidth_;
  for (std::size_t i = 0; i < count; ++i) {
    *OS_ << ' ';
  }
}

void VIRPrinter::writeLine(basic::StringRef text) {
  writeIndent();
  write(text);
  writeNewline();
}

void VIRPrinter::printFunctionParams(const VIRFunction &function) {
  for (std::size_t i = 0; i < function.getParamCount(); ++i) {
    const VIRFunctionParam *param = function.getParam(i);
    if (param == nullptr) {
      continue;
    }

    if (i > 0) {
      write(", ");
    }

    write(param->getName().empty() ? basic::StringRef("_")
                                   : param->getName());

    if (param->hasType()) {
      write(": ");
      printTypeInline(*param->getType());
    }
  }
}

void VIRPrinter::printInstOperands(const VIRInst &inst) {
  for (std::size_t i = 0; i < inst.getOperandCount(); ++i) {
    const VIRInstOperand *operand = inst.getOperand(i);
    if (operand == nullptr) {
      continue;
    }

    if (i > 0) {
      write(", ");
    }

    if (operand->getValue() != nullptr) {
      printValueInline(*operand->getValue());
    } else {
      write("<null>");
    }
  }
}

void VIRPrinter::printStructFields(const VIRType &type) {
  write("{ ");
  for (std::size_t i = 0; i < type.getStructFieldCount(); ++i) {
    const VIRStructField *field = type.getStructField(i);
    if (field == nullptr) {
      continue;
    }

    if (i > 0) {
      write(", ");
    }

    write(field->getName().empty() ? basic::StringRef("<field>")
                                   : field->getName());
    write(": ");

    if (field->getType() != nullptr) {
      printTypeInline(*field->getType());
    } else {
      write("invalid");
    }
  }
  write(" }");
}

void VIRPrinter::printFunctionSignature(const VIRType &type) {
  write("func(");

  const VIRFunctionSignature &sig = type.getFunctionSignature();
  for (std::size_t i = 0; i < sig.getParamCount(); ++i) {
    const VIRType *paramType = sig.getParamType(i);
    if (i > 0) {
      write(", ");
    }

    if (paramType != nullptr) {
      printTypeInline(*paramType);
    } else {
      write("invalid");
    }
  }

  write(") -> ");
  if (sig.getReturnType() != nullptr) {
    printTypeInline(*sig.getReturnType());
  } else {
    write("void");
  }
}

} // namespace vir
} // namespace veyra