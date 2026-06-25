#ifndef VEYRA_INTEROP_FOREIGNFUNCTION_H
#define VEYRA_INTEROP_FOREIGNFUNCTION_H

/* Copyright (C) Rajdeep Chatterjee / SalesAutoMate(TM), 2025-2026 */

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace veyra {
namespace interop {

enum class ForeignFunctionKind : std::uint8_t {
    Invalid = 0,
    Native,
    HostService,
    RuntimeIntrinsic
};

enum class ForeignFunctionABI : std::uint8_t {
    Invalid = 0,
    CDecl,
    StdCall,
    FastCall,
    VeyraHost
};

enum class ForeignValueKind : std::uint8_t {
    Invalid = 0,
    Void,
    Bool,
    I8,
    I16,
    I32,
    I64,
    U8,
    U16,
    U32,
    U64,
    F32,
    F64,
    Pointer,
    String,
    Handle
};

enum class ForeignFunctionFlag : std::uint32_t {
    None            = 0,
    Variadic        = 1u << 0u,
    NoThrow         = 1u << 1u,
    Pure            = 1u << 2u,
    RequiresState   = 1u << 3u,
    Resolved        = 1u << 4u
};

inline constexpr ForeignFunctionFlag operator|(
    ForeignFunctionFlag lhs,
    ForeignFunctionFlag rhs) noexcept {
    return static_cast<ForeignFunctionFlag>(
        static_cast<std::uint32_t>(lhs) |
        static_cast<std::uint32_t>(rhs));
}

inline constexpr ForeignFunctionFlag operator&(
    ForeignFunctionFlag lhs,
    ForeignFunctionFlag rhs) noexcept {
    return static_cast<ForeignFunctionFlag>(
        static_cast<std::uint32_t>(lhs) &
        static_cast<std::uint32_t>(rhs));
}

inline constexpr ForeignFunctionFlag& operator|=(
    ForeignFunctionFlag& lhs,
    ForeignFunctionFlag rhs) noexcept {
    lhs = lhs | rhs;
    return lhs;
}

struct ForeignValueType {
    ForeignValueKind kind;
    std::uint32_t size;
    std::uint32_t alignment;
    bool is_signed;
    bool is_reference_like;

    ForeignValueType() noexcept
        : kind(ForeignValueKind::Invalid),
          size(0),
          alignment(1),
          is_signed(false),
          is_reference_like(false) {}
};

struct ForeignFunctionParameter {
    std::string name;
    ForeignValueType type;

    ForeignFunctionParameter()
        : name(),
          type() {}

    ForeignFunctionParameter(std::string parameter_name, ForeignValueType parameter_type)
        : name(std::move(parameter_name)),
          type(parameter_type) {}
};

class ForeignFunction {
public:
    ForeignFunction();
    explicit ForeignFunction(std::string name);

    const std::string& getName() const noexcept;
    void setName(const std::string& name);
    void setName(std::string&& name);

    const std::string& getModuleName() const noexcept;
    void setModuleName(const std::string& module_name);
    void setModuleName(std::string&& module_name);

    ForeignFunctionKind getKind() const noexcept;
    void setKind(ForeignFunctionKind kind) noexcept;

    ForeignFunctionABI getABI() const noexcept;
    void setABI(ForeignFunctionABI abi) noexcept;

    std::uint32_t getFlagsRaw() const noexcept;
    bool hasFlag(ForeignFunctionFlag flag) const noexcept;
    void addFlag(ForeignFunctionFlag flag) noexcept;
    void clearFlag(ForeignFunctionFlag flag) noexcept;
    void setFlags(std::uint32_t flags) noexcept;

    std::uint64_t getAddressOrHandle() const noexcept;
    void setAddressOrHandle(std::uint64_t value) noexcept;

    const ForeignValueType& getReturnType() const noexcept;
    void setReturnType(const ForeignValueType& return_type) noexcept;

    std::vector<ForeignFunctionParameter>& parameters() noexcept;
    const std::vector<ForeignFunctionParameter>& parameters() const noexcept;

    std::size_t addParameter(const ForeignFunctionParameter& parameter);
    std::size_t addParameter(ForeignFunctionParameter&& parameter);

    std::size_t getParameterCount() const noexcept;
    bool isVariadic() const noexcept;
    bool isResolved() const noexcept;

    void clearParameters() noexcept;
    void clear();

    bool isWellFormed() const noexcept;

private:
    std::string name_;
    std::string module_name_;
    ForeignFunctionKind kind_;
    ForeignFunctionABI abi_;
    std::uint32_t flags_;
    std::uint64_t address_or_handle_;
    ForeignValueType return_type_;
    std::vector<ForeignFunctionParameter> parameters_;
};

const char* toString(ForeignFunctionKind kind) noexcept;
const char* toString(ForeignFunctionABI abi) noexcept;
const char* toString(ForeignValueKind kind) noexcept;
bool isWellFormed(const ForeignValueType& type) noexcept;

} /* namespace interop */
} /* namespace veyra */

#endif /* VEYRA_INTEROP_FOREIGNFUNCTION_H */