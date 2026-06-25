#ifndef VEYRA_VVM_VVMFUNCTION_H
#define VEYRA_VVM_VVMFUNCTION_H

/* Copyright (C) Rajdeep Chatterjee / SalesAutoMate(TM), 2025-2026 */

#include "veyra/VVM/VVMBlock.h"
#include "veyra/VVM/VVMType.h"

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace veyra {
namespace vvm {

enum class VVMFunctionKind : std::uint8_t {
    Invalid = 0,
    User,
    Extern,
    Intrinsic,
    EntryPoint
};

enum class VVMFunctionFlag : std::uint32_t {
    None            = 0,
    Public          = 1u << 0u,
    Exported        = 1u << 1u,
    External        = 1u << 2u,
    Intrinsic       = 1u << 3u,
    Variadic        = 1u << 4u,
    HasReturnValue  = 1u << 5u,
    Verified        = 1u << 6u,
    HasDebugInfo    = 1u << 7u
};

inline constexpr VVMFunctionFlag operator|(VVMFunctionFlag lhs, VVMFunctionFlag rhs) noexcept {
    return static_cast<VVMFunctionFlag>(
        static_cast<std::uint32_t>(lhs) | static_cast<std::uint32_t>(rhs));
}

inline constexpr VVMFunctionFlag operator&(VVMFunctionFlag lhs, VVMFunctionFlag rhs) noexcept {
    return static_cast<VVMFunctionFlag>(
        static_cast<std::uint32_t>(lhs) & static_cast<std::uint32_t>(rhs));
}

inline constexpr VVMFunctionFlag& operator|=(VVMFunctionFlag& lhs, VVMFunctionFlag rhs) noexcept {
    lhs = lhs | rhs;
    return lhs;
}

struct VVMFunctionParameter {
    std::string name;
    std::uint32_t type_index;

    VVMFunctionParameter()
        : name(), type_index(0) {}

    VVMFunctionParameter(std::string parameter_name, std::uint32_t parameter_type_index)
        : name(std::move(parameter_name)), type_index(parameter_type_index) {}
};

struct VVMLocalSlot {
    std::string name;
    std::uint32_t type_index;
    bool mutable_slot;

    VVMLocalSlot()
        : name(), type_index(0), mutable_slot(false) {}

    VVMLocalSlot(std::string slot_name, std::uint32_t slot_type_index, bool is_mutable)
        : name(std::move(slot_name)), type_index(slot_type_index), mutable_slot(is_mutable) {}
};

class VVMFunction {
public:
    static constexpr std::size_t kInvalidIndex = static_cast<std::size_t>(-1);

    VVMFunction();
    explicit VVMFunction(std::string function_name);

    const std::string& getName() const noexcept;
    void setName(const std::string& function_name);
    void setName(std::string&& function_name);

    VVMFunctionKind getKind() const noexcept;
    void setKind(VVMFunctionKind kind) noexcept;

    std::uint32_t getFlagsRaw() const noexcept;
    bool hasFlag(VVMFunctionFlag flag) const noexcept;
    void addFlag(VVMFunctionFlag flag) noexcept;
    void clearFlag(VVMFunctionFlag flag) noexcept;
    void setFlags(std::uint32_t flags) noexcept;

    std::uint32_t getReturnTypeIndex() const noexcept;
    void setReturnTypeIndex(std::uint32_t type_index) noexcept;

    std::uint16_t getMaxStack() const noexcept;
    void setMaxStack(std::uint16_t max_stack) noexcept;

    std::uint16_t getMaxLocals() const noexcept;
    void setMaxLocals(std::uint16_t max_locals) noexcept;

    bool hasBody() const noexcept;
    bool isExternal() const noexcept;
    bool isIntrinsic() const noexcept;

    std::vector<VVMFunctionParameter>& parameters() noexcept;
    const std::vector<VVMFunctionParameter>& parameters() const noexcept;

    std::vector<VVMLocalSlot>& locals() noexcept;
    const std::vector<VVMLocalSlot>& locals() const noexcept;

    std::vector<VVMBlock>& blocks() noexcept;
    const std::vector<VVMBlock>& blocks() const noexcept;

    std::size_t addParameter(const VVMFunctionParameter& parameter);
    std::size_t addParameter(VVMFunctionParameter&& parameter);

    std::size_t addLocal(const VVMLocalSlot& local);
    std::size_t addLocal(VVMLocalSlot&& local);

    std::size_t addBlock(const VVMBlock& block);
    std::size_t addBlock(VVMBlock&& block);

    std::size_t getParameterCount() const noexcept;
    std::size_t getLocalCount() const noexcept;
    std::size_t getBlockCount() const noexcept;

    VVMBlock* findBlockByName(const std::string& name) noexcept;
    const VVMBlock* findBlockByName(const std::string& name) const noexcept;

    std::size_t findBlockIndexByName(const std::string& name) const noexcept;
    std::size_t findLocalIndexByName(const std::string& name) const noexcept;
    std::size_t findParameterIndexByName(const std::string& name) const noexcept;

    void clearBody() noexcept;
    void clear();

    bool isWellFormed() const noexcept;

private:
    std::string name_;
    VVMFunctionKind kind_;
    std::uint32_t flags_;
    std::uint32_t return_type_index_;
    std::uint16_t max_stack_;
    std::uint16_t max_locals_;
    std::vector<VVMFunctionParameter> parameters_;
    std::vector<VVMLocalSlot> locals_;
    std::vector<VVMBlock> blocks_;
};

} /* namespace vvm */
} /* namespace veyra */

#endif /* VEYRA_VVM_VVMFUNCTION_H */