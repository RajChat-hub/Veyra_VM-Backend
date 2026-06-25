#ifndef VEYRA_VVM_VVMOPCODE_H
#define VEYRA_VVM_VVMOPCODE_H

/*
 * VVMOpcode.h
 * Veyra(TM) Virtual Machine Opcode Definitions
 *
 * SalesAutoMate(TM)
 * Copyright (C) Rajdeep Chatterjee / SalesAutoMate(TM), 2025-2026
 *
 * Purpose
 * -------
 * Defines the canonical opcode set for VeyraVM (VVM).
 *
 * Design goals
 * ------------
 * - stable v0.1 opcode contract
 * - stack-machine friendly
 * - verifier friendly
 * - deterministic decoding
 * - explicit control-flow semantics
 * - extensible without destabilizing existing opcodes
 * - suitable for interpreter now, JIT/AOT later
 *
 * High-level execution model
 * --------------------------
 * VeyraVM is a typed stack-based virtual machine.
 *
 * Each function body operates over:
 *   - a local slot array
 *   - an operand stack
 *   - an instruction stream
 *   - constant pool references
 *
 * Instruction encoding policy
 * ---------------------------
 * - Each instruction begins with a single-byte opcode.
 * - Optional operands follow according to opcode format metadata.
 * - Endianness of multi-byte immediates is defined by the module format,
 *   not by this header.
 *
 * ABI / verifier notes
 * --------------------
 * - Many instructions are type-directed and validated by the verifier.
 * - "Typed opcode families" are intentionally explicit in v0.1 to keep
 *   the interpreter simple and validation robust.
 * - Future opcode additions should preserve existing numeric assignments.
 */

#include <cstdint>
#include <cstddef>

namespace veyra {
namespace vvm {

/* ========================================================================= */
/* Opcode numeric type                                                       */
/* ========================================================================= */

using VVMOpcodeRaw = std::uint8_t;

/* ========================================================================= */
/* Opcode categories                                                         */
/* ========================================================================= */

enum class VVMOpcodeCategory : std::uint8_t {
    Invalid = 0,

    Control,
    Stack,
    Constant,
    Local,
    Global,
    Arithmetic,
    Comparison,
    Logical,
    Conversion,
    Aggregate,
    Enum,
    Reference,
    Call,
    Module,
    Memory,
    Debug,
    Reserved
};

/* ========================================================================= */
/* Operand encoding kinds                                                    */
/* ========================================================================= */

enum class VVMOperandEncoding : std::uint8_t {
    None = 0,

    /* Single immediate operands */
    U8,
    U16,
    U32,
    U64,
    I8,
    I16,
    I32,
    I64,

    /* Compound or indexed forms */
    LocalIndexU16,
    GlobalIndexU16,
    ConstIndexU16,
    FunctionIndexU16,
    TypeIndexU16,
    FieldIndexU16,
    VariantIndexU16,
    ImportIndexU16,
    ExportIndexU16,
    BlockIndexU16,

    /* Jump displacement / target encoding */
    JumpOffsetI16,
    JumpOffsetI32,

    /* Structured encodings resolved by decoder */
    LocalAndU8,
    LocalAndLocal,
    TypeAndU16,
    CallSite,
    Custom
};

/* ========================================================================= */
/* Stack behavior classification                                             */
/* ========================================================================= */

enum class VVMStackEffectKind : std::uint8_t {
    Unknown = 0,
    Fixed,
    Variable,
    Terminator
};

struct VVMStackEffect {
    VVMStackEffectKind kind;
    std::int8_t pops;
    std::int8_t pushes;

    constexpr VVMStackEffect(
        VVMStackEffectKind kind_ = VVMStackEffectKind::Unknown,
        std::int8_t pops_ = -1,
        std::int8_t pushes_ = -1) noexcept
        : kind(kind_), pops(pops_), pushes(pushes_) {}
};

/* ========================================================================= */
/* Opcode definition                                                         */
/* ========================================================================= */

enum class VVMOpcode : VVMOpcodeRaw {
    /* --------------------------------------------------------------------- */
    /* 0x00 - 0x0F : control / no-op / termination                           */
    /* --------------------------------------------------------------------- */

