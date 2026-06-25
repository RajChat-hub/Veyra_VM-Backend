#ifndef VEYRAVM_VMFRAME_H
#define VEYRAVM_VMFRAME_H

/* Copyright (C) Rajdeep Chatterjee / SalesAutoMate(TM), 2025-2026 */

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace veyra {
namespace vm {

enum class VMFrameKind : std::uint8_t {
    Invalid = 0,
    Entry,
    Bytecode,
    Native,
    Intrinsic,
    Extern
};

enum class VMFrameFlag : std::uint32_t {
    None                = 0,
    HasReturnSlot       = 1u << 0u,
    HasExceptionHandler = 1u << 1u,
    TailCallCandidate   = 1u << 2u,
    Suspended           = 1u << 3u,
    Completed           = 1u << 4u
};

inline constexpr VMFrameFlag operator|(
    VMFrameFlag lhs,
    VMFrameFlag rhs) noexcept {
    return static_cast<VMFrameFlag>(
        static_cast<std::uint32_t>(lhs) |
        static_cast<std::uint32_t>(rhs));
}

inline constexpr VMFrameFlag operator&(
    VMFrameFlag lhs,
    VMFrameFlag rhs) noexcept {
    return static_cast<VMFrameFlag>(
        static_cast<std::uint32_t>(lhs) &
        static_cast<std::uint32_t>(rhs));
}

inline constexpr VMFrameFlag& operator|=(
    VMFrameFlag& lhs,
    VMFrameFlag rhs) noexcept {
    lhs = lhs | rhs;
    return lhs;
}

struct VMFrameSourceLocation {
    std::uint32_t line;
    std::uint32_t column;
    std::uint32_t file_index;

    VMFrameSourceLocation() noexcept
        : line(0),
          column(0),
          file_index(0) {}
};

struct VMFrame {
    static constexpr std::size_t kInvalidIndex =
        static_cast<std::size_t>(-1);

    VMFrameKind kind;

    std::uint32_t flags;

    std::size_t frame_index;
    std::size_t parent_frame_index;

    std::uint32_t module_id;
    std::uint32_t function_index;
    std::uint32_t block_index;

    std::size_t instruction_offset;
    std::size_t return_instruction_offset;

    std::size_t value_stack_base;
    std::size_t value_stack_limit;
    std::size_t local_base;
    std::size_t argument_count;

    std::uint64_t native_target;
    std::uint64_t extern_handle;

    std::string function_name;
    std::string module_name;

    VMFrameSourceLocation source_location;

    VMFrame() noexcept
        : kind(VMFrameKind::Invalid),
          flags(static_cast<std::uint32_t>(VMFrameFlag::None)),
          frame_index(kInvalidIndex),
          parent_frame_index(kInvalidIndex),
          module_id(0),
          function_index(0),
          block_index(0),
          instruction_offset(0),
          return_instruction_offset(0),
          value_stack_base(0),
          value_stack_limit(0),
          local_base(0),
          argument_count(0),
          native_target(0),
          extern_handle(0),
          function_name(),
          module_name(),
          source_location() {}

    bool hasFlag(VMFrameFlag flag) const noexcept {
        return (flags & static_cast<std::uint32_t>(flag)) != 0u;
    }

    void addFlag(VMFrameFlag flag) noexcept {
        flags |= static_cast<std::uint32_t>(flag);
    }

    void clearFlag(VMFrameFlag flag) noexcept {
        flags &= ~static_cast<std::uint32_t>(flag);
    }

    bool isValid() const noexcept {
        return kind != VMFrameKind::Invalid;
    }

    bool isBytecodeLike() const noexcept {
        return kind == VMFrameKind::Entry ||
               kind == VMFrameKind::Bytecode;
    }

    bool isNativeLike() const noexcept {
        return kind == VMFrameKind::Native ||
               kind == VMFrameKind::Intrinsic ||
               kind == VMFrameKind::Extern;
    }
};

class VMFrameStack {
public:
    static constexpr std::size_t kInvalidIndex =
        static_cast<std::size_t>(-1);

    VMFrameStack();

    std::vector<VMFrame>& frames() noexcept;
    const std::vector<VMFrame>& frames() const noexcept;

    std::size_t push(const VMFrame& frame);
    std::size_t push(VMFrame&& frame);

    bool pop() noexcept;
    void clear() noexcept;

    VMFrame* top() noexcept;
    const VMFrame* top() const noexcept;

    VMFrame* get(std::size_t index) noexcept;
    const VMFrame* get(std::size_t index) const noexcept;

    std::size_t size() const noexcept;
    bool empty() const noexcept;

    bool isWellFormed() const noexcept;

private:
    std::vector<VMFrame> frames_;
};

constexpr bool isValidFrameKind(VMFrameKind kind) noexcept {
    switch (kind) {
        case VMFrameKind::Entry:
        case VMFrameKind::Bytecode:
        case VMFrameKind::Native:
        case VMFrameKind::Intrinsic:
        case VMFrameKind::Extern:
            return true;
        default:
            return false;
    }
}

const char* toString(VMFrameKind kind) noexcept;
bool isWellFormed(const VMFrame& frame) noexcept;

} /* namespace vm */
} /* namespace veyra */

#endif /* VEYRAVM_VMFRAME_H */