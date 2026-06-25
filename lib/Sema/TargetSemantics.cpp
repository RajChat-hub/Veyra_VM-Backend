	
/*
* Veyra(TM) Programming Language
* Sema Target Semantics
*
* Copyright (C) Rajdeep Chatterjee / SalesAutoMate(TM), 2025-2026
*/

#include "veyra/Sema/TargetSemantics.h"

#include <algorithm>
#include <limits>
#include <sstream>

namespace veyra {
namespace sema {

/* ========================================================================= */
/* TargetSemantics */
/* ========================================================================= */

TargetSemantics::TargetSemantics() noexcept
: config_() {
}

TargetSemantics::TargetSemantics(TargetSemanticConfig config) noexcept
: config_(config) {
}

const TargetSemanticConfig&
TargetSemantics::getConfig() const noexcept {
return config_;
}

void
TargetSemantics::setConfig(const TargetSemanticConfig& config) noexcept {
config_ = config;
}

bool
TargetSemantics::isValid() const noexcept {
return isWellFormed(config_);
}

TargetArchitecture
TargetSemantics::getArchitecture() const noexcept {
return config_.architecture;
}

TargetOperatingSystem
TargetSemantics::getOperatingSystem() const noexcept {
return config_.operating_system;
}

TargetEnvironment
TargetSemantics::getEnvironment() const noexcept {
return config_.environment;
}

TargetEndianness
TargetSemantics::getEndianness() const noexcept {
return config_.endianness;
}

TargetObjectFormat
TargetSemantics::getObjectFormat() const noexcept {
return config_.object_format;
}

TargetABIKind
TargetSemantics::getABIKind() const noexcept {
return config_.abi_kind;
}

TargetCallingConvention
TargetSemantics::getDefaultCallingConvention() const noexcept {
return config_.default_calling_convention;
}

TargetPointerWidth
TargetSemantics::getPointerWidth() const noexcept {
return config_.pointer_width;
}

std::size_t
TargetSemantics::getPointerSize() const noexcept {
return config_.pointer_size;
}

std::size_t
TargetSemantics::getPointerAlignment() const noexcept {
return config_.pointer_alignment;
}

std::size_t
TargetSemantics::getFunctionPointerSize() const noexcept {
return config_.function_pointer_size;
}

std::size_t
TargetSemantics::getFunctionPointerAlignment() const noexcept {
return config_.function_pointer_alignment;
}

std::size_t
TargetSemantics::getBoolSize() const noexcept {
return config_.bool_size;
}

std::size_t
TargetSemantics::getBoolAlignment() const noexcept {
return config_.bool_alignment;
}

std::size_t
TargetSemantics::getEnumDefaultSize() const noexcept {
return config_.enum_default_size;
}

std::size_t
TargetSemantics::getEnumDefaultAlignment() const noexcept {
return config_.enum_default_alignment;
}

std::size_t
TargetSemantics::getNaturalStackAlignment() const noexcept {
return config_.natural_stack_alignment;
}

bool
TargetSemantics::supportsExternCalls() const noexcept {
return config_.features.supports_extern_calls;
}

bool
TargetSemantics::supportsThreads() const noexcept {
return config_.features.supports_threads;
}

bool
TargetSemantics::supportsExceptions() const noexcept {
return config_.features.supports_exceptions;
}

bool
TargetSemantics::supportsRuntimeReflection() const noexcept {
return config_.features.supports_runtime_reflection;
}

bool
TargetSemantics::supportsVVMExecution() const noexcept {
return config_.features.supports_vvm_execution;
}

bool
TargetSemantics::stringsAreReferenceLike() const noexcept {
return config_.strings_are_reference_like;
}

bool
TargetSemantics::isPointerSized(std::size_t size) const noexcept {
return size == config_.pointer_size;
}

bool
TargetSemantics::isValidAlignment(std::size_t alignment) const noexcept {
if (alignment == 0u) {
return false;
}

if (alignment > config_.limits.max_alignment) {
return false;
}

if (config_.require_power_of_two_alignment) {
return (alignment & (alignment - 1u)) == 0u;
}

return true;
}

bool
TargetSemantics::isStackAllocationAllowed(
std::size_t size,
std::size_t alignment) const noexcept {
return size <= config_.limits.max_stack_object_size &&
isValidAlignment(alignment);
}

PrimitiveTypeLayout
TargetSemantics::makeIntegerLayout(
std::size_t size,
std::size_t alignment,
bool is_signed) const noexcept {
PrimitiveTypeLayout layout;
layout.size = size;
layout.alignment = alignment;
layout.semantic_kind = is_signed
? PrimitiveTypeSemanticKind::SignedInteger
: PrimitiveTypeSemanticKind::UnsignedInteger;
layout.is_signed = is_signed;
layout.is_numeric = true;
layout.is_reference_like = false;
return layout;
}

PrimitiveTypeLayout
TargetSemantics::makeFloatLayout(
std::size_t size,
std::size_t alignment) const noexcept {
PrimitiveTypeLayout layout;
layout.size = size;
layout.alignment = alignment;
layout.semantic_kind = PrimitiveTypeSemanticKind::FloatingPoint;
layout.is_signed = true;
layout.is_numeric = true;
layout.is_reference_like = false;
return layout;
}

PrimitiveTypeLayout
TargetSemantics::makeReferenceLayout(
PrimitiveTypeSemanticKind semantic_kind) const noexcept {
PrimitiveTypeLayout layout;
layout.size = config_.pointer_size;
layout.alignment = config_.pointer_alignment;
layout.semantic_kind = semantic_kind;
layout.is_signed = false;
layout.is_numeric = false;
layout.is_reference_like = true;
return layout;
}

PrimitiveTypeLayout
TargetSemantics::getBoolLayout() const noexcept {
PrimitiveTypeLayout layout;
layout.size = config_.bool_size;
layout.alignment = config_.bool_alignment;
layout.semantic_kind = PrimitiveTypeSemanticKind::Bool;
layout.is_signed = false;
layout.is_numeric = false;
layout.is_reference_like = false;
return layout;
}

PrimitiveTypeLayout
TargetSemantics::getI8Layout() const noexcept {
return makeIntegerLayout(1u, 1u, true);
}

PrimitiveTypeLayout
TargetSemantics::getI16Layout() const noexcept {
return makeIntegerLayout(2u, 2u, true);
}

PrimitiveTypeLayout
TargetSemantics::getI32Layout() const noexcept {
return makeIntegerLayout(4u, 4u, true);
}

PrimitiveTypeLayout
TargetSemantics::getI64Layout() const noexcept {
return makeIntegerLayout(8u, 8u, true);
}

PrimitiveTypeLayout
TargetSemantics::getU8Layout() const noexcept {
return makeIntegerLayout(1u, 1u, false);
}

PrimitiveTypeLayout
TargetSemantics::getU16Layout() const noexcept {
return makeIntegerLayout(2u, 2u, false);
}

PrimitiveTypeLayout
TargetSemantics::getU32Layout() const noexcept {
return makeIntegerLayout(4u, 4u, false);
}

PrimitiveTypeLayout
TargetSemantics::getU64Layout() const noexcept {
return makeIntegerLayout(8u, 8u, false);
}

PrimitiveTypeLayout
TargetSemantics::getF32Layout() const noexcept {
return makeFloatLayout(4u, 4u);
}

PrimitiveTypeLayout
TargetSemantics::getF64Layout() const noexcept {
return makeFloatLayout(8u, 8u);
}

PrimitiveTypeLayout
TargetSemantics::getStrLayout() const noexcept {
return makeReferenceLayout(PrimitiveTypeSemanticKind::String);
}

PrimitiveTypeLayout
TargetSemantics::getPointerLayout() const noexcept {
return makeReferenceLayout(PrimitiveTypeSemanticKind::PointerLike);
}

PrimitiveTypeLayout
TargetSemantics::getFunctionPointerLayout() const noexcept {
PrimitiveTypeLayout layout;
layout.size = config_.function_pointer_size;
layout.alignment = config_.function_pointer_alignment;
layout.semantic_kind = PrimitiveTypeSemanticKind::FunctionLike;
layout.is_signed = false;
layout.is_numeric = false;
layout.is_reference_like = true;
return layout;
}

PrimitiveTypeLayout
TargetSemantics::classifyPrimitiveName(const std::string& name) const noexcept {
if (name == "void") {
PrimitiveTypeLayout layout;
layout.size = 0u;
layout.alignment = 1u;
layout.semantic_kind = PrimitiveTypeSemanticKind::Void;
layout.is_signed = false;
layout.is_numeric = false;
layout.is_reference_like = false;
return layout;
}

if (name == "bool") {
return getBoolLayout();
}

if (name == "i8") {
return getI8Layout();
}

if (name == "i16") {
return getI16Layout();
}

if (name == "i32") {
return getI32Layout();
}

if (name == "i64") {
return getI64Layout();
}

if (name == "u8") {
return getU8Layout();
}

if (name == "u16") {
return getU16Layout();
}

if (name == "u32") {
return getU32Layout();
}

if (name == "u64") {
return getU64Layout();
}

if (name == "f32") {
return getF32Layout();
}

if (name == "f64") {
return getF64Layout();
}

if (name == "str") {
return getStrLayout();
}

return PrimitiveTypeLayout();
}

PrimitiveTypeLayout
TargetSemantics::classifyBuiltinType(const ast::TypeNode* type) const noexcept {
if (type == nullptr) {
return PrimitiveTypeLayout();
}

/*
* Conservative implementation:
* until the full AST type hierarchy is finalized and stable,
* sema can still use this target semantics object through
* primitive-name based classification.
*/
return PrimitiveTypeLayout();
}

std::size_t
TargetSemantics::computeArraySize(
std::size_t element_size,
std::size_t element_count) const noexcept {
if (element_size == 0u || element_count == 0u) {
return config_.permit_zero_sized_types ? 0u : element_size * element_count;
}

if (element_count > (std::numeric_limits<std::size_t>::max() / element_size)) {
return 0u;
}

return element_size * element_count;
}

std::size_t
TargetSemantics::computeArrayAlignment(
std::size_t element_alignment) const noexcept {
if (element_alignment == 0u) {
return 0u;
}

return std::max(config_.aggregate_min_alignment, element_alignment);
}

AggregateLayoutInfo
TargetSemantics::computeAggregateLayout(
std::size_t current_size,
std::size_t current_alignment,
std::size_t next_field_size,
std::size_t next_field_alignment) const noexcept {
AggregateLayoutInfo info;

if (next_field_alignment == 0u) {
return info;
}

const std::size_t aggregate_alignment =
std::max(std::max(current_alignment, next_field_alignment),
config_.aggregate_min_alignment);

const std::size_t aligned_offset = alignTo(current_size, next_field_alignment);
const std::size_t raw_size = aligned_offset + next_field_size;
const std::size_t final_stride = alignTo(raw_size, aggregate_alignment);

info.size = raw_size;
info.alignment = aggregate_alignment;
info.stride = final_stride;
info.is_pod_like = true;
info.has_indirection = false;
return info;
}

std::size_t
TargetSemantics::alignTo(
std::size_t value,
std::size_t alignment) const noexcept {
if (alignment == 0u) {
return value;
}

const std::size_t remainder = value % alignment;
if (remainder == 0u) {
return value;
}

return value + (alignment - remainder);
}

bool
TargetSemantics::canRepresentIntegerLiteral(
std::uint64_t value,
std::size_t bit_width,
bool is_signed) const noexcept {
if (bit_width == 0u || bit_width > 64u) {
return false;
}

if (!is_signed) {
if (bit_width == 64u) {
return true;
}

const std::uint64_t max_value = (std::uint64_t(1) << bit_width) - 1u;
return value <= max_value;
}

if (bit_width == 64u) {
return value <= static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max());
}

const std::uint64_t max_value = (std::uint64_t(1) << (bit_width - 1u)) - 1u;
return value <= max_value;
}

bool
TargetSemantics::isImplicitNumericConversionAllowed(
const PrimitiveTypeLayout& from,
const PrimitiveTypeLayout& to) const noexcept {
if (!isWellFormed(from) || !isWellFormed(to)) {
return false;
}

if (!from.is_numeric || !to.is_numeric) {
return false;
}

if (from.semantic_kind == to.semantic_kind && from.size <= to.size) {
return true;
}

if (from.semantic_kind == PrimitiveTypeSemanticKind::SignedInteger &&
to.semantic_kind == PrimitiveTypeSemanticKind::SignedInteger &&
from.size <= to.size) {
return true;
}

if (from.semantic_kind == PrimitiveTypeSemanticKind::UnsignedInteger &&
to.semantic_kind == PrimitiveTypeSemanticKind::UnsignedInteger &&
from.size <= to.size) {
return true;
}

if (from.semantic_kind == PrimitiveTypeSemanticKind::FloatingPoint &&
to.semantic_kind == PrimitiveTypeSemanticKind::FloatingPoint &&
from.size <= to.size) {
return true;
}

return false;
}

bool
TargetSemantics::isExplicitCastAllowed(
const PrimitiveTypeLayout& from,
const PrimitiveTypeLayout& to) const noexcept {
if (!isWellFormed(from) || !isWellFormed(to)) {
return false;
}

if (from.semantic_kind == to.semantic_kind) {
return true;
}

if (from.is_numeric && to.is_numeric) {
return true;
}

if (from.is_reference_like && to.is_reference_like) {
return true;
}

if (from.is_reference_like &&
to.semantic_kind == PrimitiveTypeSemanticKind::PointerLike) {
return true;
}

if (from.semantic_kind == PrimitiveTypeSemanticKind::PointerLike &&
to.is_reference_like) {
return true;
}

return false;
}

std::string
TargetSemantics::getTargetTripleString() const {
std::ostringstream out;
out << toString(config_.architecture)
<< '-'
<< toString(config_.operating_system)
<< '-'
<< toString(config_.environment);
return out.str();
}

std::string
TargetSemantics::describe() const {
std::ostringstream out;
out << "arch=" << toString(config_.architecture)
<< ", os=" << toString(config_.operating_system)
<< ", env=" << toString(config_.environment)
<< ", endian=" << toString(config_.endianness)
<< ", objfmt=" << toString(config_.object_format)
<< ", abi=" << toString(config_.abi_kind)
<< ", ptr=" << config_.pointer_size * 8u
<< ", stack_align=" << config_.natural_stack_alignment;
return out.str();
}

TargetSemantics
TargetSemantics::createDefault() noexcept {
return createVVM64();
}

TargetSemantics
TargetSemantics::createVVM32() noexcept {
TargetSemanticConfig config;
config.architecture = TargetArchitecture::VVM32;
config.operating_system = TargetOperatingSystem::VeyraRT;
config.environment = TargetEnvironment::Simulator;
config.endianness = TargetEndianness::Little;
config.object_format = TargetObjectFormat::VVMModule;
config.abi_kind = TargetABIKind::VVMABI;
config.default_calling_convention = TargetCallingConvention::Veyra;
config.pointer_width = TargetPointerWidth::Pointer32;
config.pointer_size = 4u;
config.pointer_alignment = 4u;
config.function_pointer_size = 4u;
config.function_pointer_alignment = 4u;
config.enum_default_size = 4u;
config.enum_default_alignment = 4u;
config.natural_stack_alignment = 8u;
config.features.supports_vvm_execution = true;
config.features.supports_threads = false;
config.features.supports_exceptions = false;
config.features.supports_hosted_io = false;
return TargetSemantics(config);
}

TargetSemantics
TargetSemantics::createVVM64() noexcept {
TargetSemanticConfig config;
config.architecture = TargetArchitecture::VVM64;
config.operating_system = TargetOperatingSystem::VeyraRT;
config.environment = TargetEnvironment::Simulator;
config.endianness = TargetEndianness::Little;
config.object_format = TargetObjectFormat::VVMModule;
config.abi_kind = TargetABIKind::VVMABI;
config.default_calling_convention = TargetCallingConvention::Veyra;
config.pointer_width = TargetPointerWidth::Pointer64;
config.pointer_size = 8u;
config.pointer_alignment = 8u;
config.function_pointer_size = 8u;
config.function_pointer_alignment = 8u;
config.enum_default_size = 4u;
config.enum_default_alignment = 4u;
config.natural_stack_alignment = 16u;
config.features.supports_vvm_execution = true;
config.features.supports_threads = false;
config.features.supports_exceptions = false;
config.features.supports_hosted_io = false;
return TargetSemantics(config);
}

TargetSemantics
TargetSemantics::createHostedX64() noexcept {
TargetSemanticConfig config;
config.architecture = TargetArchitecture::X86_64;
config.operating_system = TargetOperatingSystem::Linux;
config.environment = TargetEnvironment::GNU;
config.endianness = TargetEndianness::Little;
config.object_format = TargetObjectFormat::ELF;
config.abi_kind = TargetABIKind::SysV;
config.default_calling_convention = TargetCallingConvention::C;
config.pointer_width = TargetPointerWidth::Pointer64;
config.pointer_size = 8u;
config.pointer_alignment = 8u;
config.function_pointer_size = 8u;
config.function_pointer_alignment = 8u;
config.enum_default_size = 4u;
config.enum_default_alignment = 4u;
config.natural_stack_alignment = 16u;
config.features.supports_unaligned_access = true;
config.features.supports_extern_calls = true;
config.features.supports_threads = true;
config.features.supports_runtime_reflection = true;
config.features.supports_hosted_io = true;
return TargetSemantics(config);
}

/* ========================================================================= */
/* Text helpers */
/* ========================================================================= */

const char*
toString(TargetArchitecture value) noexcept {
switch (value) {
case TargetArchitecture::X86:
return "x86";
case TargetArchitecture::X86_64:
return "x86_64";
case TargetArchitecture::ARM32:
return "arm32";
case TargetArchitecture::AArch64:
return "aarch64";
case TargetArchitecture::RiscV32:
return "riscv32";
case TargetArchitecture::RiscV64:
return "riscv64";
case TargetArchitecture::VVM32:
return "vvm32";
case TargetArchitecture::VVM64:
return "vvm64";
default:
return "unknown";
}
}

const char*
toString(TargetOperatingSystem value) noexcept {
switch (value) {
case TargetOperatingSystem::Windows:
return "windows";
case TargetOperatingSystem::Linux:
return "linux";
case TargetOperatingSystem::MacOS:
return "macos";
case TargetOperatingSystem::FreeBSD:
return "freebsd";
case TargetOperatingSystem::BareMetal:
return "baremetal";
case TargetOperatingSystem::VeyraRT:
return "veyrart";
default:
return "unknown";
}
}

const char*
toString(TargetEnvironment value) noexcept {
switch (value) {
case TargetEnvironment::GNU:
return "gnu";
case TargetEnvironment::MSVC:
return "msvc";
case TargetEnvironment::Musl:
return "musl";
case TargetEnvironment::EABI:
return "eabi";
case TargetEnvironment::Simulator:
return "sim";
case TargetEnvironment::Native:
return "native";
case TargetEnvironment::Hosted:
return "hosted";
default:
return "unknown";
}
}

const char*
toString(TargetEndianness value) noexcept {
switch (value) {
case TargetEndianness::Little:
return "little";
case TargetEndianness::Big:
return "big";
default:
return "unknown";
}
}

const char*
toString(TargetObjectFormat value) noexcept {
switch (value) {
case TargetObjectFormat::COFF:
return "coff";
case TargetObjectFormat::ELF:
return "elf";
case TargetObjectFormat::MachO:
return "macho";
case TargetObjectFormat::RawImage:
return "raw";
case TargetObjectFormat::VVMModule:
return "vvm";
default:
return "unknown";
}
}

const char*
toString(TargetABIKind value) noexcept {
switch (value) {
case TargetABIKind::SysV:
return "sysv";
case TargetABIKind::Win64:
return "win64";
case TargetABIKind::AAPCS:
return "aapcs";
case TargetABIKind::EABI:
return "eabi";
case TargetABIKind::VVMABI:
return "vvmabi";
case TargetABIKind::Freestanding:
return "freestanding";
default:
return "unknown";
}
}

const char*
toString(TargetCallingConvention value) noexcept {
switch (value) {
case TargetCallingConvention::Default:
return "default";
case TargetCallingConvention::C:
return "c";
case TargetCallingConvention::Fast:
return "fast";
case TargetCallingConvention::Cold:
return "cold";
case TargetCallingConvention::Veyra:
return "veyra";
default:
return "unknown";
}
}

const char*
toString(TargetPointerWidth value) noexcept {
switch (value) {
case TargetPointerWidth::Pointer32:
return "32";
case TargetPointerWidth::Pointer64:
return "64";
default:
return "unknown";
}
}

const char*
toString(PrimitiveTypeSemanticKind value) noexcept {
switch (value) {
case PrimitiveTypeSemanticKind::Void:
return "void";
case PrimitiveTypeSemanticKind::Bool:
return "bool";
case PrimitiveTypeSemanticKind::SignedInteger:
return "signed-integer";
case PrimitiveTypeSemanticKind::UnsignedInteger:
return "unsigned-integer";
case PrimitiveTypeSemanticKind::FloatingPoint:
return "floating-point";
case PrimitiveTypeSemanticKind::String:
return "string";
case PrimitiveTypeSemanticKind::PointerLike:
return "pointer-like";
case PrimitiveTypeSemanticKind::FunctionLike:
return "function-like";
case PrimitiveTypeSemanticKind::Aggregate:
return "aggregate";
case PrimitiveTypeSemanticKind::UserDefined:
return "user-defined";
default:
return "invalid";
}
}

} /* namespace sema */
} /* namespace veyra */