	
#ifndef VEYRA_SEMA_TARGETSEMANTICS_H
#define VEYRA_SEMA_TARGETSEMANTICS_H

/*
* Veyra(TM) Programming Language
* Sema Target Semantics
*
* Copyright (C) Rajdeep Chatterjee / SalesAutoMate(TM), 2025-2026
*
* This header defines:
* - target data model
* - primitive size/alignment rules
* - ABI and calling-convention preferences
* - endianness / platform feature switches
* - semantic queries used by Sema and lowering
*
* Design intent:
* - stable sema-facing contract
* - no backend lock-in
* - usable by VIR/VVM/LLVM-oriented lowering
* - compact but robust commercial-grade interface
*/

#include "veyra/AST/Type.h"

#include <cstddef>
#include <cstdint>
#include <string>

namespace veyra {
namespace sema {

/* ========================================================================= */
/* Target identity */
/* ========================================================================= */

enum class TargetArchitecture : std::uint8_t {
Unknown = 0,
X86,
X86_64,
ARM32,
AArch64,
RiscV32,
RiscV64,
VVM32,
VVM64
};

enum class TargetOperatingSystem : std::uint8_t {
Unknown = 0,
Windows,
Linux,
MacOS,
FreeBSD,
BareMetal,
VeyraRT
};

enum class TargetEnvironment : std::uint8_t {
Unknown = 0,
GNU,
MSVC,
Musl,
EABI,
Simulator,
Native,
Hosted
};

enum class TargetEndianness : std::uint8_t {
Unknown = 0,
Little,
Big
};

enum class TargetObjectFormat : std::uint8_t {
Unknown = 0,
COFF,
ELF,
MachO,
RawImage,
VVMModule
};

enum class TargetABIKind : std::uint8_t {
Unknown = 0,
SysV,
Win64,
AAPCS,
EABI,
VVMABI,
Freestanding
};

enum class TargetCallingConvention : std::uint8_t {
Unknown = 0,
Default,
C,
Fast,
Cold,
Veyra
};

enum class TargetPointerWidth : std::uint8_t {
Unknown = 0,
Pointer32,
Pointer64
};

/* ========================================================================= */
/* Primitive semantic class */
/* ========================================================================= */

enum class PrimitiveTypeSemanticKind : std::uint8_t {
Invalid = 0,
Void,
Bool,
SignedInteger,
UnsignedInteger,
FloatingPoint,
String,
PointerLike,
FunctionLike,
Aggregate,
UserDefined
};

/* ========================================================================= */
/* Primitive layout */
/* ========================================================================= */

struct PrimitiveTypeLayout {
std::size_t size;
std::size_t alignment;
PrimitiveTypeSemanticKind semantic_kind;
bool is_signed;
bool is_numeric;
bool is_reference_like;

PrimitiveTypeLayout() noexcept
: size(0u),
alignment(0u),
semantic_kind(PrimitiveTypeSemanticKind::Invalid),
is_signed(false),
is_numeric(false),
is_reference_like(false) {}
};

/* ========================================================================= */
/* Aggregate layout */
/* ========================================================================= */

struct AggregateLayoutInfo {
std::size_t size;
std::size_t alignment;
std::size_t stride;
bool is_pod_like;
bool has_indirection;

AggregateLayoutInfo() noexcept
: size(0u),
alignment(0u),
stride(0u),
is_pod_like(false),
has_indirection(false) {}
};

/* ========================================================================= */
/* Limits */
/* ========================================================================= */

struct TargetLimits {
std::size_t max_struct_size;
std::size_t max_array_elements;
std::size_t max_function_parameters;
std::size_t max_tuple_elements;
std::size_t max_alignment;
std::size_t max_stack_object_size;

TargetLimits() noexcept
: max_struct_size(16u * 1024u * 1024u),
max_array_elements(1024u * 1024u),
max_function_parameters(1024u),
max_tuple_elements(1024u),
max_alignment(64u),
max_stack_object_size(1024u * 1024u) {}
};

/* ========================================================================= */
/* Target feature flags */
/* ========================================================================= */

struct TargetFeatureSet {
bool supports_unaligned_access;
bool supports_extern_calls;
bool supports_native_vectors;
bool supports_simd;
bool supports_threads;
bool supports_exceptions;
bool supports_runtime_reflection;
bool supports_vvm_execution;
bool supports_hosted_io;
bool requires_explicit_function_prototypes;

TargetFeatureSet() noexcept
: supports_unaligned_access(false),
supports_extern_calls(true),
supports_native_vectors(false),
supports_simd(false),
supports_threads(false),
supports_exceptions(false),
supports_runtime_reflection(true),
supports_vvm_execution(false),
supports_hosted_io(true),
requires_explicit_function_prototypes(true) {}
};

/* ========================================================================= */
/* Target semantic configuration */
/* ========================================================================= */

struct TargetSemanticConfig {
TargetArchitecture architecture;
TargetOperatingSystem operating_system;
TargetEnvironment environment;
TargetEndianness endianness;
TargetObjectFormat object_format;
TargetABIKind abi_kind;
TargetCallingConvention default_calling_convention;
TargetPointerWidth pointer_width;

std::size_t pointer_size;
std::size_t pointer_alignment;
std::size_t function_pointer_size;
std::size_t function_pointer_alignment;

std::size_t bool_size;
std::size_t bool_alignment;

std::size_t char_size;
std::size_t char_alignment;

std::size_t enum_default_size;
std::size_t enum_default_alignment;

std::size_t natural_stack_alignment;
std::size_t aggregate_min_alignment;

bool strings_are_reference_like;
bool enums_use_signed_storage_by_default;
bool permit_zero_sized_types;
bool permit_variable_sized_objects;
bool require_power_of_two_alignment;

TargetLimits limits;
TargetFeatureSet features;

TargetSemanticConfig() noexcept
: architecture(TargetArchitecture::Unknown),
operating_system(TargetOperatingSystem::Unknown),
environment(TargetEnvironment::Unknown),
endianness(TargetEndianness::Little),
object_format(TargetObjectFormat::Unknown),
abi_kind(TargetABIKind::Unknown),
default_calling_convention(TargetCallingConvention::Default),
pointer_width(TargetPointerWidth::Pointer64),
pointer_size(8u),
pointer_alignment(8u),
function_pointer_size(8u),
function_pointer_alignment(8u),
bool_size(1u),
bool_alignment(1u),
char_size(1u),
char_alignment(1u),
enum_default_size(4u),
enum_default_alignment(4u),
natural_stack_alignment(16u),
aggregate_min_alignment(1u),
strings_are_reference_like(true),
enums_use_signed_storage_by_default(false),
permit_zero_sized_types(false),
permit_variable_sized_objects(false),
require_power_of_two_alignment(true),
limits(),
features() {}
};

/* ========================================================================= */
/* Main semantic interface */
/* ========================================================================= */

class TargetSemantics {
public:
TargetSemantics() noexcept;
explicit TargetSemantics(TargetSemanticConfig config) noexcept;

const TargetSemanticConfig& getConfig() const noexcept;
void setConfig(const TargetSemanticConfig& config) noexcept;

bool isValid() const noexcept;

TargetArchitecture getArchitecture() const noexcept;
TargetOperatingSystem getOperatingSystem() const noexcept;
TargetEnvironment getEnvironment() const noexcept;
TargetEndianness getEndianness() const noexcept;
TargetObjectFormat getObjectFormat() const noexcept;
TargetABIKind getABIKind() const noexcept;
TargetCallingConvention getDefaultCallingConvention() const noexcept;
TargetPointerWidth getPointerWidth() const noexcept;

std::size_t getPointerSize() const noexcept;
std::size_t getPointerAlignment() const noexcept;
std::size_t getFunctionPointerSize() const noexcept;
std::size_t getFunctionPointerAlignment() const noexcept;
std::size_t getBoolSize() const noexcept;
std::size_t getBoolAlignment() const noexcept;
std::size_t getEnumDefaultSize() const noexcept;
std::size_t getEnumDefaultAlignment() const noexcept;
std::size_t getNaturalStackAlignment() const noexcept;

bool supportsExternCalls() const noexcept;
bool supportsThreads() const noexcept;
bool supportsExceptions() const noexcept;
bool supportsRuntimeReflection() const noexcept;
bool supportsVVMExecution() const noexcept;
bool stringsAreReferenceLike() const noexcept;

bool isPointerSized(std::size_t size) const noexcept;
bool isValidAlignment(std::size_t alignment) const noexcept;
bool isStackAllocationAllowed(std::size_t size, std::size_t alignment) const noexcept;

PrimitiveTypeLayout getBoolLayout() const noexcept;
PrimitiveTypeLayout getI8Layout() const noexcept;
PrimitiveTypeLayout getI16Layout() const noexcept;
PrimitiveTypeLayout getI32Layout() const noexcept;
PrimitiveTypeLayout getI64Layout() const noexcept;
PrimitiveTypeLayout getU8Layout() const noexcept;
PrimitiveTypeLayout getU16Layout() const noexcept;
PrimitiveTypeLayout getU32Layout() const noexcept;
PrimitiveTypeLayout getU64Layout() const noexcept;
PrimitiveTypeLayout getF32Layout() const noexcept;
PrimitiveTypeLayout getF64Layout() const noexcept;
PrimitiveTypeLayout getStrLayout() const noexcept;
PrimitiveTypeLayout getPointerLayout() const noexcept;
PrimitiveTypeLayout getFunctionPointerLayout() const noexcept;

PrimitiveTypeLayout classifyBuiltinType(const ast::TypeNode* type) const noexcept;
PrimitiveTypeLayout classifyPrimitiveName(const std::string& name) const noexcept;

std::size_t computeArraySize(
std::size_t element_size,
std::size_t element_count) const noexcept;

std::size_t computeArrayAlignment(
std::size_t element_alignment) const noexcept;

AggregateLayoutInfo computeAggregateLayout(
std::size_t current_size,
std::size_t current_alignment,
std::size_t next_field_size,
std::size_t next_field_alignment) const noexcept;

std::size_t alignTo(
std::size_t value,
std::size_t alignment) const noexcept;

bool canRepresentIntegerLiteral(
std::uint64_t value,
std::size_t bit_width,
bool is_signed) const noexcept;

bool isImplicitNumericConversionAllowed(
const PrimitiveTypeLayout& from,
const PrimitiveTypeLayout& to) const noexcept;

bool isExplicitCastAllowed(
const PrimitiveTypeLayout& from,
const PrimitiveTypeLayout& to) const noexcept;

std::string getTargetTripleString() const;
std::string describe() const;

static TargetSemantics createDefault() noexcept;
static TargetSemantics createVVM32() noexcept;
static TargetSemantics createVVM64() noexcept;
static TargetSemantics createHostedX64() noexcept;

private:
TargetSemanticConfig config_;

PrimitiveTypeLayout makeIntegerLayout(
std::size_t size,
std::size_t alignment,
bool is_signed) const noexcept;

PrimitiveTypeLayout makeFloatLayout(
std::size_t size,
std::size_t alignment) const noexcept;

PrimitiveTypeLayout makeReferenceLayout(
PrimitiveTypeSemanticKind semantic_kind) const noexcept;
};

/* ========================================================================= */
/* Validation helpers */
/* ========================================================================= */

constexpr bool isValidTargetArchitecture(TargetArchitecture value) noexcept {
switch (value) {
case TargetArchitecture::X86:
case TargetArchitecture::X86_64:
case TargetArchitecture::ARM32:
case TargetArchitecture::AArch64:
case TargetArchitecture::RiscV32:
case TargetArchitecture::RiscV64:
case TargetArchitecture::VVM32:
case TargetArchitecture::VVM64:
return true;
default:
return false;
}
}

constexpr bool isValidTargetOperatingSystem(TargetOperatingSystem value) noexcept {
switch (value) {
case TargetOperatingSystem::Windows:
case TargetOperatingSystem::Linux:
case TargetOperatingSystem::MacOS:
case TargetOperatingSystem::FreeBSD:
case TargetOperatingSystem::BareMetal:
case TargetOperatingSystem::VeyraRT:
return true;
default:
return false;
}
}

constexpr bool isValidTargetEnvironment(TargetEnvironment value) noexcept {
switch (value) {
case TargetEnvironment::GNU:
case TargetEnvironment::MSVC:
case TargetEnvironment::Musl:
case TargetEnvironment::EABI:
case TargetEnvironment::Simulator:
case TargetEnvironment::Native:
case TargetEnvironment::Hosted:
return true;
default:
return false;
}
}

constexpr bool isValidTargetEndianness(TargetEndianness value) noexcept {
switch (value) {
case TargetEndianness::Little:
case TargetEndianness::Big:
return true;
default:
return false;
}
}

constexpr bool isValidTargetObjectFormat(TargetObjectFormat value) noexcept {
switch (value) {
case TargetObjectFormat::COFF:
case TargetObjectFormat::ELF:
case TargetObjectFormat::MachO:
case TargetObjectFormat::RawImage:
case TargetObjectFormat::VVMModule:
return true;
default:
return false;
}
}

constexpr bool isValidTargetABIKind(TargetABIKind value) noexcept {
switch (value) {
case TargetABIKind::SysV:
case TargetABIKind::Win64:
case TargetABIKind::AAPCS:
case TargetABIKind::EABI:
case TargetABIKind::VVMABI:
case TargetABIKind::Freestanding:
return true;
default:
return false;
}
}

constexpr bool isValidTargetCallingConvention(TargetCallingConvention value) noexcept {
switch (value) {
case TargetCallingConvention::Default:
case TargetCallingConvention::C:
case TargetCallingConvention::Fast:
case TargetCallingConvention::Cold:
case TargetCallingConvention::Veyra:
return true;
default:
return false;
}
}

constexpr bool isValidTargetPointerWidth(TargetPointerWidth value) noexcept {
switch (value) {
case TargetPointerWidth::Pointer32:
case TargetPointerWidth::Pointer64:
return true;
default:
return false;
}
}

constexpr bool isWellFormed(const PrimitiveTypeLayout& layout) noexcept {
return layout.semantic_kind != PrimitiveTypeSemanticKind::Invalid &&
layout.alignment > 0u &&
(layout.size > 0u || layout.semantic_kind == PrimitiveTypeSemanticKind::Void);
}

constexpr bool isWellFormed(const TargetLimits& limits) noexcept {
return limits.max_struct_size > 0u &&
limits.max_array_elements > 0u &&
limits.max_function_parameters > 0u &&
limits.max_tuple_elements > 0u &&
limits.max_alignment > 0u &&
limits.max_stack_object_size > 0u;
}

constexpr bool isWellFormed(const TargetSemanticConfig& config) noexcept {
return isValidTargetArchitecture(config.architecture) &&
isValidTargetOperatingSystem(config.operating_system) &&
isValidTargetEnvironment(config.environment) &&
isValidTargetEndianness(config.endianness) &&
isValidTargetObjectFormat(config.object_format) &&
isValidTargetABIKind(config.abi_kind) &&
isValidTargetCallingConvention(config.default_calling_convention) &&
isValidTargetPointerWidth(config.pointer_width) &&
config.pointer_size > 0u &&
config.pointer_alignment > 0u &&
config.function_pointer_size > 0u &&
config.function_pointer_alignment > 0u &&
config.bool_size > 0u &&
config.bool_alignment > 0u &&
config.enum_default_size > 0u &&
config.enum_default_alignment > 0u &&
config.natural_stack_alignment > 0u &&
config.aggregate_min_alignment > 0u &&
isWellFormed(config.limits);
}

/* ========================================================================= */
/* Text helpers */
/* ========================================================================= */

const char* toString(TargetArchitecture value) noexcept;
const char* toString(TargetOperatingSystem value) noexcept;
const char* toString(TargetEnvironment value) noexcept;
const char* toString(TargetEndianness value) noexcept;
const char* toString(TargetObjectFormat value) noexcept;
const char* toString(TargetABIKind value) noexcept;
const char* toString(TargetCallingConvention value) noexcept;
const char* toString(TargetPointerWidth value) noexcept;
const char* toString(PrimitiveTypeSemanticKind value) noexcept;

} /* namespace sema */
} /* namespace veyra */

#endif /* VEYRA_SEMA_TARGETSEMANTICS_H */