    INVALID         = 0x00,
    NOP             = 0x01,
    TRAP            = 0x02,
    UNREACHABLE     = 0x03,

    RET_VOID        = 0x04,
    RET             = 0x05,

    JMP             = 0x06,
    JMP_TRUE        = 0x07,
    JMP_FALSE       = 0x08,

    SWITCH_I32      = 0x09,

    HALT            = 0x0A,

    /* 0x0B - 0x0F reserved */
    RESERVED_0B     = 0x0B,
    RESERVED_0C     = 0x0C,
    RESERVED_0D     = 0x0D,
    RESERVED_0E     = 0x0E,
    RESERVED_0F     = 0x0F,

    /* --------------------------------------------------------------------- */
    /* 0x10 - 0x1F : stack manipulation                                      */
    /* --------------------------------------------------------------------- */

    POP             = 0x10,
    POP_N           = 0x11,
    DUP             = 0x12,
    DUP_X1          = 0x13,
    DUP_X2          = 0x14,
    SWAP            = 0x15,

    /* 0x16 - 0x1F reserved */
    RESERVED_16     = 0x16,
    RESERVED_17     = 0x17,
    RESERVED_18     = 0x18,
    RESERVED_19     = 0x19,
    RESERVED_1A     = 0x1A,
    RESERVED_1B     = 0x1B,
    RESERVED_1C     = 0x1C,
    RESERVED_1D     = 0x1D,
    RESERVED_1E     = 0x1E,
    RESERVED_1F     = 0x1F,

    /* --------------------------------------------------------------------- */
    /* 0x20 - 0x3F : constants / immediates                                  */
    /* --------------------------------------------------------------------- */

    CONST_NULL      = 0x20, /* future-safe placeholder if null-like value appears */
    CONST_TRUE      = 0x21,
    CONST_FALSE     = 0x22,

    CONST_I8        = 0x23,
    CONST_I16       = 0x24,
    CONST_I32       = 0x25,
    CONST_I64       = 0x26,

    CONST_U8        = 0x27,
    CONST_U16       = 0x28,
    CONST_U32       = 0x29,
    CONST_U64       = 0x2A,

    CONST_F32       = 0x2B,
    CONST_F64       = 0x2C,

    CONST_POOL      = 0x2D,
    CONST_STR       = 0x2E,
    CONST_ZERO      = 0x2F,

    /* small integer fast-paths */
    CONST_I32_M1    = 0x30,
    CONST_I32_0     = 0x31,
    CONST_I32_1     = 0x32,
    CONST_I32_2     = 0x33,
    CONST_I32_3     = 0x34,
    CONST_I32_4     = 0x35,
    CONST_I32_5     = 0x36,

    CONST_I64_0     = 0x37,
    CONST_I64_1     = 0x38,

    CONST_F32_0     = 0x39,
    CONST_F32_1     = 0x3A,
    CONST_F64_0     = 0x3B,
    CONST_F64_1     = 0x3C,

    /* 0x3D - 0x3F reserved */
    RESERVED_3D     = 0x3D,
    RESERVED_3E     = 0x3E,
    RESERVED_3F     = 0x3F,

    /* --------------------------------------------------------------------- */
    /* 0x40 - 0x4F : locals                                                  */
    /* --------------------------------------------------------------------- */

    LOAD_LOCAL      = 0x40,
    STORE_LOCAL     = 0x41,
    LOAD_LOCAL_0    = 0x42,
    LOAD_LOCAL_1    = 0x43,
    LOAD_LOCAL_2    = 0x44,
    LOAD_LOCAL_3    = 0x45,
    STORE_LOCAL_0   = 0x46,
    STORE_LOCAL_1   = 0x47,
    STORE_LOCAL_2   = 0x48,
    STORE_LOCAL_3   = 0x49,

