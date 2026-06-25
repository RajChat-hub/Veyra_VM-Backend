#include "veyra/Interop/HostBinding.h"

/* Copyright (C) Rajdeep Chatterjee / SalesAutoMate(TM), 2025-2026 */

#include <utility>

namespace veyra {
namespace interop {

/* ========================================================================= */
/* HostBindingTable                                                          */
/* ========================================================================= */

HostBindingTable::HostBindingTable()
    : entries_() {}

std::vector<HostBindingEntry>& HostBindingTable::entries() noexcept {
    return entries_;
}

const std::vector<HostBindingEntry>& HostBindingTable::entries() const noexcept {
    return entries_;
}

std::size_t HostBindingTable::add(const HostBindingEntry& entry) {
    entries_.push_back(entry);
    return entries_.size() - 1u;
}

std::size_t HostBindingTable::add(HostBindingEntry&& entry) {
    entries_.push_back(std::move(entry));
    return entries_.size() - 1u;
}

std::size_t HostBindingTable::addFunctionBinding(
    const std::string& module_name,
    const std::string& symbol_name,
    std::uint64_t address,
    std::uint32_t type_index) {
    HostBindingEntry entry;
    entry.kind = HostBindingKind::Function;
    entry.module_name = module_name;
    entry.symbol_name = symbol_name;
    entry.address_or_handle = address;
    entry.type_index = type_index;
    entry.addFlag(HostBindingFlag::Required);
    return add(std::move(entry));
}

std::size_t HostBindingTable::addGlobalBinding(
    const std::string& module_name,
    const std::string& symbol_name,
    std::uint64_t address,
    std::uint32_t type_index) {
    HostBindingEntry entry;
    entry.kind = HostBindingKind::Global;
    entry.module_name = module_name;
    entry.symbol_name = symbol_name;
    entry.address_or_handle = address;
    entry.type_index = type_index;
    entry.addFlag(HostBindingFlag::Required);
    return add(std::move(entry));
}

std::size_t HostBindingTable::addServiceBinding(
    const std::string& module_name,
    const std::string& symbol_name,
    std::uint64_t handle,
    std::uint32_t type_index) {
    HostBindingEntry entry;
    entry.kind = HostBindingKind::Service;
    entry.module_name = module_name;
    entry.symbol_name = symbol_name;
    entry.address_or_handle = handle;
    entry.type_index = type_index;
    entry.addFlag(HostBindingFlag::Required);
    return add(std::move(entry));
}

HostBindingEntry* HostBindingTable::get(std::size_t index) noexcept {
    if (index >= entries_.size()) {
        return nullptr;
    }
    return &entries_[index];
}

const HostBindingEntry* HostBindingTable::get(std::size_t index) const noexcept {
    if (index >= entries_.size()) {
        return nullptr;
    }
    return &entries_[index];
}

HostBindingEntry* HostBindingTable::find(
    const std::string& module_name,
    const std::string& symbol_name) noexcept {
    const std::size_t index = findIndex(module_name, symbol_name);
    return index == kInvalidIndex ? nullptr : &entries_[index];
}

const HostBindingEntry* HostBindingTable::find(
    const std::string& module_name,
    const std::string& symbol_name) const noexcept {
    const std::size_t index = findIndex(module_name, symbol_name);
    return index == kInvalidIndex ? nullptr : &entries_[index];
}

std::size_t HostBindingTable::findIndex(
    const std::string& module_name,
    const std::string& symbol_name) const noexcept {
    for (std::size_t i = 0; i < entries_.size(); ++i) {
        if (entries_[i].module_name == module_name &&
            entries_[i].symbol_name == symbol_name) {
            return i;
        }
    }
    return kInvalidIndex;
}

std::size_t HostBindingTable::size() const noexcept {
    return entries_.size();
}

bool HostBindingTable::empty() const noexcept {
    return entries_.empty();
}

void HostBindingTable::clear() noexcept {
    entries_.clear();
}

bool HostBindingTable::isWellFormed() const noexcept {
    for (std::size_t i = 0; i < entries_.size(); ++i) {
        if (!interop::isWellFormed(entries_[i])) {
            return false;
        }

        for (std::size_t j = i + 1; j < entries_.size(); ++j) {
            if (entries_[i].module_name == entries_[j].module_name &&
                entries_[i].symbol_name == entries_[j].symbol_name) {
                return false;
            }
        }
    }
    return true;
}

/* ========================================================================= */
/* HostBindingContext                                                        */
/* ========================================================================= */

HostBindingContext::HostBindingContext()
    : table_() {}

HostBindingTable& HostBindingContext::table() noexcept {
    return table_;
}

const HostBindingTable& HostBindingContext::table() const noexcept {
    return table_;
}

void HostBindingContext::clear() noexcept {
    table_.clear();
}

bool HostBindingContext::hasBinding(
    const std::string& module_name,
    const std::string& symbol_name) const noexcept {
    return table_.find(module_name, symbol_name) != nullptr;
}

HostBindingEntry* HostBindingContext::resolve(
    const std::string& module_name,
    const std::string& symbol_name) noexcept {
    return table_.find(module_name, symbol_name);
}

const HostBindingEntry* HostBindingContext::resolve(
    const std::string& module_name,
    const std::string& symbol_name) const noexcept {
    return table_.find(module_name, symbol_name);
}

bool HostBindingContext::isWellFormed() const noexcept {
    return table_.isWellFormed();
}

/* ========================================================================= */
/* Helpers                                                                   */
/* ========================================================================= */

const char* toString(HostBindingKind kind) noexcept {
    switch (kind) {
        case HostBindingKind::Invalid:  return "invalid";
        case HostBindingKind::Function: return "function";
        case HostBindingKind::Global:   return "global";
        case HostBindingKind::Type:     return "type";
        case HostBindingKind::Service:  return "service";
        default:                        return "unknown";
    }
}

bool isWellFormed(const HostBindingEntry& entry) noexcept {
    if (entry.kind == HostBindingKind::Invalid) {
        return false;
    }

    if (entry.module_name.empty() || entry.symbol_name.empty()) {
        return false;
    }

    switch (entry.kind) {
        case HostBindingKind::Function:
        case HostBindingKind::Global:
        case HostBindingKind::Service:
            if (entry.address_or_handle == 0) {
                return false;
            }
            break;

        case HostBindingKind::Type:
            break;

        case HostBindingKind::Invalid:
        default:
            return false;
    }

    return true;
}

} /* namespace interop */
} /* namespace veyra */