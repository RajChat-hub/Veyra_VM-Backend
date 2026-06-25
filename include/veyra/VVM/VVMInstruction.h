#ifndef VEYRA_VVM_VVMINSTRUCTION_H
#define VEYRA_VVM_VVMINSTRUCTION_H

/* Copyright (C) Rajdeep Chatterjee / SalesAutoMate(TM), 2025-2026 */

#include "veyra/VVM/VVMOpcode.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <string>

namespace veyra {
namespace vvm {

enum class VVMInstructionFormat : std::uint8_t {
    Invalid = 0,
    Bare,
    U8,
    U16,
    U32,
    U64,
    I8,
    I16,
    I32,
    I64,
    PairU16,
    TripleU16,
    Bytes8,
    Variable
};

struct VVMInstruction {
    VVMOpcode opcode;
    std::array<std::uint8_t, 8> operand_bytes;
    std::uint8_t operand_size;

    constexpr VVMInstruction() noexcept
        : opcode(VVMOpcode::INVALID), operand_bytes{0, 0, 0, 0, 0, 0, 0, 0}, operand_size(0) {}

    explicit constexpr VVMInstruction(VVMOpcode op) noexcept
        : opcode(op), operand_bytes{0, 0, 0, 0, 0, 0, 0, 0}, operand_size(0) {}

    constexpr VVMInstruction(
        VVMOpcode op,
        const std::array<std::uint8_t, 8>& bytes,
        std::uint8_t size) noexcept
        : opcode(op), operand_bytes(bytes), operand_size(size) {}

    constexpr VVMOpcodeRaw rawOpcode() const noexcept {
        return toRawOpcode(opcode);
    }

    constexpr bool isValid() const noexcept {
        return isValidOpcode(opcode) && !isReservedOpcode(opcode);
    }

    constexpr bool hasOperands() const noexcept {
        return operand_size != 0;
    }

    constexpr std::size_t encodedSize() const noexcept {
        return static_cast<std::size_t>(1u + operand_size);
    }

    constexpr std::uint8_t operandByte(std::size_t index) const noexcept {
        return index < operand_bytes.size() ? operand_bytes[index] : 0u;
    }

    constexpr std::uint16_t readU16(std::size_t offset = 0) const noexcept {
        return static_cast<std::uint16_t>(
            static_cast<std::uint16_t>(operandByte(offset)) |
            (static_cast<std::uint16_t>(operandByte(offset + 1)) << 8u));
    }

    constexpr std::uint32_t readU32(std::size_t offset = 0) const noexcept {
        return static_cast<std::uint32_t>(
            static_cast<std::uint32_t>(operandByte(offset)) |
            (static_cast<std::uint32_t>(operandByte(offset + 1)) << 8u) |
            (static_cast<std::uint32_t>(operandByte(offset + 2)) << 16u) |
            (static_cast<std::uint32_t>(operandByte(offset + 3)) << 24u));
    }

    constexpr std::uint64_t readU64(std::size_t offset = 0) const noexcept {
        return static_cast<std::uint64_t>(
            static_cast<std::uint64_t>(operandByte(offset)) |
            (static_cast<std::uint64_t>(operandByte(offset + 1)) << 8u) |
            (static_cast<std::uint64_t>(operandByte(offset + 2)) << 16u) |
            (static_cast<std::uint64_t>(operandByte(offset + 3)) << 24u) |
            (static_cast<std::uint64_t>(operandByte(offset + 4)) << 32u) |
            (static_cast<std::uint64_t>(operandByte(offset + 5)) << 40u) |
            (static_cast<std::uint64_t>(operandByte(offset + 6)) << 48u) |
            (static_cast<std::uint64_t>(operandByte(offset + 7)) << 56u));
    }

    constexpr std::int8_t readI8(std::size_t offset = 0) const noexcept {
        return static_cast<std::int8_t>(operandByte(offset));
    }

    constexpr std::int16_t readI16(std::size_t offset = 0) const noexcept {
        return static_cast<std::int16_t>(readU16(offset));
    }

    constexpr std::int32_t readI32(std::size_t offset = 0) const noexcept {
        return static_cast<std::int32_t>(readU32(offset));
    }

    constexpr std::int64_t readI64(std::size_t offset = 0) const noexcept {
        return static_cast<std::int64_t>(readU64(offset));
    }
};

struct VVMDecodedOperands {
    std::uint16_t a;
    std::uint16_t b;
    std::uint16_t c;
    std::uint8_t extra8;
    std::uint32_t extra32;
    std::uint64_t extra64;