    ADDR_LOCAL      = 0x4A,

    /* 0x4B - 0x4F reserved */
    RESERVED_4B     = 0x4B,
    RESERVED_4C     = 0x4C,
    RESERVED_4D     = 0x4D,
    RESERVED_4E     = 0x4E,
    RESERVED_4F     = 0x4F,

    /* --------------------------------------------------------------------- */
    /* 0x50 - 0x5F : globals / module state                                  */
    /* --------------------------------------------------------------------- */

    LOAD_GLOBAL     = 0x50,
    STORE_GLOBAL    = 0x51,
    ADDR_GLOBAL     = 0x52,

    LOAD_IMPORT     = 0x53,
    LOAD_EXPORT     = 0x54,

    INIT_GLOBAL     = 0x55,

    /* 0x56 - 0x5F reserved */
    RESERVED_56     = 0x56,
    RESERVED_57     = 0x57,
    RESERVED_58     = 0x58,
    RESERVED_59     = 0x59,
    RESERVED_5A     = 0x5A,
    RESERVED_5B     = 0x5B,
    RESERVED_5C     = 0x5C,
    RESERVED_5D     = 0x5D,
    RESERVED_5E     = 0x5E,
    RESERVED_5F     = 0x5F,

    /* --------------------------------------------------------------------- */
    /* 0x60 - 0x8F : arithmetic                                              */
    /* --------------------------------------------------------------------- */

    IADD            = 0x60,
    ISUB            = 0x61,
    IMUL            = 0x62,
    IDIV            = 0x63,
    IREM            = 0x64,
    INEG            = 0x65,

    UDIV            = 0x66,
    UREM            = 0x67,

    FADD            = 0x68,
    FSUB            = 0x69,
    FMUL            = 0x6A,
    FDIV            = 0x6B,
    FNEG            = 0x6C,

    BAND            = 0x6D,
    BOR             = 0x6E,
    BXOR            = 0x6F,
    BNOT            = 0x70,

    SHL             = 0x71,
    SHR             = 0x72,
    SAR             = 0x73,

    INC_I32         = 0x74,
    DEC_I32         = 0x75,

    /* 0x76 - 0x8F reserved */
    RESERVED_76     = 0x76,
    RESERVED_77     = 0x77,
    RESERVED_78     = 0x78,
    RESERVED_79     = 0x79,
    RESERVED_7A     = 0x7A,
    RESERVED_7B     = 0x7B,
    RESERVED_7C     = 0x7C,
    RESERVED_7D     = 0x7D,
    RESERVED_7E     = 0x7E,
    RESERVED_7F     = 0x7F,
    RESERVED_80     = 0x80,
    RESERVED_81     = 0x81,
    RESERVED_82     = 0x82,
    RESERVED_83     = 0x83,
    RESERVED_84     = 0x84,
    RESERVED_85     = 0x85,
    RESERVED_86     = 0x86,
    RESERVED_87     = 0x87,
    RESERVED_88     = 0x88,
    RESERVED_89     = 0x89,
    RESERVED_8A     = 0x8A,
    RESERVED_8B     = 0x8B,
    RESERVED_8C     = 0x8C,
    RESERVED_8D     = 0x8D,
    RESERVED_8E     = 0x8E,
    RESERVED_8F     = 0x8F,

    /* --------------------------------------------------------------------- */
    /* 0x90 - 0xAF : comparisons / boolean tests                             */
    /* --------------------------------------------------------------------- */

    ICMP_EQ         = 0x90,
    ICMP_NE         = 0x91,
    ICMP_LT         = 0x92,
    ICMP_LE         = 0x93,
    ICMP_GT         = 0x94,
    ICMP_GE         = 0x95,

    UCMP_LT         = 0x96,
    UCMP_LE         = 0x97,
    UCMP_GT         = 0x98,
    UCMP_GE         = 0x99,

