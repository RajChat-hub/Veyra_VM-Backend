	
/*
* Veyra(TM) Programming Language
* VIR Global
*
* Copyright (C) Rajdeep Chatterjee / SalesAutoMate(TM), 2025-2026
*/

#include "veyra/VIR/VIRGlobal.h"

#include <sstream>
#include <utility>

namespace veyra {
namespace vir {

/* ========================================================================= */
/* VIRGlobal */
/* ========================================================================= */

VIRGlobal::VIRGlobal() noexcept
: name_(),
value_type_(nullptr),
storage_class_(VIRGlobalStorageClass::Mutable),
linkage_(VIRGlobalLinkage::Private),
flags_(static_cast<std::uint32_t>(VIRGlobalFlag::None)),
initializer_kind_(VIRGlobalInitializerKind::None),
initializer_(nullptr),
alignment_(0u),
size_in_bytes_(0u),
address_space_(0u) {
}

VIRGlobal::VIRGlobal(std::string name)
: name_(std::move(name)),
value_type_(nullptr),
storage_class_(VIRGlobalStorageClass::Mutable),
linkage_(VIRGlobalLinkage::Private),
flags_(static_cast<std::uint32_t>(VIRGlobalFlag::None)),
initializer_kind_(VIRGlobalInitializerKind::None),
initializer_(nullptr),
alignment_(0u),
size_in_bytes_(0u),
address_space_(0u) {
}

VIRGlobal::VIRGlobal(
std::string name,
const VIRType* value_type,
VIRGlobalStorageClass storage_class,
VIRGlobalLinkage linkage)
: name_(std::move(name)),
value_type_(value_type),
storage_class_(storage_class),
linkage_(linkage),
flags_(static_cast<std::uint32_t>(VIRGlobalFlag::None)),
initializer_kind_(VIRGlobalInitializerKind::None),
initializer_(nullptr),
alignment_(0u),
size_in_bytes_(0u),
address_space_(0u) {
if (storage_class_ == VIRGlobalStorageClass::Constant) {
addFlag(VIRGlobalFlag::ReadOnly);
}

if (storage_class_ == VIRGlobalStorageClass::ThreadLocal) {
addFlag(VIRGlobalFlag::ThreadLocal);
}

if (linkage_ == VIRGlobalLinkage::Import) {
addFlag(VIRGlobalFlag::Imported);
} else if (linkage_ == VIRGlobalLinkage::External) {
addFlag(VIRGlobalFlag::ExternVisible);
}
}

VIRGlobal::~VIRGlobal() = default;

const std::string&
VIRGlobal::getName() const noexcept {
return name_;
}

void
VIRGlobal::setName(const std::string& name) {
name_ = name;
}

void
VIRGlobal::setName(std::string&& name) {
name_ = std::move(name);
}

const VIRType*
VIRGlobal::getValueType() const noexcept {
return value_type_;
}

void
VIRGlobal::setValueType(const VIRType* value_type) noexcept {
value_type_ = value_type;
}

VIRGlobalStorageClass
VIRGlobal::getStorageClass() const noexcept {
return storage_class_;
}

void
VIRGlobal::setStorageClass(VIRGlobalStorageClass storage_class) noexcept {
storage_class_ = storage_class;

if (storage_class_ == VIRGlobalStorageClass::Constant) {
addFlag(VIRGlobalFlag::ReadOnly);
clearFlag(VIRGlobalFlag::ThreadLocal);
} else if (storage_class_ == VIRGlobalStorageClass::ThreadLocal) {
addFlag(VIRGlobalFlag::ThreadLocal);
clearFlag(VIRGlobalFlag::ReadOnly);
} else {
clearFlag(VIRGlobalFlag::ReadOnly);
clearFlag(VIRGlobalFlag::ThreadLocal);
}
}

VIRGlobalLinkage
VIRGlobal::getLinkage() const noexcept {
return linkage_;
}

void
VIRGlobal::setLinkage(VIRGlobalLinkage linkage) noexcept {
linkage_ = linkage;

clearFlag(VIRGlobalFlag::Imported);
clearFlag(VIRGlobalFlag::ExternVisible);

if (linkage_ == VIRGlobalLinkage::Import) {
addFlag(VIRGlobalFlag::Imported);
} else if (linkage_ == VIRGlobalLinkage::External) {
addFlag(VIRGlobalFlag::ExternVisible);
}
}

std::uint32_t
VIRGlobal::getFlags() const noexcept {
return flags_;
}

void
VIRGlobal::setFlags(std::uint32_t flags) noexcept {
flags_ = flags;
}

void
VIRGlobal::addFlag(VIRGlobalFlag flag) noexcept {
flags_ |= static_cast<std::uint32_t>(flag);
}

void
VIRGlobal::clearFlag(VIRGlobalFlag flag) noexcept {
flags_ &= ~static_cast<std::uint32_t>(flag);
}

bool
VIRGlobal::hasFlag(VIRGlobalFlag flag) const noexcept {
return isFlagSet(flags_, flag);
}

VIRGlobalInitializerKind
VIRGlobal::getInitializerKind() const noexcept {
return initializer_kind_;
}

void
VIRGlobal::setInitializerKind(VIRGlobalInitializerKind kind) noexcept {
initializer_kind_ = kind;

if (initializer_kind_ == VIRGlobalInitializerKind::None) {
initializer_ = nullptr;
clearFlag(VIRGlobalFlag::HasInitializer);
}
}

const VIRValue*
VIRGlobal::getInitializer() const noexcept {
return initializer_;
}

void
VIRGlobal::setInitializer(const VIRValue* initializer) noexcept {
initializer_ = initializer;

if (initializer_ != nullptr) {
if (initializer_kind_ == VIRGlobalInitializerKind::None) {
initializer_kind_ = VIRGlobalInitializerKind::ConstantValue;
}
addFlag(VIRGlobalFlag::HasInitializer);
} else {
initializer_kind_ = VIRGlobalInitializerKind::None;
clearFlag(VIRGlobalFlag::HasInitializer);
}
}

void
VIRGlobal::clearInitializer() noexcept {
initializer_ = nullptr;
initializer_kind_ = VIRGlobalInitializerKind::None;
clearFlag(VIRGlobalFlag::HasInitializer);
}

bool
VIRGlobal::hasInitializer() const noexcept {
return initializer_ != nullptr &&
initializer_kind_ != VIRGlobalInitializerKind::None &&
hasFlag(VIRGlobalFlag::HasInitializer);
}

std::size_t
VIRGlobal::getAlignment() const noexcept {
return alignment_;
}

void
VIRGlobal::setAlignment(std::size_t alignment) noexcept {
alignment_ = alignment;
}

std::size_t
VIRGlobal::getSizeInBytes() const noexcept {
return size_in_bytes_;
}

void
VIRGlobal::setSizeInBytes(std::size_t size_in_bytes) noexcept {
size_in_bytes_ = size_in_bytes;
}

std::size_t
VIRGlobal::getAddressSpace() const noexcept {
return address_space_;
}

void
VIRGlobal::setAddressSpace(std::size_t address_space) noexcept {
address_space_ = address_space;
}

bool
VIRGlobal::isConstant() const noexcept {
return storage_class_ == VIRGlobalStorageClass::Constant ||
hasFlag(VIRGlobalFlag::ReadOnly);
}

bool
VIRGlobal::isMutable() const noexcept {
return storage_class_ == VIRGlobalStorageClass::Mutable;
}

bool
VIRGlobal::isThreadLocal() const noexcept {
return storage_class_ == VIRGlobalStorageClass::ThreadLocal ||
hasFlag(VIRGlobalFlag::ThreadLocal);
}

bool
VIRGlobal::isImported() const noexcept {
return linkage_ == VIRGlobalLinkage::Import ||
hasFlag(VIRGlobalFlag::Imported);
}

bool
VIRGlobal::isExported() const noexcept {
return hasFlag(VIRGlobalFlag::Exported);
}

bool
VIRGlobal::isExternVisible() const noexcept {
return linkage_ == VIRGlobalLinkage::External ||
hasFlag(VIRGlobalFlag::ExternVisible);
}

bool
VIRGlobal::isDeclarationOnly() const noexcept {
return isImported() || !hasInitializer();
}

bool
VIRGlobal::isDefinition() const noexcept {
return !isDeclarationOnly();
}

bool
VIRGlobal::isWellFormed() const noexcept {
if (name_.empty()) {
return false;
}

if (value_type_ == nullptr) {
return false;
}

if (!isValidVIRGlobalLinkage(linkage_)) {
return false;
}

if (!isValidVIRGlobalStorageClass(storage_class_)) {
return false;
}

if (!isValidVIRGlobalInitializerKind(initializer_kind_)) {
return false;
}

if (alignment_ == 0u && size_in_bytes_ != 0u) {
return false;
}

if (initializer_kind_ == VIRGlobalInitializerKind::None &&
initializer_ != nullptr) {
return false;
}

if (initializer_kind_ != VIRGlobalInitializerKind::None &&
initializer_ == nullptr) {
return false;
}

if (isImported() && hasInitializer()) {
return false;
}

return true;
}

std::string
VIRGlobal::describe() const {
std::ostringstream out;
out << "VIRGlobal(";
out << "name=" << name_;
out << ", linkage=" << toString(linkage_);
out << ", storage=" << toString(storage_class_);
out << ", init=" << toString(initializer_kind_);
out << ", size=" << size_in_bytes_;
out << ", align=" << alignment_;
out << ", addrspace=" << address_space_;
out << ", flags=0x" << std::hex << flags_ << std::dec;
out << ")";
return out.str();
}

/* ========================================================================= */
/* Text helpers */
/* ========================================================================= */

const char*
toString(VIRGlobalLinkage linkage) noexcept {
switch (linkage) {
case VIRGlobalLinkage::Private:
return "private";
case VIRGlobalLinkage::Internal:
return "internal";
case VIRGlobalLinkage::External:
return "external";
case VIRGlobalLinkage::Import:
return "import";
default:
return "invalid";
}
}

const char*
toString(VIRGlobalStorageClass storage_class) noexcept {
switch (storage_class) {
case VIRGlobalStorageClass::Constant:
return "constant";
case VIRGlobalStorageClass::Mutable:
return "mutable";
case VIRGlobalStorageClass::ThreadLocal:
return "thread_local";
default:
return "invalid";
}
}

const char*
toString(VIRGlobalInitializerKind kind) noexcept {
switch (kind) {
case VIRGlobalInitializerKind::None:
return "none";
case VIRGlobalInitializerKind::ConstantValue:
return "constant_value";
case VIRGlobalInitializerKind::ZeroFill:
return "zero_fill";
case VIRGlobalInitializerKind::Aggregate:
return "aggregate";
case VIRGlobalInitializerKind::SymbolReference:
return "symbol_reference";
default:
return "invalid";
}
}

} /* namespace vir */
} /* namespace veyra */