#include "veyra/VVM/VVMInstruction.h"

/* Copyright (C) Rajdeep Chatterjee / SalesAutoMate(TM), 2025-2026 */

#include <iomanip>
#include <sstream>

namespace veyra {
namespace vvm {
namespace {

constexpr VVMInstructionInfo makeInstructionInfo(
    VVMInstructionFormat format,
    std::size_t fixed_size,
    bool fixed_width) noexcept {
    return VVMInstructionInfo{format, fixed_size, fixed_width};
}

constexpr VVMInstructionInfo kInvalidInstructionInfo =
    makeInstructionInfo(VVMInstructionFormat::Invalid, 0, false);

constexpr VVMInstructionInfo getInstructionInfoForEncoding(
    VVMOperandEncoding encoding) noexcept {
    switch (encoding) {
        case VVMOperandEncoding::None:
            return makeInstructionInfo(VVMInstructionFormat::Bare, 1, true);

        case VVMOperandEncoding::U8:
            return makeInstructionInfo(VVMInstructionFormat::U8, 2, true);
        case VVMOperandEncoding::I8:
            return makeInstructionInfo(VVMInstructionFormat::I8, 2, true);

        case VVMOperandEncoding::U16:
        case VVMOperandEncoding::I16:
        case VVMOperandEncoding::LocalIndexU16:
        case VVMOperandEncoding::GlobalIndexU16:
        case VVMOperandEncoding::ConstIndexU16:
        case VVMOperandEncoding::FunctionIndexU16:
        case VVMOperandEncoding::TypeIndexU16:
        case VVMOperandEncoding::FieldIndexU16:
        case VVMOperandEncoding::VariantIndexU16:
        case VVMOperandEncoding::ImportIndexU16:
        case VVMOperandEncoding::ExportIndexU16:
        case VVMOperandEncoding::BlockIndexU16:
        case VVMOperandEncoding::JumpOffsetI16:
            return makeInstructionInfo(VVMInstructionFormat::U16, 3, true);

        case VVMOperandEncoding::U32:
        case VVMOperandEncoding::I32:
        case VVMOperandEncoding::JumpOffsetI32:
            return makeInstructionInfo(VVMInstructionFormat::U32, 5, true);

        case VVMOperandEncoding::U64:
        case VVMOperandEncoding::I64:
            return makeInstructionInfo(VVMInstructionFormat::U64, 9, true);

        case VVMOperandEncoding::LocalAndU8:
            return makeInstructionInfo(VVMInstructionFormat::Bytes8, 4, true);

        case VVMOperandEncoding::LocalAndLocal:
        case VVMOperandEncoding::TypeAndU16:
            return makeInstructionInfo(VVMInstructionFormat::PairU16, 5, true);

        case VVMOperandEncoding::CallSite:
        case VVMOperandEncoding::Custom:
            return makeInstructionInfo(VVMInstructionFormat::Variable, 0, false);
    }

    return kInvalidInstructionInfo;
}

constexpr std::size_t getExpectedOperandSize(VVMOperandEncoding encoding) noexcept {
    switch (encoding) {
        case VVMOperandEncoding::None:
            return 0;

        case VVMOperandEncoding::U8:
        case VVMOperandEncoding::I8:
            return 1;

        case VVMOperandEncoding::U16:
        case VVMOperandEncoding::I16:
        case VVMOperandEncoding::LocalIndexU16:
        case VVMOperandEncoding::GlobalIndexU16:
        case VVMOperandEncoding::ConstIndexU16:
        case VVMOperandEncoding::FunctionIndexU16:
        case VVMOperandEncoding::TypeIndexU16:
        case VVMOperandEncoding::FieldIndexU16:
        case VVMOperandEncoding::VariantIndexU16:
        case VVMOperandEncoding::ImportIndexU16:
        case VVMOperandEncoding::ExportIndexU16:
        case VVMOperandEncoding::BlockIndexU16:
        case VVMOperandEncoding::JumpOffsetI16:
            return 2;

        case VVMOperandEncoding::U32:
        case VVMOperandEncoding::I32:
        case VVMOperandEncoding::JumpOffsetI32:
            return 4;

        case VVMOperandEncoding::U64:
        case VVMOperandEncoding::I64:
            return 8;

        case VVMOperandEncoding::LocalAndU8:
            return 3;

        case VVMOperandEncoding::LocalAndLocal:
        case VVMOperandEncoding::TypeAndU16:
            return 4;

        case VVMOperandEncoding::CallSite:
        case VVMOperandEncoding::Custom:
            return 0;
    }

    return 0;
}

inline void appendHexByte(std::ostringstream& out, std::uint8_t value) {
    out << "0x"
        << std::uppercase
        << std::hex
        << std::setw(2)
        << std::setfill('0')
        << static_cast<unsigned>(value)
        << std::dec;
}

} // namespace

VVMInstructionInfo getInstructionInfo(VVMOpcode opcode) noexcept {
    if (!isValidOpcode(opcode) || isReservedOpcode(opcode)) {
        return kInvalidInstructionInfo;
    }

    const VVMOperandEncoding encoding = getOpcodeOperandEncoding(opcode);
    return getInstructionInfoForEncoding(encoding);
}

VVMInstructionFormat getInstructionFormat(VVMOpcode opcode) noexcept {
    return getInstructionInfo(opcode).format;
}

bool isFixedWidthInstruction(VVMOpcode opcode) noexcept {
    return getInstructionInfo(opcode).fixed_width;
}

std::size_t getInstructionFixedSize(VVMOpcode opcode) noexcept {
    return getInstructionInfo(opcode).fixed_size;
}

bool validateInstructionEncoding(const VVMInstruction& instruction) noexcept {
    if (!instruction.isValid()) {
        return false;
    }

    const VVMOpcode opcode = instruction.opcode;
    const VVMOperandEncoding encoding = getOpcodeOperandEncoding(opcode);

    if (encoding == VVMOperandEncoding::CallSite ||
        encoding == VVMOperandEncoding::Custom) {
        return true;
    }

    const std::size_t expected_size = getExpectedOperandSize(encoding);
    return instruction.operand_size == expected_size;
}

VVMDecodedOperands decodeOperands(const VVMInstruction& instruction) noexcept {
    VVMDecodedOperands decoded;
    const VVMOperandEncoding encoding = getOpcodeOperandEncoding(instruction.opcode);

    switch (encoding) {
        case VVMOperandEncoding::None:
            break;

        case VVMOperandEncoding::U8:
        case VVMOperandEncoding::I8:
            decoded.extra8 = instruction.operandByte(0);
            break;

        case VVMOperandEncoding::U16:
        case VVMOperandEncoding::I16:
        case VVMOperandEncoding::LocalIndexU16:
        case VVMOperandEncoding::GlobalIndexU16:
        case VVMOperandEncoding::ConstIndexU16:
        case VVMOperandEncoding::FunctionIndexU16:
        case VVMOperandEncoding::TypeIndexU16:
        case VVMOperandEncoding::FieldIndexU16:
        case VVMOperandEncoding::VariantIndexU16:
        case VVMOperandEncoding::ImportIndexU16:
        case VVMOperandEncoding::ExportIndexU16:
        case VVMOperandEncoding::BlockIndexU16:
        case VVMOperandEncoding::JumpOffsetI16:
            decoded.a = instruction.readU16(0);
            break;

        case VVMOperandEncoding::U32:
        case VVMOperandEncoding::I32:
        case VVMOperandEncoding::JumpOffsetI32:
            decoded.extra32 = instruction.readU32(0);
            break;

        case VVMOperandEncoding::U64:
        case VVMOperandEncoding::I64:
            decoded.extra64 = instruction.readU64(0);
            break;

        case VVMOperandEncoding::LocalAndU8:
            decoded.a = instruction.readU16(0);
            decoded.extra8 = instruction.operandByte(2);
            break;

        case VVMOperandEncoding::LocalAndLocal:
        case VVMOperandEncoding::TypeAndU16:
            decoded.a = instruction.readU16(0);
            decoded.b = instruction.readU16(2);
            break;

        case VVMOperandEncoding::CallSite:
        case VVMOperandEncoding::Custom:
            for (std::size_t i = 0; i < instruction.operand_size && i < 8; ++i) {
                decoded.extra64 |=
                    (static_cast<std::uint64_t>(instruction.operandByte(i)) << (i * 8u));
            }
            break;
    }

    return decoded;
}

std::string formatInstruction(const VVMInstruction& instruction) {
    std::ostringstream out;
    out << getOpcodeName(instruction.opcode);

    if (!instruction.hasOperands()) {
        return out.str();
    }

    const VVMOperandEncoding encoding = getOpcodeOperandEncoding(instruction.opcode);
    const VVMDecodedOperands decoded = decodeOperands(instruction);

    out << ' ';

    switch (encoding) {
        case VVMOperandEncoding::None:
            break;

        case VVMOperandEncoding::U8:
            out << static_cast<unsigned>(decoded.extra8);
            break;
        case VVMOperandEncoding::I8:
            out << static_cast<int>(instruction.readI8(0));
            break;

        case VVMOperandEncoding::U16:
        case VVMOperandEncoding::LocalIndexU16:
        case VVMOperandEncoding::GlobalIndexU16:
        case VVMOperandEncoding::ConstIndexU16:
        case VVMOperandEncoding::FunctionIndexU16:
        case VVMOperandEncoding::TypeIndexU16:
        case VVMOperandEncoding::FieldIndexU16:
        case VVMOperandEncoding::VariantIndexU16:
        case VVMOperandEncoding::ImportIndexU16:
        case VVMOperandEncoding::ExportIndexU16:
        case VVMOperandEncoding::BlockIndexU16:
            out << decoded.a;
            break;

        case VVMOperandEncoding::I16:
        case VVMOperandEncoding::JumpOffsetI16:
            out << instruction.readI16(0);
            break;

        case VVMOperandEncoding::U32:
            out << decoded.extra32;
            break;

        case VVMOperandEncoding::I32:
        case VVMOperandEncoding::JumpOffsetI32:
            out << instruction.readI32(0);
            break;

        case VVMOperandEncoding::U64:
            out << decoded.extra64;
            break;

        case VVMOperandEncoding::I64:
            out << instruction.readI64(0);
            break;

        case VVMOperandEncoding::LocalAndU8:
            out << decoded.a << ", " << static_cast<unsigned>(decoded.extra8);
            break;

        case VVMOperandEncoding::LocalAndLocal:
        case VVMOperandEncoding::TypeAndU16:
            out << decoded.a << ", " << decoded.b;
            break;

        case VVMOperandEncoding::CallSite:
        case VVMOperandEncoding::Custom:
            out << '[';
            for (std::size_t i = 0; i < instruction.operand_size; ++i) {
                if (i != 0) {
                    out << ' ';
                }
                appendHexByte(out, instruction.operandByte(i));
            }
            out << ']';
            break;
    }

    return out.str();
}

} // namespace vvm
} // namespace veyra