    FCMP_EQ         = 0x9A,
    FCMP_NE         = 0x9B,
    FCMP_LT         = 0x9C,
    FCMP_LE         = 0x9D,
    FCMP_GT         = 0x9E,
    FCMP_GE         = 0x9F,

    IS_ZERO         = 0xA0,
    IS_NONZERO      = 0xA1,

    /* 0xA2 - 0xAF reserved */
    RESERVED_A2     = 0xA2,
    RESERVED_A3     = 0xA3,
    RESERVED_A4     = 0xA4,
    RESERVED_A5     = 0xA5,
    RESERVED_A6     = 0xA6,
    RESERVED_A7     = 0xA7,
    RESERVED_A8     = 0xA8,
    RESERVED_A9     = 0xA9,
    RESERVED_AA     = 0xAA,
    RESERVED_AB     = 0xAB,
    RESERVED_AC     = 0xAC,
    RESERVED_AD     = 0xAD,
    RESERVED_AE     = 0xAE,
    RESERVED_AF     = 0xAF,

    /* --------------------------------------------------------------------- */
    /* 0xB0 - 0xCF : conversions / casts                                     */
    /* --------------------------------------------------------------------- */

    I32_TO_I64      = 0xB0,
    I64_TO_I32      = 0xB1,
    U32_TO_U64      = 0xB2,
    U64_TO_U32      = 0xB3,

    I32_TO_F32      = 0xB4,
    I32_TO_F64      = 0xB5,
    I64_TO_F32      = 0xB6,
    I64_TO_F64      = 0xB7,

    U32_TO_F32      = 0xB8,
    U32_TO_F64      = 0xB9,
    U64_TO_F32      = 0xBA,
    U64_TO_F64      = 0xBB,

    F32_TO_I32      = 0xBC,
    F32_TO_I64      = 0xBD,
    F64_TO_I32      = 0xBE,
    F64_TO_I64      = 0xBF,

    F32_TO_F64      = 0xC0,
    F64_TO_F32      = 0xC1,

    ZEXT            = 0xC2,
    SEXT            = 0xC3,
    TRUNC           = 0xC4,

    BITCAST         = 0xC5,
    CHECKED_CAST    = 0xC6,

    /* 0xC7 - 0xCF reserved */
    RESERVED_C7     = 0xC7,
    RESERVED_C8     = 0xC8,
    RESERVED_C9     = 0xC9,
    RESERVED_CA     = 0xCA,
    RESERVED_CB     = 0xCB,
    RESERVED_CC     = 0xCC,
    RESERVED_CD     = 0xCD,
    RESERVED_CE     = 0xCE,
    RESERVED_CF     = 0xCF,

    /* --------------------------------------------------------------------- */
    /* 0xD0 - 0xDF : aggregate / structs / arrays                            */
    /* --------------------------------------------------------------------- */

    STRUCT_NEW      = 0xD0,
    STRUCT_GET      = 0xD1,
    STRUCT_SET      = 0xD2,

    ARRAY_NEW_FIXED = 0xD3,
    ARRAY_LEN       = 0xD4,
    ARRAY_GET       = 0xD5,
    ARRAY_SET       = 0xD6,

    /* 0xD7 - 0xDF reserved */
    RESERVED_D7     = 0xD7,
    RESERVED_D8     = 0xD8,
    RESERVED_D9     = 0xD9,
    RESERVED_DA     = 0xDA,
    RESERVED_DB     = 0xDB,
    RESERVED_DC     = 0xDC,
    RESERVED_DD     = 0xDD,
    RESERVED_DE     = 0xDE,
    RESERVED_DF     = 0xDF,

    /* --------------------------------------------------------------------- */
    /* 0xE0 - 0xE7 : enum operations                                         */
    /* --------------------------------------------------------------------- */

    ENUM_NEW        = 0xE0,
    ENUM_TAG        = 0xE1,
    ENUM_GET_PAYLOAD= 0xE2,
    ENUM_IS         = 0xE3,

