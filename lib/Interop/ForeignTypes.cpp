#include "veyra/Interop/ForeignTypes.h"

/* Copyright (C) Rajdeep Chatterjee / SalesAutoMate(TM), 2025-2026 */

#include <utility>

namespace veyra {
namespace interop {

/* ========================================================================= */
/* ForeignTypeTable                                                          */
/* ========================================================================= */

ForeignTypeTable::ForeignTypeTable()
    : types_() {}

std::vector<ForeignType>& ForeignTypeTable::types() noexcept {
    return types_;
}

const std::vector<ForeignType>& ForeignTypeTable::types() const noexcept {
    return types_;
}

std::size_t ForeignTypeTable::add(const ForeignType& type) {
    types_.push_back(type);
    return types_.size() - 1u;
}

std::size_t ForeignTypeTable::add(ForeignType&& type) {
    types_.push_back(std::move(type));
    return types_.size() - 1u;
}

std::size_t ForeignTypeTable::findIndex(const std::string& name) const noexcept {
    for (std::size_t i = 0; i < types_.size(); ++i) {
        if (types_[i].name == name) {
            return i;
        }
    }
    return kInvalidIndex;
}

ForeignType* ForeignTypeTable::find(const std::string& name) noexcept {
    const std::size_t idx = findIndex(name);
    if (idx == kInvalidIndex) {
        return nullptr;
    }
    return &types_[idx];
}

const ForeignType* ForeignTypeTable::find(const std::string& name) const noexcept {
    const std::size_t idx = findIndex(name);
    if (idx == kInvalidIndex) {
        return nullptr;
    }
    return &types_[idx];
}

ForeignType* ForeignTypeTable::get(std::size_t index) noexcept {
    if (index >= types_.size()) {
        return nullptr;
    }
    return &types_[index];
}

const ForeignType* ForeignTypeTable::get(std::size_t index) const noexcept {
    if (index >= types_.size()) {
        return nullptr;
    }
    return &types_[index];
}

std::size_t ForeignTypeTable::size() const noexcept {
    return types_.size();
}

bool ForeignTypeTable::empty() const noexcept {
    return types_.empty();
}

void ForeignTypeTable::clear() noexcept {
    types_.clear();
}

bool ForeignTypeTable::isWellFormed() const noexcept {
    for (std::size_t i = 0; i < types_.size(); ++i) {
        if (!interop::isWellFormed(types_[i])) {
            return false;
        }

        for (std::size_t j = i + 1; j < types_.size(); ++j) {
            if (!types_[i].name.empty() &&
                types_[i].name == types_[j].name) {
                return false;
            }
        }
    }
    return true;
}

/* ========================================================================= */
/* Helpers                                                                   */
/* ========================================================================= */

const char* toString(ForeignTypeKind kind) noexcept {
    switch (kind) {
        case ForeignTypeKind::Invalid:  return "invalid";
        case ForeignTypeKind::Void:     return "void";
        case ForeignTypeKind::Scalar:   return "scalar";
        case ForeignTypeKind::Pointer:  return "pointer";
        case ForeignTypeKind::Array:    return "array";
        case ForeignTypeKind::Struct:   return "struct";
        case ForeignTypeKind::Function: return "function";
        case ForeignTypeKind::Opaque:   return "opaque";
        case ForeignTypeKind::String:   return "string";
        default:                        return "unknown";
    }
}

bool isWellFormed(const ForeignType& type) noexcept {
    if (type.kind == ForeignTypeKind::Invalid) {
        return false;
    }

    if (type.alignment == 0) {
        return false;
    }

    switch (type.kind) {
        case ForeignTypeKind::Void:
            return type.size == 0;

        case ForeignTypeKind::Scalar:
            return type.size != 0;

        case ForeignTypeKind::Pointer:
        case ForeignTypeKind::String:
            return type.size != 0;

        case ForeignTypeKind::Array:
            if (type.element_type_index == 0 && type.element_count != 0) {
                return false;
            }
            return type.element_count > 0;

        case ForeignTypeKind::Struct:
            for (const auto& field : type.fields) {
                if (field.name.empty()) {
                    return false;
                }
            }
            return true;

        case ForeignTypeKind::Function:
            return true;

        case ForeignTypeKind::Opaque:
            return true;

        default:
            return false;
    }
}

} /* namespace interop */
} /* namespace veyra */