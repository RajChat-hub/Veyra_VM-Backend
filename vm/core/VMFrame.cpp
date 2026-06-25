#include "veyravm/VMFrame.h"

#include <utility>

namespace veyra {
namespace vm {

/* ========================================================================= */
/* VMFrameStack                                                              */
/* ========================================================================= */

VMFrameStack::VMFrameStack()
    : frames_() {}

std::vector<VMFrame>& VMFrameStack::frames() noexcept {
    return frames_;
}

const std::vector<VMFrame>& VMFrameStack::frames() const noexcept {
    return frames_;
}

std::size_t VMFrameStack::push(const VMFrame& frame) {
    frames_.push_back(frame);
    frames_.back().frame_index = frames_.size() - 1u;
    return frames_.back().frame_index;
}

std::size_t VMFrameStack::push(VMFrame&& frame) {
    frames_.push_back(std::move(frame));
    frames_.back().frame_index = frames_.size() - 1u;
    return frames_.back().frame_index;
}

bool VMFrameStack::pop() noexcept {
    if (frames_.empty()) {
        return false;
    }

    frames_.pop_back();
    return true;
}

void VMFrameStack::clear() noexcept {
    frames_.clear();
}

VMFrame* VMFrameStack::top() noexcept {
    if (frames_.empty()) {
        return nullptr;
    }

    return &frames_.back();
}

const VMFrame* VMFrameStack::top() const noexcept {
    if (frames_.empty()) {
        return nullptr;
    }

    return &frames_.back();
}

VMFrame* VMFrameStack::get(std::size_t index) noexcept {
    if (index >= frames_.size()) {
        return nullptr;
    }

    return &frames_[index];
}

const VMFrame* VMFrameStack::get(std::size_t index) const noexcept {
    if (index >= frames_.size()) {
        return nullptr;
    }

    return &frames_[index];
}

std::size_t VMFrameStack::size() const noexcept {
    return frames_.size();
}

bool VMFrameStack::empty() const noexcept {
    return frames_.empty();
}

bool VMFrameStack::isWellFormed() const noexcept {
    for (std::size_t i = 0; i < frames_.size(); ++i) {
        if (!vm::isWellFormed(frames_[i])) {
            return false;
        }

        if (frames_[i].frame_index != i) {
            return false;
        }

        if (frames_[i].parent_frame_index != VMFrame::kInvalidIndex &&
            frames_[i].parent_frame_index >= i) {
            return false;
        }
    }

    return true;
}

/* ========================================================================= */
/* Helpers                                                                   */
/* ========================================================================= */

const char* toString(VMFrameKind kind) noexcept {
    switch (kind) {
        case VMFrameKind::Invalid:
            return "invalid";
        case VMFrameKind::Entry:
            return "entry";
        case VMFrameKind::Bytecode:
            return "bytecode";
        case VMFrameKind::Native:
            return "native";
        case VMFrameKind::Intrinsic:
            return "intrinsic";
        case VMFrameKind::Extern:
            return "extern";
        default:
            return "unknown";
    }
}

bool isWellFormed(const VMFrame& frame) noexcept {
    if (!isValidFrameKind(frame.kind)) {
        return false;
    }

    if (frame.value_stack_limit < frame.value_stack_base) {
        return false;
    }

    if (frame.local_base < frame.value_stack_base ||
        frame.local_base > frame.value_stack_limit) {
        return false;
    }

    if (frame.kind == VMFrameKind::Invalid) {
        return false;
    }

    if (frame.isBytecodeLike()) {
        if (frame.function_name.empty() && frame.function_index == 0u &&
            frame.module_name.empty() && frame.module_id == 0u &&
            frame.instruction_offset == 0u && frame.block_index == 0u) {
            /*
             * Allow zeroed entry-like frames only if explicitly marked entry.
             */
            if (frame.kind != VMFrameKind::Entry) {
                return false;
            }
        }
    }

    if (frame.isNativeLike()) {
        if (frame.kind == VMFrameKind::Native && frame.native_target == 0u) {
            return false;
        }

        if (frame.kind == VMFrameKind::Extern && frame.extern_handle == 0u) {
            return false;
        }
    }

    return true;
}

} /* namespace vm */
} /* namespace veyra */