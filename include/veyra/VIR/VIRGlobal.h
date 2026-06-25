#ifndef VEYRA_VIR_VIRGLOBAL_H
#define VEYRA_VIR_VIRGLOBAL_H

/*
* Veyra(TM) Programming Language
* VIR Global
*
* Copyright (C) Rajdeep Chatterjee / SalesAutoMate(TM), 2025-2026
*
* Purpose:
* Commercial-grade global storage node for the Veyra Intermediate
* Representation (VIR).
*
* Design notes:
* - models module-scope constants and mutable globals
* - keeps linkage / visibility / initialization metadata
* - stays backend-neutral
* - suitable for VIR -> VVM / LLVM lowering
*/

#include "veyra/VIR/VIRType.h"
#include "veyra/VIR/VIRValue.h"

#include <cstddef>
#include <cstdint>
#include <string>

namespace veyra {
namespace vir {

/* ========================================================================= */
/* Global linkage */
/* ========================================================================= */

enum class VIRGlobalLinkage : std::uint8_t {
Invalid = 0,
Private,
Internal,
External,
Import
};

/* ========================================================================= */
/* Global storage class */
/* ========================================================================= */

enum class VIRGlobalStorageClass : std::uint8_t {
Invalid = 0,
Constant,
Mutable,
ThreadLocal
};

/* ========================================================================= */
/* Global flags */
/* ========================================================================= */

enum class VIRGlobalFlag : std::uint32_t {
None = 0,
ReadOnly = 1u << 0u,
Exported = 1u << 1u,
Imported = 1u << 2u,
ThreadLocal = 1u << 3u,
HasInitializer = 1u << 4u,
RuntimeManaged = 1u << 5u,
ExternVisible = 1u << 6u
};

inline constexpr VIRGlobalFlag operator|(
VIRGlobalFlag lhs,
VIRGlobalFlag rhs) noexcept {
return static_cast<VIRGlobalFlag>(
static_cast<std::uint32_t>(lhs) |
static_cast<std::uint32_t>(rhs));
}

inline constexpr VIRGlobalFlag operator&(
VIRGlobalFlag lhs,
VIRGlobalFlag rhs) noexcept {
return static_cast<VIRGlobalFlag>(
static_cast<std::uint32_t>(lhs) &
static_cast<std::uint32_t>(rhs));
}

inline constexpr VIRGlobalFlag& operator|=(
VIRGlobalFlag& lhs,
VIRGlobalFlag rhs) noexcept {
lhs = lhs | rhs;
return lhs;
}

inline constexpr VIRGlobalFlag& operator&=(
VIRGlobalFlag& lhs,
VIRGlobalFlag rhs) noexcept {
lhs = lhs & rhs;
return lhs;
}

/* ========================================================================= */
/* Global initializer kind */
/* ========================================================================= */

enum class VIRGlobalInitializerKind : std::uint8_t {
None = 0,
ConstantValue,
ZeroFill,
Aggregate,
SymbolReference
};

/* ========================================================================= */
/* Global descriptor */
/* ========================================================================= */

class VIRGlobal {
public:
VIRGlobal() noexcept;
explicit VIRGlobal(std::string name);
VIRGlobal(
std::string name,
const VIRType* value_type,
VIRGlobalStorageClass storage_class = VIRGlobalStorageClass::Mutable,
VIRGlobalLinkage linkage = VIRGlobalLinkage::Private);

~VIRGlobal();

VIRGlobal(const VIRGlobal&) = delete;
VIRGlobal& operator=(const VIRGlobal&) = delete;

VIRGlobal(VIRGlobal&&) noexcept = default;
VIRGlobal& operator=(VIRGlobal&&) noexcept = default;

const std::string& getName() const noexcept;
void setName(const std::string& name);
void setName(std::string&& name);

const VIRType* getValueType() const noexcept;
void setValueType(const VIRType* value_type) noexcept;

VIRGlobalStorageClass getStorageClass() const noexcept;
void setStorageClass(VIRGlobalStorageClass storage_class) noexcept;

VIRGlobalLinkage getLinkage() const noexcept;
void setLinkage(VIRGlobalLinkage linkage) noexcept;

std::uint32_t getFlags() const noexcept;
void setFlags(std::uint32_t flags) noexcept;
void addFlag(VIRGlobalFlag flag) noexcept;
void clearFlag(VIRGlobalFlag flag) noexcept;
bool hasFlag(VIRGlobalFlag flag) const noexcept;

VIRGlobalInitializerKind getInitializerKind() const noexcept;
void setInitializerKind(VIRGlobalInitializerKind kind) noexcept;

const VIRValue* getInitializer() const noexcept;
void setInitializer(const VIRValue* initializer) noexcept;
void clearInitializer() noexcept;
bool hasInitializer() const noexcept;

std::size_t getAlignment() const noexcept;
void setAlignment(std::size_t alignment) noexcept;

std::size_t getSizeInBytes() const noexcept;
void setSizeInBytes(std::size_t size_in_bytes) noexcept;

std::size_t getAddressSpace() const noexcept;
void setAddressSpace(std::size_t address_space) noexcept;

bool isConstant() const noexcept;
bool isMutable() const noexcept;
bool isThreadLocal() const noexcept;
bool isImported() const noexcept;
bool isExported() const noexcept;
bool isExternVisible() const noexcept;

bool isDeclarationOnly() const noexcept;
bool isDefinition() const noexcept;

bool isWellFormed() const noexcept;
std::string describe() const;

private:
std::string name_;
const VIRType* value_type_;
VIRGlobalStorageClass storage_class_;
VIRGlobalLinkage linkage_;
std::uint32_t flags_;
VIRGlobalInitializerKind initializer_kind_;
const VIRValue* initializer_;
std::size_t alignment_;
std::size_t size_in_bytes_;
std::size_t address_space_;
};

/* ========================================================================= */
/* Validation helpers */
/* ========================================================================= */

constexpr bool isValidVIRGlobalLinkage(VIRGlobalLinkage linkage) noexcept {
switch (linkage) {
case VIRGlobalLinkage::Private:
case VIRGlobalLinkage::Internal:
case VIRGlobalLinkage::External:
case VIRGlobalLinkage::Import:
return true;
default:
return false;
}
}

constexpr bool isValidVIRGlobalStorageClass(
VIRGlobalStorageClass storage_class) noexcept {
switch (storage_class) {
case VIRGlobalStorageClass::Constant:
case VIRGlobalStorageClass::Mutable:
case VIRGlobalStorageClass::ThreadLocal:
return true;
default:
return false;
}
}

constexpr bool isValidVIRGlobalInitializerKind(
VIRGlobalInitializerKind kind) noexcept {
switch (kind) {
case VIRGlobalInitializerKind::None:
case VIRGlobalInitializerKind::ConstantValue:
case VIRGlobalInitializerKind::ZeroFill:
case VIRGlobalInitializerKind::Aggregate:
case VIRGlobalInitializerKind::SymbolReference:
return true;
default:
return false;
}
}

inline constexpr bool isFlagSet(
std::uint32_t flags,
VIRGlobalFlag flag) noexcept {
return (flags & static_cast<std::uint32_t>(flag)) != 0u;
}

/* ========================================================================= */
/* Text helpers */
/* ========================================================================= */

const char* toString(VIRGlobalLinkage linkage) noexcept;
const char* toString(VIRGlobalStorageClass storage_class) noexcept;
const char* toString(VIRGlobalInitializerKind kind) noexcept;

} /* namespace vir */
} /* namespace veyra */

#endif /* VEYRA_VIR_VIRGLOBAL_H */