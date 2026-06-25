#ifndef VEYRA_VVM_VVMBLOCK_H
#define VEYRA_VVM_VVMBLOCK_H

/* Copyright (C) Rajdeep Chatterjee / SalesAutoMate(TM), 2025-2026 */

#include "veyra/VVM/VVMInstruction.h"

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace veyra {
namespace vvm {

enum class VVMBlockFlag : std::uint32_t {
    None        = 0,
    Entry       = 1u << 0u,
    Exit        = 1u << 1u,
    LoopHeader  = 1u << 2u,
    LoopLatch   = 1u << 3u,
    Verified    = 1u << 4u
};

inline constexpr VVMBlockFlag operator|(VVMBlockFlag lhs, VVMBlockFlag rhs) noexcept {
    return static_cast<VVMBlockFlag>(
        static_cast<std::uint32_t>(lhs) | static_cast<std::uint32_t>(rhs));
}

inline constexpr VVMBlockFlag operator&(VVMBlockFlag lhs, VVMBlockFlag rhs) noexcept {
    return static_cast<VVMBlockFlag>(
        static_cast<std::uint32_t>(lhs) & static_cast<std::uint32_t>(rhs));
}

inline constexpr VVMBlockFlag& operator|=(VVMBlockFlag& lhs, VVMBlockFlag rhs) noexcept {
    lhs = lhs | rhs;
    return lhs;
}

class VVMBlock {
public:
    static constexpr std::size_t kInvalidIndex = static_cast<std::size_t>(-1);

    VVMBlock();
    explicit VVMBlock(std::string block_name);

    const std::string& getName() const noexcept;
    void setName(const std::string& name);
    void setName(std::string&& name);

    std::uint32_t getFlagsRaw() const noexcept;
    bool hasFlag(VVMBlockFlag flag) const noexcept;
    void addFlag(VVMBlockFlag flag) noexcept;
    void clearFlag(VVMBlockFlag flag) noexcept;
    void setFlags(std::uint32_t flags) noexcept;

    std::vector<VVMInstruction>& instructions() noexcept;
    const std::vector<VVMInstruction>& instructions() const noexcept;

    std::vector<std::uint16_t>& successors() noexcept;
    const std::vector<std::uint16_t>& successors() const noexcept;

    std::vector<std::uint16_t>& predecessors() noexcept;
    const std::vector<std::uint16_t>& predecessors() const noexcept;

    std::size_t addInstruction(const VVMInstruction& inst);
    std::size_t addInstruction(VVMInstruction&& inst);

    std::size_t addSuccessor(std::uint16_t block_index);
    std::size_t addPredecessor(std::uint16_t block_index);

    std::size_t getInstructionCount() const noexcept;

    const VVMInstruction* getTerminator() const noexcept;
    VVMInstruction* getTerminator() noexcept;

    bool hasTerminator() const noexcept;

    void clearInstructions() noexcept;
    void clearEdges() noexcept;
    void clear();

    bool isWellFormed() const noexcept;

private:
    std::string name_;
    std::uint32_t flags_;
    std::vector<VVMInstruction> instructions_;
    std::vector<std::uint16_t> successors_;
    std::vector<std::uint16_t> predecessors_;
};

} /* namespace vvm */
} /* namespace veyra */

#endif /* VEYRA_VVM_VVMBLOCK_H */