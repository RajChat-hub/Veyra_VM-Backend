#ifndef VEYRA_VVM_VVMPRINTER_H
#define VEYRA_VVM_VVMPRINTER_H

/* Copyright (C) Rajdeep Chatterjee / SalesAutoMate(TM), 2025-2026 */

#include "veyra/VVM/VVMBlock.h"
#include "veyra/VVM/VVMFunction.h"
#include "veyra/VVM/VVMInstruction.h"
#include "veyra/VVM/VVMModule.h"
#include "veyra/VVM/VVMType.h"
#include "veyra/VVM/VVMValue.h"
#include "veyra/VVM/VVMConstPool.h"
#include "veyra/VVM/VVMImportTable.h"
#include "veyra/VVM/VVMExportTable.h"

#include <cstddef>
#include <cstdint>
#include <iosfwd>
#include <string>

namespace veyra {
namespace vvm {

struct VVMPrinterOptions {
    bool show_header;
    bool show_const_pool;
    bool show_imports;
    bool show_exports;
    bool show_types;
    bool show_globals;
    bool show_functions;
    bool show_blocks;
    bool show_instructions;
    bool show_indices;
    bool show_flags;
    bool show_debug_info;
    bool compact;

    VVMPrinterOptions() noexcept
        : show_header(true),
          show_const_pool(true),
          show_imports(true),
          show_exports(true),
          show_types(true),
          show_globals(true),
          show_functions(true),
          show_blocks(true),
          show_instructions(true),
          show_indices(true),
          show_flags(true),
          show_debug_info(true),
          compact(false) {}
};

class VVMPrinter {
public:
    VVMPrinter();
    explicit VVMPrinter(VVMPrinterOptions options) noexcept;

    const VVMPrinterOptions& getOptions() const noexcept;
    void setOptions(const VVMPrinterOptions& options) noexcept;

    void printModule(const VVMModule& module, std::ostream& out) const;
    void printFunction(const VVMFunction& function, std::ostream& out) const;
    void printBlock(const VVMBlock& block, std::ostream& out) const;
    void printInstruction(const VVMInstruction& instruction, std::ostream& out) const;
    void printType(const VVMType& type, std::ostream& out) const;
    void printValue(const VVMValue& value, std::ostream& out) const;
    void printConstant(const VVMConstant& constant, std::ostream& out) const;
    void printImport(const VVMImportEntry& entry, std::ostream& out) const;
    void printExport(const VVMExportEntry& entry, std::ostream& out) const;

    std::string toString(const VVMModule& module) const;
    std::string toString(const VVMFunction& function) const;
    std::string toString(const VVMBlock& block) const;
    std::string toString(const VVMInstruction& instruction) const;
    std::string toString(const VVMType& type) const;
    std::string toString(const VVMValue& value) const;
    std::string toString(const VVMConstant& constant) const;
    std::string toString(const VVMImportEntry& entry) const;
    std::string toString(const VVMExportEntry& entry) const;

    static std::string formatModule(
        const VVMModule& module,
        const VVMPrinterOptions& options = VVMPrinterOptions());

    static std::string formatFunction(
        const VVMFunction& function,
        const VVMPrinterOptions& options = VVMPrinterOptions());

    static std::string formatBlock(
        const VVMBlock& block,
        const VVMPrinterOptions& options = VVMPrinterOptions());

    static std::string formatInstruction(
        const VVMInstruction& instruction,
        const VVMPrinterOptions& options = VVMPrinterOptions());

private:
    VVMPrinterOptions options_;

    void printModuleHeader(const VVMModule& module, std::ostream& out) const;
    void printModuleConstPool(const VVMModule& module, std::ostream& out) const;
    void printModuleImports(const VVMModule& module, std::ostream& out) const;
    void printModuleExports(const VVMModule& module, std::ostream& out) const;
    void printModuleTypes(const VVMModule& module, std::ostream& out) const;
    void printModuleGlobals(const VVMModule& module, std::ostream& out) const;
    void printModuleFunctions(const VVMModule& module, std::ostream& out) const;

    static const char* kindToString(VVMModuleKind kind) noexcept;
    static const char* kindToString(VVMFunctionKind kind) noexcept;
    static const char* kindToString(VVMTypeKind kind) noexcept;
    static const char* kindToString(VVMValueKind kind) noexcept;
    static const char* kindToString(VVMConstantKind kind) noexcept;
    static const char* kindToString(VVMImportKind kind) noexcept;
    static const char* kindToString(VVMExportKind kind) noexcept;

    static void indent(std::ostream& out, std::size_t level);
};

} /* namespace vvm */
} /* namespace veyra */

#endif /* VEYRA_VVM_VVMPRINTER_H */