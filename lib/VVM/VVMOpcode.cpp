#include "veyra/VVM/VVMOpcode.h"

namespace veyra {
namespace vvm {
namespace {

constexpr VVMStackEffect fixedEffect(std::int8_t pops, std::int8_t pushes) noexcept {
    return VVMStackEffect{VVMStackEffectKind::Fixed, pops, pushes};
}

constexpr VVMStackEffect variableEffect() noexcept {
    return VVMStackEffect{VVMStackEffectKind::Variable, -1, -1};
}

constexpr VVMStackEffect terminatorEffect(std::int8_t pops = -1, std::int8_t pushes = 0) noexcept {
    return VVMStackEffect{VVMStackEffectKind::Terminator, pops, pushes};
}

constexpr VVMOpcodeInfo makeInfo(
    VVMOpcode opcode,
    const char* name,
    VVMOpcodeCategory category,
    VVMOperandEncoding operand_encoding,
    VVMStackEffect stack_effect,
    bool is_terminator = false,
    bool is_branch = false,
    bool is_call = false,
    bool verifier_sensitive = false) noexcept {
    return VVMOpcodeInfo{
        opcode,
        name,
        category,
        operand_encoding,
        stack_effect,
        is_terminator,
        is_branch,
        is_call,
        verifier_sensitive
    };
}

#define VVM_RESERVED_INFO(OP) \
    makeInfo(VVMOpcode::OP, #OP, VVMOpcodeCategory::Reserved, VVMOperandEncoding::None, fixedEffect(0, 0), false, false, false, true)

static constexpr VVMOpcodeInfo kInvalidInfo =
    makeInfo(VVMOpcode::INVALID, "invalid", VVMOpcodeCategory::Invalid,
             VVMOperandEncoding::None, fixedEffect(0, 0), false, false, false, true);

static constexpr VVMOpcodeInfo kOpcodeTable[256] = {
    /* 0x00 */
    makeInfo(VVMOpcode::INVALID,      "invalid",       VVMOpcodeCategory::Invalid,    VVMOperandEncoding::None,          fixedEffect(0, 0), false, false, false, true),
    makeInfo(VVMOpcode::NOP,          "nop",           VVMOpcodeCategory::Control,    VVMOperandEncoding::None,          fixedEffect(0, 0)),
    makeInfo(VVMOpcode::TRAP,         "trap",          VVMOpcodeCategory::Control,    VVMOperandEncoding::None,          terminatorEffect(0), true, false, false, true),
    makeInfo(VVMOpcode::UNREACHABLE,  "unreachable",   VVMOpcodeCategory::Control,    VVMOperandEncoding::None,          terminatorEffect(0), true, false, false, true),
    makeInfo(VVMOpcode::RET_VOID,     "ret_void",      VVMOpcodeCategory::Control,    VVMOperandEncoding::None,          terminatorEffect(0), true, false, false, true),
    makeInfo(VVMOpcode::RET,          "ret",           VVMOpcodeCategory::Control,    VVMOperandEncoding::None,          terminatorEffect(1), true, false, false, true),
    makeInfo(VVMOpcode::JMP,          "jmp",           VVMOpcodeCategory::Control,    VVMOperandEncoding::JumpOffsetI32, terminatorEffect(0), true, true,  false, true),
    makeInfo(VVMOpcode::JMP_TRUE,     "jmp_true",      VVMOpcodeCategory::Control,    VVMOperandEncoding::JumpOffsetI32, terminatorEffect(1), true, true,  false, true),
    makeInfo(VVMOpcode::JMP_FALSE,    "jmp_false",     VVMOpcodeCategory::Control,    VVMOperandEncoding::JumpOffsetI32, terminatorEffect(1), true, true,  false, true),
    makeInfo(VVMOpcode::SWITCH_I32,   "switch_i32",    VVMOpcodeCategory::Control,    VVMOperandEncoding::Custom,        terminatorEffect(1), true, true,  false, true),
    makeInfo(VVMOpcode::HALT,         "halt",          VVMOpcodeCategory::Control,    VVMOperandEncoding::None,          terminatorEffect(0), true, false, false, true),
    VVM_RESERVED_INFO(RESERVED_0B),
    VVM_RESERVED_INFO(RESERVED_0C),
    VVM_RESERVED_INFO(RESERVED_0D),
    VVM_RESERVED_INFO(RESERVED_0E),
    VVM_RESERVED_INFO(RESERVED_0F),

    /* 0x10 */
    makeInfo(VVMOpcode::POP,          "pop",           VVMOpcodeCategory::Stack,      VVMOperandEncoding::None,          fixedEffect(1, 0), false, false, false, true),
    makeInfo(VVMOpcode::POP_N,        "pop_n",         VVMOpcodeCategory::Stack,      VVMOperandEncoding::U16,           variableEffect(), false, false, false, true),
    makeInfo(VVMOpcode::DUP,          "dup",           VVMOpcodeCategory::Stack,      VVMOperandEncoding::None,          fixedEffect(1, 2), false, false, false, true),
    makeInfo(VVMOpcode::DUP_X1,       "dup_x1",        VVMOpcodeCategory::Stack,      VVMOperandEncoding::None,          fixedEffect(2, 3), false, false, false, true),
    makeInfo(VVMOpcode::DUP_X2,       "dup_x2",        VVMOpcodeCategory::Stack,      VVMOperandEncoding::None,          fixedEffect(3, 4), false, false, false, true),
    makeInfo(VVMOpcode::SWAP,         "swap",          VVMOpcodeCategory::Stack,      VVMOperandEncoding::None,          fixedEffect(2, 2), false, false, false, true),
    VVM_RESERVED_INFO(RESERVED_16),
    VVM_RESERVED_INFO(RESERVED_17),
    VVM_RESERVED_INFO(RESERVED_18),
    VVM_RESERVED_INFO(RESERVED_19),
    VVM_RESERVED_INFO(RESERVED_1A),
    VVM_RESERVED_INFO(RESERVED_1B),
    VVM_RESERVED_INFO(RESERVED_1C),
    VVM_RESERVED_INFO(RESERVED_1D),
    VVM_RESERVED_INFO(RESERVED_1E),
    VVM_RESERVED_INFO(RESERVED_1F),

    /* 0x20 */
    makeInfo(VVMOpcode::CONST_NULL,   "const_null",    VVMOpcodeCategory::Constant,   VVMOperandEncoding::None,          fixedEffect(0, 1), false, false, false, true),
    makeInfo(VVMOpcode::CONST_TRUE,   "const_true",    VVMOpcodeCategory::Constant,   VVMOperandEncoding::None,          fixedEffect(0, 1)),
    makeInfo(VVMOpcode::CONST_FALSE,  "const_false",   VVMOpcodeCategory::Constant,   VVMOperandEncoding::None,          fixedEffect(0, 1)),
    makeInfo(VVMOpcode::CONST_I8,     "const_i8",      VVMOpcodeCategory::Constant,   VVMOperandEncoding::I8,            fixedEffect(0, 1)),
    makeInfo(VVMOpcode::CONST_I16,    "const_i16",     VVMOpcodeCategory::Constant,   VVMOperandEncoding::I16,           fixedEffect(0, 1)),
    makeInfo(VVMOpcode::CONST_I32,    "const_i32",     VVMOpcodeCategory::Constant,   VVMOperandEncoding::I32,           fixedEffect(0, 1)),
    makeInfo(VVMOpcode::CONST_I64,    "const_i64",     VVMOpcodeCategory::Constant,   VVMOperandEncoding::I64,           fixedEffect(0, 1)),
    makeInfo(VVMOpcode::CONST_U8,     "const_u8",      VVMOpcodeCategory::Constant,   VVMOperandEncoding::U8,            fixedEffect(0, 1)),
    makeInfo(VVMOpcode::CONST_U16,    "const_u16",     VVMOpcodeCategory::Constant,   VVMOperandEncoding::U16,           fixedEffect(0, 1)),
    makeInfo(VVMOpcode::CONST_U32,    "const_u32",     VVMOpcodeCategory::Constant,   VVMOperandEncoding::U32,           fixedEffect(0, 1)),
    makeInfo(VVMOpcode::CONST_U64,    "const_u64",     VVMOpcodeCategory::Constant,   VVMOperandEncoding::U64,           fixedEffect(0, 1)),
    makeInfo(VVMOpcode::CONST_F32,    "const_f32",     VVMOpcodeCategory::Constant,   VVMOperandEncoding::U32,           fixedEffect(0, 1)),
    makeInfo(VVMOpcode::CONST_F64,    "const_f64",     VVMOpcodeCategory::Constant,   VVMOperandEncoding::U64,           fixedEffect(0, 1)),
    makeInfo(VVMOpcode::CONST_POOL,   "const_pool",    VVMOpcodeCategory::Constant,   VVMOperandEncoding::ConstIndexU16, fixedEffect(0, 1), false, false, false, true),
    makeInfo(VVMOpcode::CONST_STR,    "const_str",     VVMOpcodeCategory::Constant,   VVMOperandEncoding::ConstIndexU16, fixedEffect(0, 1), false, false, false, true),
    makeInfo(VVMOpcode::CONST_ZERO,   "const_zero",    VVMOpcodeCategory::Constant,   VVMOperandEncoding::TypeIndexU16,  fixedEffect(0, 1), false, false, false, true),

    /* 0x30 */
    makeInfo(VVMOpcode::CONST_I32_M1, "const_i32_m1",  VVMOpcodeCategory::Constant,   VVMOperandEncoding::None,          fixedEffect(0, 1)),
    makeInfo(VVMOpcode::CONST_I32_0,  "const_i32_0",   VVMOpcodeCategory::Constant,   VVMOperandEncoding::None,          fixedEffect(0, 1)),
    makeInfo(VVMOpcode::CONST_I32_1,  "const_i32_1",   VVMOpcodeCategory::Constant,   VVMOperandEncoding::None,          fixedEffect(0, 1)),
    makeInfo(VVMOpcode::CONST_I32_2,  "const_i32_2",   VVMOpcodeCategory::Constant,   VVMOperandEncoding::None,          fixedEffect(0, 1)),
    makeInfo(VVMOpcode::CONST_I32_3,  "const_i32_3",   VVMOpcodeCategory::Constant,   VVMOperandEncoding::None,          fixedEffect(0, 1)),
    makeInfo(VVMOpcode::CONST_I32_4,  "const_i32_4",   VVMOpcodeCategory::Constant,   VVMOperandEncoding::None,          fixedEffect(0, 1)),
    makeInfo(VVMOpcode::CONST_I32_5,  "const_i32_5",   VVMOpcodeCategory::Constant,   VVMOperandEncoding::None,          fixedEffect(0, 1)),
    makeInfo(VVMOpcode::CONST_I64_0,  "const_i64_0",   VVMOpcodeCategory::Constant,   VVMOperandEncoding::None,          fixedEffect(0, 1)),
    makeInfo(VVMOpcode::CONST_I64_1,  "const_i64_1",   VVMOpcodeCategory::Constant,   VVMOperandEncoding::None,          fixedEffect(0, 1)),
    makeInfo(VVMOpcode::CONST_F32_0,  "const_f32_0",   VVMOpcodeCategory::Constant,   VVMOperandEncoding::None,          fixedEffect(0, 1)),
    makeInfo(VVMOpcode::CONST_F32_1,  "const_f32_1",   VVMOpcodeCategory::Constant,   VVMOperandEncoding::None,          fixedEffect(0, 1)),
    makeInfo(VVMOpcode::CONST_F64_0,  "const_f64_0",   VVMOpcodeCategory::Constant,   VVMOperandEncoding::None,          fixedEffect(0, 1)),
    makeInfo(VVMOpcode::CONST_F64_1,  "const_f64_1",   VVMOpcodeCategory::Constant,   VVMOperandEncoding::None,          fixedEffect(0, 1)),
    VVM_RESERVED_INFO(RESERVED_3D),
    VVM_RESERVED_INFO(RESERVED_3E),
    VVM_RESERVED_INFO(RESERVED_3F),

    /* 0x40 */
    makeInfo(VVMOpcode::LOAD_LOCAL,   "load_local",    VVMOpcodeCategory::Local,      VVMOperandEncoding::LocalIndexU16, fixedEffect(0, 1), false, false, false, true),
    makeInfo(VVMOpcode::STORE_LOCAL,  "store_local",   VVMOpcodeCategory::Local,      VVMOperandEncoding::LocalIndexU16, fixedEffect(1, 0), false, false, false, true),
    makeInfo(VVMOpcode::LOAD_LOCAL_0, "load_local_0",  VVMOpcodeCategory::Local,      VVMOperandEncoding::None,          fixedEffect(0, 1), false, false, false, true),
    makeInfo(VVMOpcode::LOAD_LOCAL_1, "load_local_1",  VVMOpcodeCategory::Local,      VVMOperandEncoding::None,          fixedEffect(0, 1), false, false, false, true),
    makeInfo(VVMOpcode::LOAD_LOCAL_2, "load_local_2",  VVMOpcodeCategory::Local,      VVMOperandEncoding::None,          fixedEffect(0, 1), false, false, false, true),
    makeInfo(VVMOpcode::LOAD_LOCAL_3, "load_local_3",  VVMOpcodeCategory::Local,      VVMOperandEncoding::None,          fixedEffect(0, 1), false, false, false, true),
    makeInfo(VVMOpcode::STORE_LOCAL_0,"store_local_0", VVMOpcodeCategory::Local,      VVMOperandEncoding::None,          fixedEffect(1, 0), false, false, false, true),
    makeInfo(VVMOpcode::STORE_LOCAL_1,"store_local_1", VVMOpcodeCategory::Local,      VVMOperandEncoding::None,          fixedEffect(1, 0), false, false, false, true),
    makeInfo(VVMOpcode::STORE_LOCAL_2,"store_local_2", VVMOpcodeCategory::Local,      VVMOperandEncoding::None,          fixedEffect(1, 0), false, false, false, true),
    makeInfo(VVMOpcode::STORE_LOCAL_3,"store_local_3", VVMOpcodeCategory::Local,      VVMOperandEncoding::None,          fixedEffect(1, 0), false, false, false, true),
    makeInfo(VVMOpcode::ADDR_LOCAL,   "addr_local",    VVMOpcodeCategory::Reference,  VVMOperandEncoding::LocalIndexU16, fixedEffect(0, 1), false, false, false, true),
    VVM_RESERVED_INFO(RESERVED_4B),
    VVM_RESERVED_INFO(RESERVED_4C),
    VVM_RESERVED_INFO(RESERVED_4D),
    VVM_RESERVED_INFO(RESERVED_4E),
    VVM_RESERVED_INFO(RESERVED_4F),

    /* 0x50 */
    makeInfo(VVMOpcode::LOAD_GLOBAL,  "load_global",   VVMOpcodeCategory::Global,     VVMOperandEncoding::GlobalIndexU16,fixedEffect(0, 1), false, false, false, true),
    makeInfo(VVMOpcode::STORE_GLOBAL, "store_global",  VVMOpcodeCategory::Global,     VVMOperandEncoding::GlobalIndexU16,fixedEffect(1, 0), false, false, false, true),
    makeInfo(VVMOpcode::ADDR_GLOBAL,  "addr_global",   VVMOpcodeCategory::Reference,  VVMOperandEncoding::GlobalIndexU16,fixedEffect(0, 1), false, false, false, true),
    makeInfo(VVMOpcode::LOAD_IMPORT,  "load_import",   VVMOpcodeCategory::Module,     VVMOperandEncoding::ImportIndexU16,fixedEffect(0, 1), false, false, false, true),
    makeInfo(VVMOpcode::LOAD_EXPORT,  "load_export",   VVMOpcodeCategory::Module,     VVMOperandEncoding::ExportIndexU16,fixedEffect(0, 1), false, false, false, true),
    makeInfo(VVMOpcode::INIT_GLOBAL,  "init_global",   VVMOpcodeCategory::Global,     VVMOperandEncoding::GlobalIndexU16,fixedEffect(1, 0), false, false, false, true),
    VVM_RESERVED_INFO(RESERVED_56),
    VVM_RESERVED_INFO(RESERVED_57),
    VVM_RESERVED_INFO(RESERVED_58),
    VVM_RESERVED_INFO(RESERVED_59),
    VVM_RESERVED_INFO(RESERVED_5A),
    VVM_RESERVED_INFO(RESERVED_5B),
    VVM_RESERVED_INFO(RESERVED_5C),
    VVM_RESERVED_INFO(RESERVED_5D),
    VVM_RESERVED_INFO(RESERVED_5E),
    VVM_RESERVED_INFO(RESERVED_5F),

    /* 0x60 */
    makeInfo(VVMOpcode::IADD,         "iadd",          VVMOpcodeCategory::Arithmetic, VVMOperandEncoding::None,          fixedEffect(2, 1), false, false, false, true),
    makeInfo(VVMOpcode::ISUB,         "isub",          VVMOpcodeCategory::Arithmetic, VVMOperandEncoding::None,          fixedEffect(2, 1), false, false, false, true),
    makeInfo(VVMOpcode::IMUL,         "imul",          VVMOpcodeCategory::Arithmetic, VVMOperandEncoding::None,          fixedEffect(2, 1), false, false, false, true),
    makeInfo(VVMOpcode::IDIV,         "idiv",          VVMOpcodeCategory::Arithmetic, VVMOperandEncoding::None,          fixedEffect(2, 1), false, false, false, true),
    makeInfo(VVMOpcode::IREM,         "irem",          VVMOpcodeCategory::Arithmetic, VVMOperandEncoding::None,          fixedEffect(2, 1), false, false, false, true),
    makeInfo(VVMOpcode::INEG,         "ineg",          VVMOpcodeCategory::Arithmetic, VVMOperandEncoding::None,          fixedEffect(1, 1), false, false, false, true),
    makeInfo(VVMOpcode::UDIV,         "udiv",          VVMOpcodeCategory::Arithmetic, VVMOperandEncoding::None,          fixedEffect(2, 1), false, false, false, true),
    makeInfo(VVMOpcode::UREM,         "urem",          VVMOpcodeCategory::Arithmetic, VVMOperandEncoding::None,          fixedEffect(2, 1), false, false, false, true),
    makeInfo(VVMOpcode::FADD,         "fadd",          VVMOpcodeCategory::Arithmetic, VVMOperandEncoding::None,          fixedEffect(2, 1), false, false, false, true),
    makeInfo(VVMOpcode::FSUB,         "fsub",          VVMOpcodeCategory::Arithmetic, VVMOperandEncoding::None,          fixedEffect(2, 1), false, false, false, true),
    makeInfo(VVMOpcode::FMUL,         "fmul",          VVMOpcodeCategory::Arithmetic, VVMOperandEncoding::None,          fixedEffect(2, 1), false, false, false, true),
    makeInfo(VVMOpcode::FDIV,         "fdiv",          VVMOpcodeCategory::Arithmetic, VVMOperandEncoding::None,          fixedEffect(2, 1), false, false, false, true),
    makeInfo(VVMOpcode::FNEG,         "fneg",          VVMOpcodeCategory::Arithmetic, VVMOperandEncoding::None,          fixedEffect(1, 1), false, false, false, true),
    makeInfo(VVMOpcode::BAND,         "band",          VVMOpcodeCategory::Arithmetic, VVMOperandEncoding::None,          fixedEffect(2, 1), false, false, false, true),
    makeInfo(VVMOpcode::BOR,          "bor",           VVMOpcodeCategory::Arithmetic, VVMOperandEncoding::None,          fixedEffect(2, 1), false, false, false, true),
    makeInfo(VVMOpcode::BXOR,         "bxor",          VVMOpcodeCategory::Arithmetic, VVMOperandEncoding::None,          fixedEffect(2, 1), false, false, false, true),

    /* 0x70 */
    makeInfo(VVMOpcode::BNOT,         "bnot",          VVMOpcodeCategory::Arithmetic, VVMOperandEncoding::None,          fixedEffect(1, 1), false, false, false, true),
    makeInfo(VVMOpcode::SHL,          "shl",           VVMOpcodeCategory::Arithmetic, VVMOperandEncoding::None,          fixedEffect(2, 1), false, false, false, true),
    makeInfo(VVMOpcode::SHR,          "shr",           VVMOpcodeCategory::Arithmetic, VVMOperandEncoding::None,          fixedEffect(2, 1), false, false, false, true),
    makeInfo(VVMOpcode::SAR,          "sar",           VVMOpcodeCategory::Arithmetic, VVMOperandEncoding::None,          fixedEffect(2, 1), false, false, false, true),
    makeInfo(VVMOpcode::INC_I32,      "inc_i32",       VVMOpcodeCategory::Arithmetic, VVMOperandEncoding::None,          fixedEffect(1, 1), false, false, false, true),
    makeInfo(VVMOpcode::DEC_I32,      "dec_i32",       VVMOpcodeCategory::Arithmetic, VVMOperandEncoding::None,          fixedEffect(1, 1), false, false, false, true),
    VVM_RESERVED_INFO(RESERVED_76),
    VVM_RESERVED_INFO(RESERVED_77),
    VVM_RESERVED_INFO(RESERVED_78),
    VVM_RESERVED_INFO(RESERVED_79),
    VVM_RESERVED_INFO(RESERVED_7A),
    VVM_RESERVED_INFO(RESERVED_7B),
    VVM_RESERVED_INFO(RESERVED_7C),
    VVM_RESERVED_INFO(RESERVED_7D),
    VVM_RESERVED_INFO(RESERVED_7E),
    VVM_RESERVED_INFO(RESERVED_7F),

    /* 0x80 */
    VVM_RESERVED_INFO(RESERVED_80),
    VVM_RESERVED_INFO(RESERVED_81),
    VVM_RESERVED_INFO(RESERVED_82),
    VVM_RESERVED_INFO(RESERVED_83),
    VVM_RESERVED_INFO(RESERVED_84),
    VVM_RESERVED_INFO(RESERVED_85),
    VVM_RESERVED_INFO(RESERVED_86),
    VVM_RESERVED_INFO(RESERVED_87),
    VVM_RESERVED_INFO(RESERVED_88),
    VVM_RESERVED_INFO(RESERVED_89),
    VVM_RESERVED_INFO(RESERVED_8A),
    VVM_RESERVED_INFO(RESERVED_8B),
    VVM_RESERVED_INFO(RESERVED_8C),
    VVM_RESERVED_INFO(RESERVED_8D),
    VVM_RESERVED_INFO(RESERVED_8E),
    VVM_RESERVED_INFO(RESERVED_8F),

    /* 0x90 */
    makeInfo(VVMOpcode::ICMP_EQ,      "icmp_eq",       VVMOpcodeCategory::Comparison, VVMOperandEncoding::None,          fixedEffect(2, 1), false, false, false, true),
    makeInfo(VVMOpcode::ICMP_NE,      "icmp_ne",       VVMOpcodeCategory::Comparison, VVMOperandEncoding::None,          fixedEffect(2, 1), false, false, false, true),
    makeInfo(VVMOpcode::ICMP_LT,      "icmp_lt",       VVMOpcodeCategory::Comparison, VVMOperandEncoding::None,          fixedEffect(2, 1), false, false, false, true),
    makeInfo(VVMOpcode::ICMP_LE,      "icmp_le",       VVMOpcodeCategory::Comparison, VVMOperandEncoding::None,          fixedEffect(2, 1), false, false, false, true),
    makeInfo(VVMOpcode::ICMP_GT,      "icmp_gt",       VVMOpcodeCategory::Comparison, VVMOperandEncoding::None,          fixedEffect(2, 1), false, false, false, true),
    makeInfo(VVMOpcode::ICMP_GE,      "icmp_ge",       VVMOpcodeCategory::Comparison, VVMOperandEncoding::None,          fixedEffect(2, 1), false, false, false, true),
    makeInfo(VVMOpcode::UCMP_LT,      "ucmp_lt",       VVMOpcodeCategory::Comparison, VVMOperandEncoding::None,          fixedEffect(2, 1), false, false, false, true),
    makeInfo(VVMOpcode::UCMP_LE,      "ucmp_le",       VVMOpcodeCategory::Comparison, VVMOperandEncoding::None,          fixedEffect(2, 1), false, false, false, true),
    makeInfo(VVMOpcode::UCMP_GT,      "ucmp_gt",       VVMOpcodeCategory::Comparison, VVMOperandEncoding::None,          fixedEffect(2, 1), false, false, false, true),
    makeInfo(VVMOpcode::UCMP_GE,      "ucmp_ge",       VVMOpcodeCategory::Comparison, VVMOperandEncoding::None,          fixedEffect(2, 1), false, false, false, true),
    makeInfo(VVMOpcode::FCMP_EQ,      "fcmp_eq",       VVMOpcodeCategory::Comparison, VVMOperandEncoding::None,          fixedEffect(2, 1), false, false, false, true),
    makeInfo(VVMOpcode::FCMP_NE,      "fcmp_ne",       VVMOpcodeCategory::Comparison, VVMOperandEncoding::None,          fixedEffect(2, 1), false, false, false, true),
    makeInfo(VVMOpcode::FCMP_LT,      "fcmp_lt",       VVMOpcodeCategory::Comparison, VVMOperandEncoding::None,          fixedEffect(2, 1), false, false, false, true),
    makeInfo(VVMOpcode::FCMP_LE,      "fcmp_le",       VVMOpcodeCategory::Comparison, VVMOperandEncoding::None,          fixedEffect(2, 1), false, false, false, true),
    makeInfo(VVMOpcode::FCMP_GT,      "fcmp_gt",       VVMOpcodeCategory::Comparison, VVMOperandEncoding::None,          fixedEffect(2, 1), false, false, false, true),
    makeInfo(VVMOpcode::FCMP_GE,      "fcmp_ge",       VVMOpcodeCategory::Comparison, VVMOperandEncoding::None,          fixedEffect(2, 1), false, false, false, true),

    /* 0xA0 */
    makeInfo(VVMOpcode::IS_ZERO,      "is_zero",       VVMOpcodeCategory::Comparison, VVMOperandEncoding::None,          fixedEffect(1, 1), false, false, false, true),
    makeInfo(VVMOpcode::IS_NONZERO,   "is_nonzero",    VVMOpcodeCategory::Comparison, VVMOperandEncoding::None,          fixedEffect(1, 1), false, false, false, true),
    VVM_RESERVED_INFO(RESERVED_A2),
    VVM_RESERVED_INFO(RESERVED_A3),
    VVM_RESERVED_INFO(RESERVED_A4),
    VVM_RESERVED_INFO(RESERVED_A5),
    VVM_RESERVED_INFO(RESERVED_A6),
    VVM_RESERVED_INFO(RESERVED_A7),
    VVM_RESERVED_INFO(RESERVED_A8),
    VVM_RESERVED_INFO(RESERVED_A9),
    VVM_RESERVED_INFO(RESERVED_AA),
    VVM_RESERVED_INFO(RESERVED_AB),
    VVM_RESERVED_INFO(RESERVED_AC),
    VVM_RESERVED_INFO(RESERVED_AD),
    VVM_RESERVED_INFO(RESERVED_AE),
    VVM_RESERVED_INFO(RESERVED_AF),

    /* 0xB0 */
    makeInfo(VVMOpcode::I32_TO_I64,   "i32_to_i64",    VVMOpcodeCategory::Conversion, VVMOperandEncoding::None,          fixedEffect(1, 1), false, false, false, true),
    makeInfo(VVMOpcode::I64_TO_I32,   "i64_to_i32",    VVMOpcodeCategory::Conversion, VVMOperandEncoding::None,          fixedEffect(1, 1), false, false, false, true),
    makeInfo(VVMOpcode::U32_TO_U64,   "u32_to_u64",    VVMOpcodeCategory::Conversion, VVMOperandEncoding::None,          fixedEffect(1, 1), false, false, false, true),
    makeInfo(VVMOpcode::U64_TO_U32,   "u64_to_u32",    VVMOpcodeCategory::Conversion, VVMOperandEncoding::None,          fixedEffect(1, 1), false, false, false, true),
    makeInfo(VVMOpcode::I32_TO_F32,   "i32_to_f32",    VVMOpcodeCategory::Conversion, VVMOperandEncoding::None,          fixedEffect(1, 1), false, false, false, true),
    makeInfo(VVMOpcode::I32_TO_F64,   "i32_to_f64",    VVMOpcodeCategory::Conversion, VVMOperandEncoding::None,          fixedEffect(1, 1), false, false, false, true),
    makeInfo(VVMOpcode::I64_TO_F32,   "i64_to_f32",    VVMOpcodeCategory::Conversion, VVMOperandEncoding::None,          fixedEffect(1, 1), false, false, false, true),
    makeInfo(VVMOpcode::I64_TO_F64,   "i64_to_f64",    VVMOpcodeCategory::Conversion, VVMOperandEncoding::None,          fixedEffect(1, 1), false, false, false, true),
    makeInfo(VVMOpcode::U32_TO_F32,   "u32_to_f32",    VVMOpcodeCategory::Conversion, VVMOperandEncoding::None,          fixedEffect(1, 1), false, false, false, true),
    makeInfo(VVMOpcode::U32_TO_F64,   "u32_to_f64",    VVMOpcodeCategory::Conversion, VVMOperandEncoding::None,          fixedEffect(1, 1), false, false, false, true),
    makeInfo(VVMOpcode::U64_TO_F32,   "u64_to_f32",    VVMOpcodeCategory::Conversion, VVMOperandEncoding::None,          fixedEffect(1, 1), false, false, false, true),
    makeInfo(VVMOpcode::U64_TO_F64,   "u64_to_f64",    VVMOpcodeCategory::Conversion, VVMOperandEncoding::None,          fixedEffect(1, 1), false, false, false, true),
    makeInfo(VVMOpcode::F32_TO_I32,   "f32_to_i32",    VVMOpcodeCategory::Conversion, VVMOperandEncoding::None,          fixedEffect(1, 1), false, false, false, true),
    makeInfo(VVMOpcode::F32_TO_I64,   "f32_to_i64",    VVMOpcodeCategory::Conversion, VVMOperandEncoding::None,          fixedEffect(1, 1), false, false, false, true),
    makeInfo(VVMOpcode::F64_TO_I32,   "f64_to_i32",    VVMOpcodeCategory::Conversion, VVMOperandEncoding::None,          fixedEffect(1, 1), false, false, false, true),
    makeInfo(VVMOpcode::F64_TO_I64,   "f64_to_i64",    VVMOpcodeCategory::Conversion, VVMOperandEncoding::None,          fixedEffect(1, 1), false, false, false, true),

    /* 0xC0 */
    makeInfo(VVMOpcode::F32_TO_F64,   "f32_to_f64",    VVMOpcodeCategory::Conversion, VVMOperandEncoding::None,          fixedEffect(1, 1), false, false, false, true),
    makeInfo(VVMOpcode::F64_TO_F32,   "f64_to_f32",    VVMOpcodeCategory::Conversion, VVMOperandEncoding::None,          fixedEffect(1, 1), false, false, false, true),
    makeInfo(VVMOpcode::ZEXT,         "zext",          VVMOpcodeCategory::Conversion, VVMOperandEncoding::TypeAndU16,    fixedEffect(1, 1), false, false, false, true),
    makeInfo(VVMOpcode::SEXT,         "sext",          VVMOpcodeCategory::Conversion, VVMOperandEncoding::TypeAndU16,    fixedEffect(1, 1), false, false, false, true),
    makeInfo(VVMOpcode::TRUNC,        "trunc",         VVMOpcodeCategory::Conversion, VVMOperandEncoding::TypeAndU16,    fixedEffect(1, 1), false, false, false, true),
    makeInfo(VVMOpcode::BITCAST,      "bitcast",       VVMOpcodeCategory::Conversion, VVMOperandEncoding::TypeAndU16,    fixedEffect(1, 1), false, false, false, true),
    makeInfo(VVMOpcode::CHECKED_CAST, "checked_cast",  VVMOpcodeCategory::Conversion, VVMOperandEncoding::TypeAndU16,    fixedEffect(1, 1), false, false, false, true),
    VVM_RESERVED_INFO(RESERVED_C7),
    VVM_RESERVED_INFO(RESERVED_C8),
    VVM_RESERVED_INFO(RESERVED_C9),
    VVM_RESERVED_INFO(RESERVED_CA),
    VVM_RESERVED_INFO(RESERVED_CB),
    VVM_RESERVED_INFO(RESERVED_CC),
    VVM_RESERVED_INFO(RESERVED_CD),
    VVM_RESERVED_INFO(RESERVED_CE),
    VVM_RESERVED_INFO(RESERVED_CF),

    /* 0xD0 */
    makeInfo(VVMOpcode::STRUCT_NEW,   "struct_new",    VVMOpcodeCategory::Aggregate,  VVMOperandEncoding::TypeAndU16,    variableEffect(), false, false, false, true),
    makeInfo(VVMOpcode::STRUCT_GET,   "struct_get",    VVMOpcodeCategory::Aggregate,  VVMOperandEncoding::FieldIndexU16, fixedEffect(1, 1), false, false, false, true),
    makeInfo(VVMOpcode::STRUCT_SET,   "struct_set",    VVMOpcodeCategory::Aggregate,  VVMOperandEncoding::FieldIndexU16, fixedEffect(2, 1), false, false, false, true),
    makeInfo(VVMOpcode::ARRAY_NEW_FIXED,"array_new_fixed",VVMOpcodeCategory::Aggregate,VVMOperandEncoding::TypeAndU16,   variableEffect(), false, false, false, true),
    makeInfo(VVMOpcode::ARRAY_LEN,    "array_len",     VVMOpcodeCategory::Aggregate,  VVMOperandEncoding::None,          fixedEffect(1, 1), false, false, false, true),
    makeInfo(VVMOpcode::ARRAY_GET,    "array_get",     VVMOpcodeCategory::Aggregate,  VVMOperandEncoding::None,          fixedEffect(2, 1), false, false, false, true),
    makeInfo(VVMOpcode::ARRAY_SET,    "array_set",     VVMOpcodeCategory::Aggregate,  VVMOperandEncoding::None,          fixedEffect(3, 0), false, false, false, true),
    VVM_RESERVED_INFO(RESERVED_D7),
    VVM_RESERVED_INFO(RESERVED_D8),
    VVM_RESERVED_INFO(RESERVED_D9),
    VVM_RESERVED_INFO(RESERVED_DA),
    VVM_RESERVED_INFO(RESERVED_DB),
    VVM_RESERVED_INFO(RESERVED_DC),
    VVM_RESERVED_INFO(RESERVED_DD),
    VVM_RESERVED_INFO(RESERVED_DE),
    VVM_RESERVED_INFO(RESERVED_DF),

    /* 0xE0 */
    makeInfo(VVMOpcode::ENUM_NEW,     "enum_new",      VVMOpcodeCategory::Enum,       VVMOperandEncoding::VariantIndexU16, variableEffect(), false, false, false, true),
    makeInfo(VVMOpcode::ENUM_TAG,     "enum_tag",      VVMOpcodeCategory::Enum,       VVMOperandEncoding::None,            fixedEffect(1, 1), false, false, false, true),
    makeInfo(VVMOpcode::ENUM_GET_PAYLOAD,"enum_get_payload",VVMOpcodeCategory::Enum, VVMOperandEncoding::VariantIndexU16, fixedEffect(1, 1), false, false, false, true),
    makeInfo(VVMOpcode::ENUM_IS,      "enum_is",       VVMOpcodeCategory::Enum,       VVMOperandEncoding::VariantIndexU16, fixedEffect(1, 1), false, false, false, true),
    VVM_RESERVED_INFO(RESERVED_E4),
    VVM_RESERVED_INFO(RESERVED_E5),
    VVM_RESERVED_INFO(RESERVED_E6),
    VVM_RESERVED_INFO(RESERVED_E7),

    /* 0xE8 */
    makeInfo(VVMOpcode::REF_OF,       "ref_of",        VVMOpcodeCategory::Reference,  VVMOperandEncoding::None,          fixedEffect(1, 1), false, false, false, true),
    makeInfo(VVMOpcode::LOAD_REF,     "load_ref",      VVMOpcodeCategory::Reference,  VVMOperandEncoding::None,          fixedEffect(1, 1), false, false, false, true),
    makeInfo(VVMOpcode::STORE_REF,    "store_ref",     VVMOpcodeCategory::Reference,  VVMOperandEncoding::None,          fixedEffect(2, 0), false, false, false, true),
    makeInfo(VVMOpcode::REF_NULL,     "ref_null",      VVMOpcodeCategory::Reference,  VVMOperandEncoding::None,          fixedEffect(0, 1), false, false, false, true),
    VVM_RESERVED_INFO(RESERVED_EC),
    VVM_RESERVED_INFO(RESERVED_ED),
    VVM_RESERVED_INFO(RESERVED_EE),
    VVM_RESERVED_INFO(RESERVED_EF),

    /* 0xF0 */
    makeInfo(VVMOpcode::CALL,         "call",          VVMOpcodeCategory::Call,       VVMOperandEncoding::CallSite,      variableEffect(), false, false, true,  true),
    makeInfo(VVMOpcode::CALL_INDIRECT,"call_indirect", VVMOpcodeCategory::Call,       VVMOperandEncoding::CallSite,      variableEffect(), false, false, true,  true),
    makeInfo(VVMOpcode::CALL_EXTERN,  "call_extern",   VVMOpcodeCategory::Call,       VVMOperandEncoding::CallSite,      variableEffect(), false, false, true,  true),
    makeInfo(VVMOpcode::CALL_IMPORT,  "call_import",   VVMOpcodeCategory::Call,       VVMOperandEncoding::CallSite,      variableEffect(), false, false, true,  true),
    VVM_RESERVED_INFO(RESERVED_F4),
    VVM_RESERVED_INFO(RESERVED_F5),
    VVM_RESERVED_INFO(RESERVED_F6),
    VVM_RESERVED_INFO(RESERVED_F7),

    /* 0xF8 */
    makeInfo(VVMOpcode::DBG_LINE,     "dbg_line",      VVMOpcodeCategory::Debug,      VVMOperandEncoding::U32,           fixedEffect(0, 0)),
    makeInfo(VVMOpcode::DBG_FILE,     "dbg_file",      VVMOpcodeCategory::Debug,      VVMOperandEncoding::ConstIndexU16, fixedEffect(0, 0)),
    makeInfo(VVMOpcode::DBG_LOCAL,    "dbg_local",     VVMOpcodeCategory::Debug,      VVMOperandEncoding::LocalAndU8,    fixedEffect(0, 0)),
    VVM_RESERVED_INFO(RESERVED_FB),
    VVM_RESERVED_INFO(RESERVED_FC),
    VVM_RESERVED_INFO(RESERVED_FD),
    VVM_RESERVED_INFO(RESERVED_FE),
    VVM_RESERVED_INFO(RESERVED_FF)
};

#undef VVM_RESERVED_INFO

static_assert(sizeof(kOpcodeTable) / sizeof(kOpcodeTable[0]) == 256,
              "VVM opcode table must contain exactly 256 entries.");

constexpr std::size_t getOperandWidthFromEncoding(VVMOperandEncoding encoding) noexcept {
    switch (encoding) {
        case VVMOperandEncoding::None:            return 0;
        case VVMOperandEncoding::U8:              return 1;
        case VVMOperandEncoding::I8:              return 1;
        case VVMOperandEncoding::U16:             return 2;
        case VVMOperandEncoding::I16:             return 2;
        case VVMOperandEncoding::LocalIndexU16:   return 2;
        case VVMOperandEncoding::GlobalIndexU16:  return 2;
        case VVMOperandEncoding::ConstIndexU16:   return 2;
        case VVMOperandEncoding::FunctionIndexU16:return 2;
        case VVMOperandEncoding::TypeIndexU16:    return 2;
        case VVMOperandEncoding::FieldIndexU16:   return 2;
        case VVMOperandEncoding::VariantIndexU16: return 2;
        case VVMOperandEncoding::ImportIndexU16:  return 2;
        case VVMOperandEncoding::ExportIndexU16:  return 2;
        case VVMOperandEncoding::BlockIndexU16:   return 2;
        case VVMOperandEncoding::U32:             return 4;
        case VVMOperandEncoding::I32:             return 4;
        case VVMOperandEncoding::JumpOffsetI32:   return 4;
        case VVMOperandEncoding::U64:             return 8;
        case VVMOperandEncoding::I64:             return 8;
        case VVMOperandEncoding::JumpOffsetI16:   return 2;
        case VVMOperandEncoding::LocalAndU8:      return 3; /* u16 local + u8 flags/info */
        case VVMOperandEncoding::LocalAndLocal:   return 4; /* u16 + u16 */
        case VVMOperandEncoding::TypeAndU16:      return 4; /* u16 type + u16 aux */
        case VVMOperandEncoding::CallSite:
        case VVMOperandEncoding::Custom:
            return 0;
    }
    return 0;
}

inline const VVMOpcodeInfo& tableLookup(VVMOpcode opcode) noexcept {
    return kOpcodeTable[static_cast<unsigned>(toRawOpcode(opcode))];
}

} // namespace

const char* getOpcodeName(VVMOpcode opcode) noexcept {
    return getOpcodeInfo(opcode).name;
}

const VVMOpcodeInfo& getOpcodeInfo(VVMOpcode opcode) noexcept {
    const unsigned raw = static_cast<unsigned>(toRawOpcode(opcode));
    if (raw >= 256u) {
        return kInvalidInfo;
    }
    return tableLookup(opcode);
}

bool isKnownOpcodeByte(VVMOpcodeRaw raw) noexcept {
    const VVMOpcode opcode = static_cast<VVMOpcode>(raw);
    const VVMOpcodeInfo& info = getOpcodeInfo(opcode);
    return info.opcode == opcode && opcode != VVMOpcode::INVALID;
}

VVMOpcodeCategory getOpcodeCategory(VVMOpcode opcode) noexcept {
    return getOpcodeInfo(opcode).category;
}

VVMOperandEncoding getOpcodeOperandEncoding(VVMOpcode opcode) noexcept {
    return getOpcodeInfo(opcode).operand_encoding;
}

VVMStackEffect getOpcodeStackEffect(VVMOpcode opcode) noexcept {
    return getOpcodeInfo(opcode).stack_effect;
}

std::size_t getFixedOpcodeSize(VVMOpcode opcode) noexcept {
    const VVMOperandEncoding encoding = getOpcodeOperandEncoding(opcode);
    const std::size_t operand_bytes = getOperandWidthFromEncoding(encoding);
    if (operand_bytes == 0 && (encoding == VVMOperandEncoding::CallSite ||
                               encoding == VVMOperandEncoding::Custom)) {
        return 0;
    }
    return 1u + operand_bytes;
}

} // namespace vvm
} // namespace veyra