    /* 0xE4 - 0xE7 reserved */
    RESERVED_E4     = 0xE4,
    RESERVED_E5     = 0xE5,
    RESERVED_E6     = 0xE6,
    RESERVED_E7     = 0xE7,

    /* --------------------------------------------------------------------- */
    /* 0xE8 - 0xEF : reference / safe indirection                            */
    /* --------------------------------------------------------------------- */

    REF_OF          = 0xE8,
    LOAD_REF        = 0xE9,
    STORE_REF       = 0xEA,
    REF_NULL        = 0xEB,

    /* 0xEC - 0xEF reserved */
    RESERVED_EC     = 0xEC,
    RESERVED_ED     = 0xED,
    RESERVED_EE     = 0xEE,
    RESERVED_EF     = 0xEF,

    /* --------------------------------------------------------------------- */
    /* 0xF0 - 0xF7 : call / invoke                                           */
    /* --------------------------------------------------------------------- */

    CALL            = 0xF0,
    CALL_INDIRECT   = 0xF1,
    CALL_EXTERN     = 0xF2,
    CALL_IMPORT     = 0xF3,

    /* 0xF4 - 0xF7 reserved */
    RESERVED_F4     = 0xF4,
    RESERVED_F5     = 0xF5,
    RESERVED_F6     = 0xF6,
    RESERVED_F7     = 0xF7,

    /* --------------------------------------------------------------------- */
    /* 0xF8 - 0xFF : debug / implementation reserve                          */
    /* --------------------------------------------------------------------- */

    DBG_LINE        = 0xF8,
    DBG_FILE        = 0xF9,
    DBG_LOCAL       = 0xFA,

