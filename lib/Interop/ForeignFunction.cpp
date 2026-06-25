#include "veyra/Interop/ForeignFunction.h"

/* Copyright (C) Rajdeep Chatterjee / SalesAutoMate(TM), 2025-2026 */

#include <utility>

namespace veyra {
namespace interop {

/* ========================================================================= */
/* Free helpers                                                              */
/* ========================================================================= */

const char* toString(ForeignFunctionKind kind) noexcept {
    switch (kind) {
        case ForeignFunctionKind::Invalid:          return "invalid";
        case ForeignFunctionKind::Native:           return "native";
        case ForeignFunctionKind::HostService:      return "host-service";
        case ForeignFunctionKind::RuntimeIntrinsic: return "runtime-intrinsic";
        default:                                    return "unknown";
    }
}

const char* toString(ForeignFunctionABI abi) noexcept {
    switch (abi) {
        case ForeignFunctionABI::Invalid:   return "invalid";
        case ForeignFunctionABI::CDecl:     return "cdecl";
        case ForeignFunctionABI::StdCall:   return "stdcall";
        case ForeignFunctionABI::FastCall:  return "fastcall";
        case ForeignFunctionABI::VeyraHost: return "veyra-host";
        default:                            return "unknown";
    }
}

const char* toString(ForeignValueKind kind) noexcept {
    switch (kind) {
        case ForeignValueKind::Invalid: return "invalid";
        case ForeignValueKind::Void:    return "void";
        case ForeignValueKind::Bool:    return "bool";
        case ForeignValueKind::I8:      return "i8";
        case ForeignValueKind::I16:     return "i16";
        case ForeignValueKind::I32:     return "i32";
        case ForeignValueKind::I64:     return "i64";
        case ForeignValueKind::U8:      return "u8";
        case ForeignValueKind::U16:     return "u16";
        case ForeignValueKind::U32:     return "u32";
        case ForeignValueKind::U64:     return "u64";
        case ForeignValueKind::F32:     return "f32";
        case ForeignValueKind::F64:     return "f64";
        case ForeignValueKind::Pointer: return "pointer";
        case ForeignValueKind::String:  return "string";
        case ForeignValueKind::Handle:  return "handle";
        default:                        return "unknown";
    }
}

bool isWellFormed(const ForeignValueType& type) noexcept {
    switch (type.kind) {
        case ForeignValueKind::Invalid:
            return false;

        case ForeignValueKind::Void:
            return type.size == 0 && type.alignment >= 1;

        case ForeignValueKind::Bool:
        case ForeignValueKind::I8:
        case ForeignValueKind::U8:
            return type.size == 1 && type.alignment >= 1;

        case ForeignValueKind::I16:
        case ForeignValueKind::U16:
            return type.size == 2 && type.alignment >= 1;

        case ForeignValueKind::I32:
        case ForeignValueKind::U32:
        case ForeignValueKind::F32:
            return type.size == 4 && type.alignment >= 1;

        case ForeignValueKind::I64:
        case ForeignValueKind::U64:
        case ForeignValueKind::F64:
            return type.size == 8 && type.alignment >= 1;

        case ForeignValueKind::Pointer:
        case ForeignValueKind::String:
        case ForeignValueKind::Handle:
            return type.size != 0 && type.alignment >= 1;

        default:
            return false;
    }
}

/* ========================================================================= */
/* ForeignFunction                                                           */
/* ========================================================================= */

ForeignFunction::ForeignFunction()
    : name_(),
      module_name_(),
      kind_(ForeignFunctionKind::Invalid),
      abi_(ForeignFunctionABI::Invalid),
      flags_(static_cast<std::uint32_t>(ForeignFunctionFlag::None)),
      address_or_handle_(0),
      return_type_(),
      parameters_() {}

ForeignFunction::ForeignFunction(std::string name)
    : name_(std::move(name)),
      module_name_(),
      kind_(ForeignFunctionKind::Invalid),
      abi_(ForeignFunctionABI::Invalid),
      flags_(static_cast<std::uint32_t>(ForeignFunctionFlag::None)),
      address_or_handle_(0),
      return_type_(),
      parameters_() {}

const std::string& ForeignFunction::getName() const noexcept {
    return name_;
}

void ForeignFunction::setName(const std::string& name) {
    name_ = name;
}

void ForeignFunction::setName(std::string&& name) {
    name_ = std::move(name);
}

const std::string& ForeignFunction::getModuleName() const noexcept {
    return module_name_;
}

void ForeignFunction::setModuleName(const std::string& module_name) {
    module_name_ = module_name;
}

void ForeignFunction::setModuleName(std::string&& module_name) {
    module_name_ = std::move(module_name);
}

ForeignFunctionKind ForeignFunction::getKind() const noexcept {
    return kind_;
}

void ForeignFunction::setKind(ForeignFunctionKind kind) noexcept {
    kind_ = kind;
}

ForeignFunctionABI ForeignFunction::getABI() const noexcept {
    return abi_;
}

void ForeignFunction::setABI(ForeignFunctionABI abi) noexcept {
    abi_ = abi;
}

std::uint32_t ForeignFunction::getFlagsRaw() const noexcept {
    return flags_;
}

bool ForeignFunction::hasFlag(ForeignFunctionFlag flag) const noexcept {
    return (flags_ & static_cast<std::uint32_t>(flag)) != 0;
}

void ForeignFunction::addFlag(ForeignFunctionFlag flag) noexcept {
    flags_ |= static_cast<std::uint32_t>(flag);
}

void ForeignFunction::clearFlag(ForeignFunctionFlag flag) noexcept {
    flags_ &= ~static_cast<std::uint32_t>(flag);
}

void ForeignFunction::setFlags(std::uint32_t flags) noexcept {
    flags_ = flags;
}

std::uint64_t ForeignFunction::getAddressOrHandle() const noexcept {
    return address_or_handle_;
}

void ForeignFunction::setAddressOrHandle(std::uint64_t value) noexcept {
    address_or_handle_ = value;
}

const ForeignValueType& ForeignFunction::getReturnType() const noexcept {
    return return_type_;
}

void ForeignFunction::setReturnType(const ForeignValueType& return_type) noexcept {
    return_type_ = return_type;
}

std::vector<ForeignFunctionParameter>& ForeignFunction::parameters() noexcept {
    return parameters_;
}

const std::vector<ForeignFunctionParameter>& ForeignFunction::parameters() const noexcept {
    return parameters_;
}

std::size_t ForeignFunction::addParameter(const ForeignFunctionParameter& parameter) {
    parameters_.push_back(parameter);
    return parameters_.size() - 1u;
}

std::size_t ForeignFunction::addParameter(ForeignFunctionParameter&& parameter) {
    parameters_.push_back(std::move(parameter));
    return parameters_.size() - 1u;
}

std::size_t ForeignFunction::getParameterCount() const noexcept {
    return parameters_.size();
}

bool ForeignFunction::isVariadic() const noexcept {
    return hasFlag(ForeignFunctionFlag::Variadic);
}

bool ForeignFunction::isResolved() const noexcept {
    return hasFlag(ForeignFunctionFlag::Resolved);
}

void ForeignFunction::clearParameters() noexcept {
    parameters_.clear();
}

void ForeignFunction::clear() {
    name_.clear();
    module_name_.clear();
    kind_ = ForeignFunctionKind::Invalid;
    abi_ = ForeignFunctionABI::Invalid;
    flags_ = static_cast<std::uint32_t>(ForeignFunctionFlag::None);
    address_or_handle_ = 0;
    return_type_ = ForeignValueType{};
    parameters_.clear();
}

bool ForeignFunction::isWellFormed() const noexcept {
    if (name_.empty()) {
        return false;
    }

    if (kind_ == ForeignFunctionKind::Invalid) {
        return false;
    }

    if (abi_ == ForeignFunctionABI::Invalid) {
        return false;
    }

    if (!
        veyra::interop::isWellFormed(return_type_)) {                       
        return false;
    }

    for (std::size_t i = 0; i < parameters_.size(); ++i) {
        const ForeignFunctionParameter& param = parameters_[i];

        if (param.name.empty()) {
            return false;
        }

        if (!
            veyra::interop::isWellFormed(param.type)) {
            return false;
        }
    }

    /*
     * Resolved/native-like foreign functions should carry a target address
     * or host handle once marked as resolved.
     */
    if (isResolved() && address_or_handle_ == 0) {
        return false;
    }

    return true;
}

} /* namespace interop */
} /* namespace veyra */