    constexpr VVMDecodedOperands() noexcept
        : a(0), b(0), c(0), extra8(0), extra32(0), extra64(0) {}
};

struct VVMInstructionInfo {
    VVMInstructionFormat format;
    std::size_t fixed_size;
    bool fixed_width;
};

constexpr VVMInstruction makeBareInstruction(VVMOpcode opcode) noexcept {
    return VVMInstruction(opcode);
}

constexpr VVMInstruction makeU8Instruction(VVMOpcode opcode, std::uint8_t value) noexcept {
    return VVMInstruction(opcode, {{value, 0, 0, 0, 0, 0, 0, 0}}, 1);
}

constexpr VVMInstruction makeU16Instruction(VVMOpcode opcode, std::uint16_t value) noexcept {
    return VVMInstruction(
        opcode,
        {{
            static_cast<std::uint8_t>(value & 0xFFu),
            static_cast<std::uint8_t>((value >> 8u) & 0xFFu),
            0, 0, 0, 0, 0, 0
        }},
        2);
}

constexpr VVMInstruction makeU32Instruction(VVMOpcode opcode, std::uint32_t value) noexcept {
    return VVMInstruction(
        opcode,
        {{
            static_cast<std::uint8_t>(value & 0xFFu),
            static_cast<std::uint8_t>((value >> 8u) & 0xFFu),
            static_cast<std::uint8_t>((value >> 16u) & 0xFFu),
            static_cast<std::uint8_t>((value >> 24u) & 0xFFu),
            0, 0, 0, 0
        }},
        4);
}

constexpr VVMInstruction makeI32Instruction(VVMOpcode opcode, std::int32_t value) noexcept {
    return makeU32Instruction(opcode, static_cast<std::uint32_t>(value));
}

constexpr VVMInstruction makeU64Instruction(VVMOpcode opcode, std::uint64_t value) noexcept {
    return VVMInstruction(
        opcode,
        {{
            static_cast<std::uint8_t>(value & 0xFFu),
            static_cast<std::uint8_t>((value >> 8u) & 0xFFu),
            static_cast<std::uint8_t>((value >> 16u) & 0xFFu),
            static_cast<std::uint8_t>((value >> 24u) & 0xFFu),
            static_cast<std::uint8_t>((value >> 32u) & 0xFFu),
            static_cast<std::uint8_t>((value >> 40u) & 0xFFu),
            static_cast<std::uint8_t>((value >> 48u) & 0xFFu),
            static_cast<std::uint8_t>((value >> 56u) & 0xFFu)
        }},
        8);
}

constexpr VVMInstruction makeIndexInstruction(VVMOpcode opcode, std::uint16_t index) noexcept {
    return makeU16Instruction(opcode, index);
}

constexpr VVMInstruction makePairU16Instruction(
    VVMOpcode opcode,
    std::uint16_t first,
    std::uint16_t second) noexcept {
    return VVMInstruction(
        opcode,
        {{
            static_cast<std::uint8_t>(first & 0xFFu),
            static_cast<std::uint8_t>((first >> 8u) & 0xFFu),
            static_cast<std::uint8_t>(second & 0xFFu),
            static_cast<std::uint8_t>((second >> 8u) & 0xFFu),
            0, 0, 0, 0
        }},
        4);
}

constexpr VVMInstruction makeTripleU16Instruction(
    VVMOpcode opcode,
    std::uint16_t first,
    std::uint16_t second,
    std::uint16_t third) noexcept {
    return VVMInstruction(
        opcode,
        {{
            static_cast<std::uint8_t>(first & 0xFFu),
            static_cast<std::uint8_t>((first >> 8u) & 0xFFu),
            static_cast<std::uint8_t>(second & 0xFFu),
            static_cast<std::uint8_t>((second >> 8u) & 0xFFu),
            static_cast<std::uint8_t>(third & 0xFFu),
            static_cast<std::uint8_t>((third >> 8u) & 0xFFu),
            0, 0
        }},
        6);
}

constexpr VVMInstruction makeLocalAndU8Instruction(
    VVMOpcode opcode,
    std::uint16_t local_index,
    std::uint8_t extra) noexcept {
    return VVMInstruction(
        opcode,
        {{
            static_cast<std::uint8_t>(local_index & 0xFFu),
            static_cast<std::uint8_t>((local_index >> 8u) & 0xFFu),
            extra,
            0, 0, 0, 0, 0
        }},
        3);
}

VVMInstructionInfo getInstructionInfo(VVMOpcode opcode) noexcept;
VVMInstructionFormat getInstructionFormat(VVMOpcode opcode) noexcept;
bool isFixedWidthInstruction(VVMOpcode opcode) noexcept;
std::size_t getInstructionFixedSize(VVMOpcode opcode) noexcept;
bool validateInstructionEncoding(const VVMInstruction& instruction) noexcept;
VVMDecodedOperands decodeOperands(const VVMInstruction& instruction) noexcept;
std::string formatInstruction(const VVMInstruction& instruction);

} /* namespace vvm */
} /* namespace veyra */

#endif /* VEYRA_VVM_VVMINSTRUCTION_H */