    RESERVED_FB     = 0xFB,
    RESERVED_FC     = 0xFC,
    RESERVED_FD     = 0xFD,
    RESERVED_FE     = 0xFE,
    RESERVED_FF     = 0xFF
};

/* ========================================================================= */
/* Opcode descriptor                                                         */
/* ========================================================================= */

struct VVMOpcodeInfo {
    VVMOpcode opcode;
    const char* name;
    VVMOpcodeCategory category;
    VVMOperandEncoding operand_encoding;
    VVMStackEffect stack_effect;
    bool is_terminator;
    bool is_branch;
    bool is_call;
    bool verifier_sensitive;
};

/* ========================================================================= */
/* Classification helpers                                                    */
/* ========================================================================= */

constexpr VVMOpcodeRaw toRawOpcode(VVMOpcode opcode) noexcept {
    return static_cast<VVMOpcodeRaw>(opcode);
}

constexpr bool isValidOpcode(VVMOpcode opcode) noexcept {
    return opcode != VVMOpcode::INVALID;
}

constexpr bool isReservedOpcode(VVMOpcode opcode) noexcept {
    switch (opcode) {
        case VVMOpcode::RESERVED_0B:
        case VVMOpcode::RESERVED_0C:
        case VVMOpcode::RESERVED_0D:
        case VVMOpcode::RESERVED_0E:
        case VVMOpcode::RESERVED_0F:
        case VVMOpcode::RESERVED_16:
        case VVMOpcode::RESERVED_17:
        case VVMOpcode::RESERVED_18:
        case VVMOpcode::RESERVED_19:
        case VVMOpcode::RESERVED_1A:
        case VVMOpcode::RESERVED_1B:
        case VVMOpcode::RESERVED_1C:
        case VVMOpcode::RESERVED_1D:
        case VVMOpcode::RESERVED_1E:
        case VVMOpcode::RESERVED_1F:
        case VVMOpcode::RESERVED_3D:
        case VVMOpcode::RESERVED_3E:
        case VVMOpcode::RESERVED_3F:
        case VVMOpcode::RESERVED_4B:
        case VVMOpcode::RESERVED_4C:
        case VVMOpcode::RESERVED_4D:
        case VVMOpcode::RESERVED_4E:
        case VVMOpcode::RESERVED_4F:
        case VVMOpcode::RESERVED_56:
        case VVMOpcode::RESERVED_57:
        case VVMOpcode::RESERVED_58:
        case VVMOpcode::RESERVED_59:
        case VVMOpcode::RESERVED_5A:
        case VVMOpcode::RESERVED_5B:
        case VVMOpcode::RESERVED_5C:
        case VVMOpcode::RESERVED_5D:
        case VVMOpcode::RESERVED_5E:
        case VVMOpcode::RESERVED_5F:
        case VVMOpcode::RESERVED_76:
        case VVMOpcode::RESERVED_77:
        case VVMOpcode::RESERVED_78:
        case VVMOpcode::RESERVED_79:
        case VVMOpcode::RESERVED_7A:
        case VVMOpcode::RESERVED_7B:
        case VVMOpcode::RESERVED_7C:
        case VVMOpcode::RESERVED_7D:
        case VVMOpcode::RESERVED_7E:
        case VVMOpcode::RESERVED_7F:
        case VVMOpcode::RESERVED_80:
        case VVMOpcode::RESERVED_81:
        case VVMOpcode::RESERVED_82:
        case VVMOpcode::RESERVED_83:
        case VVMOpcode::RESERVED_84:
        case VVMOpcode::RESERVED_85:
        case VVMOpcode::RESERVED_86:
        case VVMOpcode::RESERVED_87:
        case VVMOpcode::RESERVED_88:
        case VVMOpcode::RESERVED_89:
        case VVMOpcode::RESERVED_8A:
        case VVMOpcode::RESERVED_8B:
        case VVMOpcode::RESERVED_8C:
        case VVMOpcode::RESERVED_8D:
        case VVMOpcode::RESERVED_8E:
        case VVMOpcode::RESERVED_8F:
        case VVMOpcode::RESERVED_A2:
        case VVMOpcode::RESERVED_A3:
        case VVMOpcode::RESERVED_A4:
        case VVMOpcode::RESERVED_A5:
        case VVMOpcode::RESERVED_A6:
        case VVMOpcode::RESERVED_A7:
        case VVMOpcode::RESERVED_A8:
        case VVMOpcode::RESERVED_A9:
        case VVMOpcode::RESERVED_AA:
        case VVMOpcode::RESERVED_AB:
        case VVMOpcode::RESERVED_AC:
        case VVMOpcode::RESERVED_AD:
        case VVMOpcode::RESERVED_AE:
        case VVMOpcode::RESERVED_AF:
        case VVMOpcode::RESERVED_C7:
        case VVMOpcode::RESERVED_C8:
        case VVMOpcode::RESERVED_C9:
        case VVMOpcode::RESERVED_CA:
        case VVMOpcode::RESERVED_CB:
        case VVMOpcode::RESERVED_CC:
        case VVMOpcode::RESERVED_CD:
        case VVMOpcode::RESERVED_CE:
        case VVMOpcode::RESERVED_CF:
        case VVMOpcode::RESERVED_D7:
        case VVMOpcode::RESERVED_D8:
        case VVMOpcode::RESERVED_D9:
        case VVMOpcode::RESERVED_DA:
        case VVMOpcode::RESERVED_DB:
        case VVMOpcode::RESERVED_DC:
        case VVMOpcode::RESERVED_DD:
        case VVMOpcode::RESERVED_DE:
        case VVMOpcode::RESERVED_DF:
        case VVMOpcode::RESERVED_E4:
        case VVMOpcode::RESERVED_E5:
        case VVMOpcode::RESERVED_E6:
        case VVMOpcode::RESERVED_E7:
        case VVMOpcode::RESERVED_EC:
        case VVMOpcode::RESERVED_ED:
        case VVMOpcode::RESERVED_EE:
        case VVMOpcode::RESERVED_EF:
        case VVMOpcode::RESERVED_F4:
        case VVMOpcode::RESERVED_F5:
        case VVMOpcode::RESERVED_F6:
        case VVMOpcode::RESERVED_F7:
        case VVMOpcode::RESERVED_FB:
        case VVMOpcode::RESERVED_FC:
        case VVMOpcode::RESERVED_FD:
        case VVMOpcode::RESERVED_FE:
        case VVMOpcode::RESERVED_FF:
            return true;
        default:
            return false;
    }
}

constexpr bool isBranchOpcode(VVMOpcode opcode) noexcept {
    switch (opcode) {
        case VVMOpcode::JMP:
        case VVMOpcode::JMP_TRUE:
        case VVMOpcode::JMP_FALSE:
        case VVMOpcode::SWITCH_I32:
            return true;
        default:
            return false;
    }
}

constexpr bool isTerminatorOpcode(VVMOpcode opcode) noexcept {
    switch (opcode) {
        case VVMOpcode::RET_VOID:
        case VVMOpcode::RET:
        case VVMOpcode::JMP:
        case VVMOpcode::JMP_TRUE:
        case VVMOpcode::JMP_FALSE:
        case VVMOpcode::SWITCH_I32:
        case VVMOpcode::TRAP:
        case VVMOpcode::UNREACHABLE:
        case VVMOpcode::HALT:
            return true;
        default:
            return false;
    }
}

constexpr bool isCallOpcode(VVMOpcode opcode) noexcept {
    switch (opcode) {
        case VVMOpcode::CALL:
        case VVMOpcode::CALL_INDIRECT:
        case VVMOpcode::CALL_EXTERN:
        case VVMOpcode::CALL_IMPORT:
            return true;
        default:
            return false;
    }
}

constexpr bool isDebugOpcode(VVMOpcode opcode) noexcept {
    switch (opcode) {
        case VVMOpcode::DBG_LINE:
        case VVMOpcode::DBG_FILE:
        case VVMOpcode::DBG_LOCAL:
            return true;
        default:
            return false;
    }
}

/* ========================================================================= */
/* Public query interface                                                    */
/* ========================================================================= */

/*
 * Returns the stable textual mnemonic for the given opcode.
 * Never returns nullptr. Unknown opcodes should map to "invalid".
 */
const char* getOpcodeName(VVMOpcode opcode) noexcept;

/*
 * Returns static metadata describing the opcode.
 * The returned reference is valid for the process lifetime.
 */
const VVMOpcodeInfo& getOpcodeInfo(VVMOpcode opcode) noexcept;

/*
 * Returns true if the raw opcode byte corresponds to a known non-invalid
 * opcode value in the current VVM version.
 */
bool isKnownOpcodeByte(VVMOpcodeRaw raw) noexcept;

/*
 * Returns the opcode category for a given opcode.
 */
VVMOpcodeCategory getOpcodeCategory(VVMOpcode opcode) noexcept;

/*
 * Returns the operand encoding class used by the opcode.
 */
VVMOperandEncoding getOpcodeOperandEncoding(VVMOpcode opcode) noexcept;

/*
 * Returns compile-time/metadata-defined stack effect information.
 *
 * For variable-arity instructions, the returned effect kind is Variable.
 */
VVMStackEffect getOpcodeStackEffect(VVMOpcode opcode) noexcept;

/*
 * Returns the nominal encoded size in bytes for fixed-width instructions.
 *
 * For variable-sized instructions, returns 0.
 */
std::size_t getFixedOpcodeSize(VVMOpcode opcode) noexcept;

/* ========================================================================= */
/* Version contract                                                          */
/* ========================================================================= */

constexpr std::uint16_t VVM_OPCODE_SET_MAJOR = 0;
constexpr std::uint16_t VVM_OPCODE_SET_MINOR = 1;

/*
 * Stable opcode set identifier for embedding into module metadata,
 * verifier diagnostics, or tooling outputs.
 */
constexpr const char* VVM_OPCODE_SET_NAME = "vvm-opcodes-v0.1";

} /* namespace vvm */
} /* namespace veyra */

#endif /* VEYRA_VVM_VVMOPCODE_H */