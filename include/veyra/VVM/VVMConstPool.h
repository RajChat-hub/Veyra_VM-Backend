#ifndef VEYRA_VVM_VVMCONSTPOOL_H
#define VEYRA_VVM_VVMCONSTPOOL_H

/* Copyright (C) Rajdeep Chatterjee / SalesAutoMate(TM), 2025-2026 */

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace veyra {
namespace vvm {

enum class VVMConstantKind : std::uint8_t {
    Invalid = 0,
    Bool,
    I32,
    I64,
    U32,
    U64,
    F32,
    F64,
    String,
    TypeRef,
    FunctionRef,
    Null
};

class VVMConstant {
public:
    VVMConstant() noexcept;

    static VVMConstant makeBool(bool value) noexcept;
    static VVMConstant makeI32(std::int32_t value) noexcept;
    static VVMConstant makeI64(std::int64_t value) noexcept;
    static VVMConstant makeU32(std::uint32_t value) noexcept;
    static VVMConstant makeU64(std::uint64_t value) noexcept;
    static VVMConstant makeF32(float value) noexcept;
    static VVMConstant makeF64(double value) noexcept;
    static VVMConstant makeString(const std::string& value);
    static VVMConstant makeString(std::string&& value);
    static VVMConstant makeTypeRef(std::uint32_t type_index) noexcept;
    static VVMConstant makeFunctionRef(std::uint32_t function_index) noexcept;
    static VVMConstant makeNull() noexcept;

    VVMConstantKind getKind() const noexcept;
    void setKind(VVMConstantKind kind) noexcept;

    bool isValid() const noexcept;
    bool isString() const noexcept;
    bool isNumeric() const noexcept;

    bool asBool() const noexcept;
    std::int32_t asI32() const noexcept;
    std::int64_t asI64() const noexcept;
    std::uint32_t asU32() const noexcept;
    std::uint64_t asU64() const noexcept;
    float asF32() const noexcept;
    double asF64() const noexcept;
    const std::string& asString() const noexcept;

    void setBool(bool value) noexcept;
    void setI32(std::int32_t value) noexcept;
    void setI64(std::int64_t value) noexcept;
    void setU32(std::uint32_t value) noexcept;
    void setU64(std::uint64_t value) noexcept;
    void setF32(float value) noexcept;
    void setF64(double value) noexcept;
    void setString(const std::string& value);
    void setString(std::string&& value);

    bool equals(const VVMConstant& other) const noexcept;
    std::string toString() const;

private:
    union Storage {
        bool bool_value;
        std::int32_t i32_value;
        std::int64_t i64_value;
        std::uint32_t u32_value;
        std::uint64_t u64_value;
        float f32_value;
        double f64_value;

        constexpr Storage() noexcept
            : u64_value(0) {}
    };

    VVMConstantKind kind_;
    Storage storage_;
    std::string string_value_;
};

class VVMConstPool {
public:
    static constexpr std::size_t kInvalidIndex = static_cast<std::size_t>(-1);

    VVMConstPool();

    std::vector<VVMConstant>& entries() noexcept;
    const std::vector<VVMConstant>& entries() const noexcept;

    std::size_t add(const VVMConstant& constant);
    std::size_t add(VVMConstant&& constant);

    std::size_t addBool(bool value);
    std::size_t addI32(std::int32_t value);
    std::size_t addI64(std::int64_t value);
    std::size_t addU32(std::uint32_t value);
    std::size_t addU64(std::uint64_t value);
    std::size_t addF32(float value);
    std::size_t addF64(double value);
    std::size_t addString(const std::string& value);
    std::size_t addString(std::string&& value);
    std::size_t addTypeRef(std::uint32_t type_index);
    std::size_t addFunctionRef(std::uint32_t function_index);
    std::size_t addNull();

    const VVMConstant* get(std::size_t index) const noexcept;
    VVMConstant* get(std::size_t index) noexcept;

    const VVMConstant* findFirstEqual(const VVMConstant& constant) const noexcept;
    std::size_t findFirstEqualIndex(const VVMConstant& constant) const noexcept;

    std::size_t size() const noexcept;
    bool empty() const noexcept;

    void clear() noexcept;
    bool isWellFormed() const noexcept;

private:
    std::vector<VVMConstant> entries_;
};

} /* namespace vvm */
} /* namespace veyra */

#endif /* VEYRA_VVM_VVMCONSTPOOL_H */