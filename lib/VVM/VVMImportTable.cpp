/* Copyright (C) Rajdeep Chatterjee / SalesAutoMate(TM), 2025-2026 */

#include "veyra/VVM/VVMImportTable.h"

namespace veyra {
namespace vvm {

/* ========================================================================= */
/* Constructor                                                               */
/* ========================================================================= */

VVMImportTable::VVMImportTable() = default;

/* ========================================================================= */
/* Accessors                                                                 */
/* ========================================================================= */

std::vector<VVMImportEntry>& VVMImportTable::entries() noexcept {
    return entries_;
}

const std::vector<VVMImportEntry>& VVMImportTable::entries() const noexcept {
    return entries_;
}

/* ========================================================================= */
/* Add operations                                                            */
/* ========================================================================= */

std::size_t VVMImportTable::add(const VVMImportEntry& entry) {
    entries_.push_back(entry);
    return entries_.size() - 1;
}

std::size_t VVMImportTable::add(VVMImportEntry&& entry) {
    entries_.push_back(std::move(entry));
    return entries_.size() - 1;
}

std::size_t VVMImportTable::addFunctionImport(
    const std::string& module_name,
    const std::string& symbol_name,
    std::uint32_t type_index) {

    VVMImportEntry entry(module_name, symbol_name, VVMImportKind::Function, type_index);
    return add(std::move(entry));
}

std::size_t VVMImportTable::addGlobalImport(
    const std::string& module_name,
    const std::string& symbol_name,
    std::uint32_t type_index) {

    VVMImportEntry entry(module_name, symbol_name, VVMImportKind::Global, type_index);
    return add(std::move(entry));
}

std::size_t VVMImportTable::addTypeImport(
    const std::string& module_name,
    const std::string& symbol_name,
    std::uint32_t type_index) {

    VVMImportEntry entry(module_name, symbol_name, VVMImportKind::Type, type_index);
    return add(std::move(entry));
}

std::size_t VVMImportTable::addModuleImport(
    const std::string& module_name,
    const std::string& symbol_name) {

    VVMImportEntry entry(module_name, symbol_name, VVMImportKind::Module, 0);
    return add(std::move(entry));
}

/* ========================================================================= */
/* Lookup                                                                    */
/* ========================================================================= */

VVMImportEntry* VVMImportTable::get(std::size_t index) noexcept {
    if (index >= entries_.size()) {
        return nullptr;
    }
    return &entries_[index];
}

const VVMImportEntry* VVMImportTable::get(std::size_t index) const noexcept {
    if (index >= entries_.size()) {
        return nullptr;
    }
    return &entries_[index];
}

VVMImportEntry* VVMImportTable::find(
    const std::string& module_name,
    const std::string& symbol_name,
    VVMImportKind kind) noexcept {

    for (auto& entry : entries_) {
        if (entry.kind == kind &&
            entry.module_name == module_name &&
            entry.symbol_name == symbol_name) {
            return &entry;
        }
    }
    return nullptr;
}

const VVMImportEntry* VVMImportTable::find(
    const std::string& module_name,
    const std::string& symbol_name,
    VVMImportKind kind) const noexcept {

    for (const auto& entry : entries_) {
        if (entry.kind == kind &&
            entry.module_name == module_name &&
            entry.symbol_name == symbol_name) {
            return &entry;
        }
    }
    return nullptr;
}

std::size_t VVMImportTable::findIndex(
    const std::string& module_name,
    const std::string& symbol_name,
    VVMImportKind kind) const noexcept {

    for (std::size_t i = 0; i < entries_.size(); ++i) {
        const auto& entry = entries_[i];
        if (entry.kind == kind &&
            entry.module_name == module_name &&
            entry.symbol_name == symbol_name) {
            return i;
        }
    }
    return kInvalidIndex;
}

/* ========================================================================= */
/* Info                                                                      */
/* ========================================================================= */

std::size_t VVMImportTable::size() const noexcept {
    return entries_.size();
}

bool VVMImportTable::empty() const noexcept {
    return entries_.empty();
}

/* ========================================================================= */
/* Maintenance                                                               */
/* ========================================================================= */

void VVMImportTable::clear() noexcept {
    entries_.clear();
}

bool VVMImportTable::isWellFormed() const noexcept {
    for (const auto& entry : entries_) {
        if (!entry.isWellFormed()) {
            return false;
        }
    }
    return true;
}

} /* namespace vvm */
} /* namespace veyra */