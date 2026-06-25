#ifndef VEYRA_VVM_VVMMODULE_H
#define VEYRA_VVM_VVMMODULE_H

/* Copyright (C) Rajdeep Chatterjee / SalesAutoMate(TM), 2025-2026 */

#include "veyra/VVM/VVMFunction.h"
#include "veyra/VVM/VVMImportTable.h"
#include "veyra/VVM/VVMExportTable.h"
#include "veyra/VVM/VVMConstPool.h"
#include "veyra/VVM/VVMType.h"

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace veyra {
namespace vvm {

enum class VVMModuleKind : std::uint8_t {
    Invalid = 0,
    Library,
    Executable,
    Stdlib,
    Internal
};

enum class VVMModuleFlag : std::uint32_t {
    None            = 0,
    HasEntryPoint   = 1u << 0u,
    HasDebugInfo    = 1u << 1u,
    Verified        = 1u << 2u,
    IsPortable      = 1u << 3u,
    UsesExterns     = 1u << 4u
};

inline constexpr VVMModuleFlag operator|(VVMModuleFlag lhs, VVMModuleFlag rhs) noexcept {
    return static_cast<VVMModuleFlag>(
        static_cast<std::uint32_t>(lhs) | static_cast<std::uint32_t>(rhs));
}

inline constexpr VVMModuleFlag operator&(VVMModuleFlag lhs, VVMModuleFlag rhs) noexcept {
    return static_cast<VVMModuleFlag>(
        static_cast<std::uint32_t>(lhs) & static_cast<std::uint32_t>(rhs));
}

inline constexpr VVMModuleFlag& operator|=(VVMModuleFlag& lhs, VVMModuleFlag rhs) noexcept {
    lhs = lhs | rhs;
    return lhs;
}

struct VVMModuleVersion {
    std::uint16_t major;
    std::uint16_t minor;
    std::uint16_t patch;

    constexpr VVMModuleVersion() noexcept
        : major(0), minor(1), patch(0) {}

    constexpr VVMModuleVersion(
        std::uint16_t major_,
        std::uint16_t minor_,
        std::uint16_t patch_) noexcept
        : major(major_), minor(minor_), patch(patch_) {}
};

struct VVMModuleDependency {
    std::string module_name;
    VVMModuleVersion minimum_version;
    bool required;

    VVMModuleDependency()
        : module_name(), minimum_version(), required(true) {}

    explicit VVMModuleDependency(std::string name)
        : module_name(std::move(name)), minimum_version(), required(true) {}
};

struct VVMGlobal {
    std::string name;
    std::uint32_t type_index;
    bool is_mutable;
    bool is_exported;
    bool has_initializer;
    std::uint32_t initializer_const_index;

    VVMGlobal()
        : name(),
          type_index(0),
          is_mutable(false),
          is_exported(false),
          has_initializer(false),
          initializer_const_index(0) {}
};

class VVMModule {
public:
    static constexpr std::uint32_t kMagic = 0x564D4F44u; /* VMOD */
    static constexpr std::size_t kInvalidIndex = static_cast<std::size_t>(-1);

    VVMModule();
    explicit VVMModule(std::string module_name);

    const std::string& getName() const noexcept;
    void setName(const std::string& module_name);
    void setName(std::string&& module_name);

    VVMModuleKind getKind() const noexcept;
    void setKind(VVMModuleKind kind) noexcept;

    const VVMModuleVersion& getVersion() const noexcept;
    void setVersion(const VVMModuleVersion& version) noexcept;

    std::uint32_t getFlagsRaw() const noexcept;
    bool hasFlag(VVMModuleFlag flag) const noexcept;
    void addFlag(VVMModuleFlag flag) noexcept;
    void clearFlag(VVMModuleFlag flag) noexcept;
    void setFlags(std::uint32_t flags) noexcept;

    const std::string& getSourceModuleName() const noexcept;
    void setSourceModuleName(const std::string& name);
    void setSourceModuleName(std::string&& name);

    const std::string& getEntryFunctionName() const noexcept;
    void setEntryFunctionName(const std::string& name);
    void setEntryFunctionName(std::string&& name);
    bool hasEntryFunctionName() const noexcept;

    VVMConstPool& constPool() noexcept;
    const VVMConstPool& constPool() const noexcept;

    VVMImportTable& imports() noexcept;
    const VVMImportTable& imports() const noexcept;

    VVMExportTable& exports() noexcept;
    const VVMExportTable& exports() const noexcept;

    std::vector<VVMType>& types() noexcept;
    const std::vector<VVMType>& types() const noexcept;

    std::vector<VVMFunction>& functions() noexcept;
    const std::vector<VVMFunction>& functions() const noexcept;

    std::vector<VVMGlobal>& globals() noexcept;
    const std::vector<VVMGlobal>& globals() const noexcept;

    std::vector<VVMModuleDependency>& dependencies() noexcept;
    const std::vector<VVMModuleDependency>& dependencies() const noexcept;

    std::size_t addType(const VVMType& type);
    std::size_t addType(VVMType&& type);

    std::size_t addFunction(const VVMFunction& function);
    std::size_t addFunction(VVMFunction&& function);

    std::size_t addGlobal(const VVMGlobal& global);
    std::size_t addGlobal(VVMGlobal&& global);

    std::size_t addDependency(const VVMModuleDependency& dependency);
    std::size_t addDependency(VVMModuleDependency&& dependency);

    bool empty() const noexcept;

    std::size_t getTypeCount() const noexcept;
    std::size_t getFunctionCount() const noexcept;
    std::size_t getGlobalCount() const noexcept;
    std::size_t getDependencyCount() const noexcept;

    VVMFunction* findFunctionByName(const std::string& name) noexcept;
    const VVMFunction* findFunctionByName(const std::string& name) const noexcept;

    VVMGlobal* findGlobalByName(const std::string& name) noexcept;
    const VVMGlobal* findGlobalByName(const std::string& name) const noexcept;

    std::size_t findFunctionIndexByName(const std::string& name) const noexcept;
    std::size_t findGlobalIndexByName(const std::string& name) const noexcept;

    void clear();
    bool isWellFormed() const noexcept;

private:
    std::string name_;
    VVMModuleKind kind_;
    VVMModuleVersion version_;
    std::uint32_t flags_;
    std::string source_module_name_;
    std::string entry_function_name_;

    VVMConstPool const_pool_;
    VVMImportTable import_table_;
    VVMExportTable export_table_;
    std::vector<VVMType> types_;
    std::vector<VVMFunction> functions_;
    std::vector<VVMGlobal> globals_;
    std::vector<VVMModuleDependency> dependencies_;
};

} /* namespace vvm */
} /* namespace veyra */

#endif /* VEYRA_VVM_VVMMODULE_H */