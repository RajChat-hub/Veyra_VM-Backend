#include "veyra/VVM/VVMExportTable.h"

/* Copyright (C) Rajdeep Chatterjee / SalesAutoMate(TM), 2025-2026 */

#include <utility>

namespace veyra {
namespace vvm {

/* ========================================================================= */
/* Constructor                                                               */
/* ========================================================================= */

VVMExportTable::VVMExportTable()
    : entries_() {}

/* ========================================================================= */
/* Accessors                                                                 */
/* ========================================================================= */

std::vector<VVMExportEntry>& VVMExportTable::entries() noexcept {
    return entries_;
}

const std::vector<VVMExportEntry>& VVMExportTable::entries() const noexcept {
    return entries_;
}

/* ========================================================================= */
/* Add operations                                                            */
/* ========================================================================= */

std::size_t VVMExportTable::add(const VVMExportEntry& entry) {
    entries_.push_back(entry);
    return entries_.size() - 1u;
}

std::size_t VVMExportTable::add(VVMExportEntry&& entry) {
    entries_.push_back(std::move(entry));
    return entries_.size() - 1u;
}

std::size_t VVMExportTable::addFunctionExport(
    const std::string& symbol_name,
    std::uint32_t function_index,
    std::uint32_t type_index) {
    VVMExportEntry entry(symbol_name, VVMExportKind::Function, function_index, type_index);
    return add(std::move(entry));
}

std::size_t VVMExportTable::addGlobalExport(
    const std::string& symbol_name,
    std::uint32_t global_index,
    std::uint32_t type_index) {
    VVMExportEntry entry(symbol_name, VVMExportKind::Global, global_index, type_index);
    return add(std::move(entry));
}

std::size_t VVMExportTable::addTypeExport(
    const std::string& symbol_name,
    std::uint32_t type_index) {
    VVMExportEntry entry(symbol_name, VVMExportKind::Type, type_index, type_index);
    return add(std::move(entry));
}

std::size_t VVMExportTable::addModuleExport(
    const std::string& symbol_name,
    std::uint32_t module_index) {
    VVMExportEntry entry(symbol_name, VVMExportKind::Module, module_index, 0);
    return add(std::move(entry));
}

/* ========================================================================= */
/* Lookup                                                                    */
/* ========================================================================= */

VVMExportEntry* VVMExportTable::get(std::size_t index) noexcept {
    if (index >= entries_.size()) {
        return nullptr;
    }
    return &entries_[index];
}

const VVMExportEntry* VVMExportTable::get(std::size_t index) const noexcept {
    if (index >= entries_.size()) {
        return nullptr;
    }
    return &entries_[index];
}

VVMExportEntry* VVMExportTable::find(
    const std::string& symbol_name,
    VVMExportKind kind) noexcept {
    const std::size_t index = findIndex(symbol_name, kind);
    if (index == kInvalidIndex) {
        return nullptr;
    }
    return &entries_[index];
}

const VVMExportEntry* VVMExportTable::find(
    const std::string& symbol_name,
    VVMExportKind kind) const noexcept {
    const std::size_t index = findIndex(symbol_name, kind);
    if (index == kInvalidIndex) {
        return nullptr;
    }
    return &entries_[index];
}

std::size_t VVMExportTable::findIndex(
    const std::string& symbol_name,
    VVMExportKind kind) const noexcept {
    for (std::size_t i = 0; i < entries_.size(); ++i) {
        const VVMExportEntry& entry = entries_[i];
        if (entry.kind == kind && entry.symbol_name == symbol_name) {
            return i;
        }
    }
    return kInvalidIndex;
}

/* ========================================================================= */
/* Capacity / state                                                          */
/* ========================================================================= */

std::size_t VVMExportTable::size() const noexcept {
    return entries_.size();
}

bool VVMExportTable::empty() const noexcept {
    return entries_.empty();
}

/* ========================================================================= */
/* Maintenance                                                               */
/* ========================================================================= */

void VVMExportTable::clear() noexcept {
    entries_.clear();
}

bool VVMExportTable::isWellFormed() const noexcept {
    for (std::size_t i = 0; i < entries_.size(); ++i) {
        const VVMExportEntry& entry = entries_[i];

        if (!entry.isWellFormed()) {
            return false;
        }

        for (std::size_t j = i + 1; j < entries_.size(); ++j) {
            const VVMExportEntry& other = entries_[j];
            if (entry.kind == other.kind && entry.symbol_name == other.symbol_name) {
                return false;
            }
        }
    }

    return true;
}

} /* namespace vvm */
} /* namespace veyra */