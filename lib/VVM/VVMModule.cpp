#include "veyra/VVM/VVMModule.h"

/* Copyright (C) Rajdeep Chatterjee / SalesAutoMate(TM), 2025-2026 */

#include <utility>

namespace veyra {
namespace vvm {

VVMModule::VVMModule()
    : name_(),
      kind_(VVMModuleKind::Invalid),
      version_(),
      flags_(static_cast<std::uint32_t>(VVMModuleFlag::None)),
      source_module_name_(),
      entry_function_name_(),
      const_pool_(),
      import_table_(),
      export_table_(),
      types_(),
      functions_(),
      globals_(),
      dependencies_() {}

VVMModule::VVMModule(std::string module_name)
    : name_(std::move(module_name)),
      kind_(VVMModuleKind::Library),
      version_(),
      flags_(static_cast<std::uint32_t>(VVMModuleFlag::None)),
      source_module_name_(),
      entry_function_name_(),
      const_pool_(),
      import_table_(),
      export_table_(),
      types_(),
      functions_(),
      globals_(),
      dependencies_() {}

const std::string& VVMModule::getName() const noexcept {
    return name_;
}

void VVMModule::setName(const std::string& module_name) {
    name_ = module_name;
}

void VVMModule::setName(std::string&& module_name) {
    name_ = std::move(module_name);
}

VVMModuleKind VVMModule::getKind() const noexcept {
    return kind_;
}

void VVMModule::setKind(VVMModuleKind kind) noexcept {
    kind_ = kind;
}

const VVMModuleVersion& VVMModule::getVersion() const noexcept {
    return version_;
}

void VVMModule::setVersion(const VVMModuleVersion& version) noexcept {
    version_ = version;
}

std::uint32_t VVMModule::getFlagsRaw() const noexcept {
    return flags_;
}

bool VVMModule::hasFlag(VVMModuleFlag flag) const noexcept {
    const std::uint32_t mask = static_cast<std::uint32_t>(flag);
    return (flags_ & mask) == mask;
}

void VVMModule::addFlag(VVMModuleFlag flag) noexcept {
    flags_ |= static_cast<std::uint32_t>(flag);
}

void VVMModule::clearFlag(VVMModuleFlag flag) noexcept {
    flags_ &= ~static_cast<std::uint32_t>(flag);
}

void VVMModule::setFlags(std::uint32_t flags) noexcept {
    flags_ = flags;
}

const std::string& VVMModule::getSourceModuleName() const noexcept {
    return source_module_name_;
}

void VVMModule::setSourceModuleName(const std::string& name) {
    source_module_name_ = name;
}

void VVMModule::setSourceModuleName(std::string&& name) {
    source_module_name_ = std::move(name);
}

const std::string& VVMModule::getEntryFunctionName() const noexcept {
    return entry_function_name_;
}

void VVMModule::setEntryFunctionName(const std::string& name) {
    entry_function_name_ = name;
    if (!entry_function_name_.empty()) {
        addFlag(VVMModuleFlag::HasEntryPoint);
    } else {
        clearFlag(VVMModuleFlag::HasEntryPoint);
    }
}

void VVMModule::setEntryFunctionName(std::string&& name) {
    entry_function_name_ = std::move(name);
    if (!entry_function_name_.empty()) {
        addFlag(VVMModuleFlag::HasEntryPoint);
    } else {
        clearFlag(VVMModuleFlag::HasEntryPoint);
    }
}

bool VVMModule::hasEntryFunctionName() const noexcept {
    return !entry_function_name_.empty();
}

VVMConstPool& VVMModule::constPool() noexcept {
    return const_pool_;
}

const VVMConstPool& VVMModule::constPool() const noexcept {
    return const_pool_;
}

VVMImportTable& VVMModule::imports() noexcept {
    return import_table_;
}

const VVMImportTable& VVMModule::imports() const noexcept {
    return import_table_;
}

VVMExportTable& VVMModule::exports() noexcept {
    return export_table_;
}

const VVMExportTable& VVMModule::exports() const noexcept {
    return export_table_;
}

std::vector<VVMType>& VVMModule::types() noexcept {
    return types_;
}

const std::vector<VVMType>& VVMModule::types() const noexcept {
    return types_;
}

std::vector<VVMFunction>& VVMModule::functions() noexcept {
    return functions_;
}

const std::vector<VVMFunction>& VVMModule::functions() const noexcept {
    return functions_;
}

std::vector<VVMGlobal>& VVMModule::globals() noexcept {
    return globals_;
}

const std::vector<VVMGlobal>& VVMModule::globals() const noexcept {
    return globals_;
}

std::vector<VVMModuleDependency>& VVMModule::dependencies() noexcept {
    return dependencies_;
}

const std::vector<VVMModuleDependency>& VVMModule::dependencies() const noexcept {
    return dependencies_;
}

std::size_t VVMModule::addType(const VVMType& type) {
    types_.push_back(type);
    return types_.size() - 1u;
}

std::size_t VVMModule::addType(VVMType&& type) {
    types_.push_back(std::move(type));
    return types_.size() - 1u;
}

std::size_t VVMModule::addFunction(const VVMFunction& function) {
    functions_.push_back(function);
    return functions_.size() - 1u;
}

std::size_t VVMModule::addFunction(VVMFunction&& function) {
    functions_.push_back(std::move(function));
    return functions_.size() - 1u;
}

std::size_t VVMModule::addGlobal(const VVMGlobal& global) {
    globals_.push_back(global);
    return globals_.size() - 1u;
}

std::size_t VVMModule::addGlobal(VVMGlobal&& global) {
    globals_.push_back(std::move(global));
    return globals_.size() - 1u;
}

std::size_t VVMModule::addDependency(const VVMModuleDependency& dependency) {
    dependencies_.push_back(dependency);
    return dependencies_.size() - 1u;
}

std::size_t VVMModule::addDependency(VVMModuleDependency&& dependency) {
    dependencies_.push_back(std::move(dependency));
    return dependencies_.size() - 1u;
}

bool VVMModule::empty() const noexcept {
    return name_.empty() &&
           types_.empty() &&
           functions_.empty() &&
           globals_.empty() &&
           dependencies_.empty();
}

std::size_t VVMModule::getTypeCount() const noexcept {
    return types_.size();
}

std::size_t VVMModule::getFunctionCount() const noexcept {
    return functions_.size();
}

std::size_t VVMModule::getGlobalCount() const noexcept {
    return globals_.size();
}

std::size_t VVMModule::getDependencyCount() const noexcept {
    return dependencies_.size();
}

VVMFunction* VVMModule::findFunctionByName(const std::string& name) noexcept {
    const std::size_t index = findFunctionIndexByName(name);
    if (index == kInvalidIndex) {
        return nullptr;
    }
    return &functions_[index];
}

const VVMFunction* VVMModule::findFunctionByName(const std::string& name) const noexcept {
    const std::size_t index = findFunctionIndexByName(name);
    if (index == kInvalidIndex) {
        return nullptr;
    }
    return &functions_[index];
}

VVMGlobal* VVMModule::findGlobalByName(const std::string& name) noexcept {
    const std::size_t index = findGlobalIndexByName(name);
    if (index == kInvalidIndex) {
        return nullptr;
    }
    return &globals_[index];
}

const VVMGlobal* VVMModule::findGlobalByName(const std::string& name) const noexcept {
    const std::size_t index = findGlobalIndexByName(name);
    if (index == kInvalidIndex) {
        return nullptr;
    }
    return &globals_[index];
}

std::size_t VVMModule::findFunctionIndexByName(const std::string& name) const noexcept {
    for (std::size_t i = 0; i < functions_.size(); ++i) {
        if (functions_[i].getName() == name) {
            return i;
        }
    }
    return kInvalidIndex;
}

std::size_t VVMModule::findGlobalIndexByName(const std::string& name) const noexcept {
    for (std::size_t i = 0; i < globals_.size(); ++i) {
        if (globals_[i].name == name) {
            return i;
        }
    }
    return kInvalidIndex;
}

void VVMModule::clear() {
    name_.clear();
    kind_ = VVMModuleKind::Invalid;
    version_ = VVMModuleVersion{};
    flags_ = static_cast<std::uint32_t>(VVMModuleFlag::None);
    source_module_name_.clear();
    entry_function_name_.clear();

    const_pool_ = VVMConstPool{};
    import_table_ = VVMImportTable{};
    export_table_ = VVMExportTable{};

    types_.clear();
    functions_.clear();
    globals_.clear();
    dependencies_.clear();
}

bool VVMModule::isWellFormed() const noexcept {
    if (kind_ == VVMModuleKind::Invalid) {
        return false;
    }

    if (name_.empty()) {
        return false;
    }

    if (hasFlag(VVMModuleFlag::HasEntryPoint) != hasEntryFunctionName()) {
        return false;
    }

    if (hasEntryFunctionName() && findFunctionByName(entry_function_name_) == nullptr) {
        return false;
    }

    for (std::size_t i = 0; i < globals_.size(); ++i) {
        const VVMGlobal& global = globals_[i];

        if (global.name.empty()) {
            return false;
        }

        if (global.type_index >= types_.size() && !types_.empty()) {
            return false;
        }
    }

    for (std::size_t i = 0; i < dependencies_.size(); ++i) {
        if (dependencies_[i].module_name.empty()) {
            return false;
        }
    }

    for (std::size_t i = 0; i < functions_.size(); ++i) {
        if (functions_[i].getName().empty()) {
            return false;
        }
    }

    return true;
}

} /* namespace vvm */
} /* namespace veyra */