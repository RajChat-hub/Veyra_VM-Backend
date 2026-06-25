#include "veyravm/VMStack.h"

#include <utility>

namespace veyra {
namespace vm {

VMStack::VMStack() noexcept
    : config_(),
      stats_(),
      values_(),
      frames_() {
    if (config_.initial_value_stack_slots > 0u) {
        values_.reserve(config_.initial_value_stack_slots);
    }
    if (config_.initial_call_frames > 0u) {
        frames_.reserve(config_.initial_call_frames);
    }
    refreshStats();
}

VMStack::VMStack(VMStackConfig config) noexcept
    : config_(std::move(config)),
      stats_(),
      values_(),
      frames_() {
    if (config_.initial_value_stack_slots > 0u) {
        values_.reserve(config_.initial_value_stack_slots);
    }
    if (config_.initial_call_frames > 0u) {
        frames_.reserve(config_.initial_call_frames);
    }
    refreshStats();
}

const VMStackConfig& VMStack::getConfig() const noexcept {
    return config_;
}

void VMStack::setConfig(const VMStackConfig& config) noexcept {
    config_ = config;
}

const VMStackStats& VMStack::getStats() const noexcept {
    return stats_;
}

void VMStack::resetStats() noexcept {
    stats_ = VMStackStats();
    refreshStats();
}

VMStackStatus VMStack::reserveValues(std::size_t capacity) {
    if (capacity > config_.max_value_stack_slots) {
        return makeCapacityError(capacity, config_.max_value_stack_slots);
    }

    try {
        values_.reserve(capacity);
    } catch (...) {
        return VMStackStatus::OutOfMemory;
    }

    refreshStats();
    return VMStackStatus::Ok;
}

VMStackStatus VMStack::reserveFrames(std::size_t capacity) {
    if (capacity > config_.max_call_frames) {
        return makeCapacityError(capacity, config_.max_call_frames);
    }

    try {
        frames_.reserve(capacity);
    } catch (...) {
        return VMStackStatus::OutOfMemory;
    }

    refreshStats();
    return VMStackStatus::Ok;
}

VMStackStatus VMStack::pushValue(const VMValue& value) {
    if (values_.size() >= config_.max_value_stack_slots) {
        return VMStackStatus::Overflow;
    }

    try {
        values_.push_back(value);
    } catch (...) {
        return VMStackStatus::OutOfMemory;
    }

    ++stats_.push_count;
    refreshStats();
    return VMStackStatus::Ok;
}

VMStackStatus VMStack::pushValue(VMValue&& value) {
    if (values_.size() >= config_.max_value_stack_slots) {
        return VMStackStatus::Overflow;
    }

    try {
        values_.push_back(std::move(value));
    } catch (...) {
        return VMStackStatus::OutOfMemory;
    }

    ++stats_.push_count;
    refreshStats();
    return VMStackStatus::Ok;
}

VMStackStatus VMStack::popValue() {
    if (values_.empty()) {
        return VMStackStatus::Underflow;
    }

    values_.pop_back();
    ++stats_.pop_count;
    refreshStats();
    return VMStackStatus::Ok;
}

VMStackStatus VMStack::popValues(std::size_t count) {
    if (count > values_.size()) {
        return VMStackStatus::Underflow;
    }

    for (std::size_t i = 0; i < count; ++i) {
        values_.pop_back();
    }

    stats_.pop_count += count;
    refreshStats();
    return VMStackStatus::Ok;
}

VMValue* VMStack::topValue() noexcept {
    if (values_.empty()) {
        return nullptr;
    }
    return &values_.back();
}

const VMValue* VMStack::topValue() const noexcept {
    if (values_.empty()) {
        return nullptr;
    }
    return &values_.back();
}

VMValue* VMStack::getValue(std::size_t index) noexcept {
    if (index >= values_.size()) {
        return nullptr;
    }
    return &values_[index];
}

const VMValue* VMStack::getValue(std::size_t index) const noexcept {
    if (index >= values_.size()) {
        return nullptr;
    }
    return &values_[index];
}

VMStackStatus VMStack::setValue(std::size_t index, const VMValue& value) {
    if (index >= values_.size()) {
        return VMStackStatus::InvalidArgument;
    }

    values_[index] = value;
    return VMStackStatus::Ok;
}

VMStackStatus VMStack::setValue(std::size_t index, VMValue&& value) {
    if (index >= values_.size()) {
        return VMStackStatus::InvalidArgument;
    }

    values_[index] = std::move(value);
    return VMStackStatus::Ok;
}

std::size_t VMStack::valueCount() const noexcept {
    return values_.size();
}

std::size_t VMStack::valueCapacity() const noexcept {
    return values_.capacity();
}

bool VMStack::valuesEmpty() const noexcept {
    return values_.empty();
}

VMStackStatus VMStack::pushFrame(const VMFrame& frame) {
    if (frames_.size() >= config_.max_call_frames) {
        return VMStackStatus::Overflow;
    }

    try {
        frames_.push_back(frame);
    } catch (...) {
        return VMStackStatus::OutOfMemory;
    }

    frames_.back().frame_index = frames_.size() - 1u;
    ++stats_.push_count;
    refreshStats();
    return VMStackStatus::Ok;
}

VMStackStatus VMStack::pushFrame(VMFrame&& frame) {
    if (frames_.size() >= config_.max_call_frames) {
        return VMStackStatus::Overflow;
    }

    try {
        frames_.push_back(std::move(frame));
    } catch (...) {
        return VMStackStatus::OutOfMemory;
    }

    frames_.back().frame_index = frames_.size() - 1u;
    ++stats_.push_count;
    refreshStats();
    return VMStackStatus::Ok;
}

VMStackStatus VMStack::popFrame() {
    if (frames_.empty()) {
        return VMStackStatus::Underflow;
    }

    frames_.pop_back();
    ++stats_.pop_count;
    refreshStats();
    return VMStackStatus::Ok;
}

VMFrame* VMStack::topFrame() noexcept {
    if (frames_.empty()) {
        return nullptr;
    }
    return &frames_.back();
}

const VMFrame* VMStack::topFrame() const noexcept {
    if (frames_.empty()) {
        return nullptr;
    }
    return &frames_.back();
}

VMFrame* VMStack::getFrame(std::size_t index) noexcept {
    if (index >= frames_.size()) {
        return nullptr;
    }
    return &frames_[index];
}

const VMFrame* VMStack::getFrame(std::size_t index) const noexcept {
    if (index >= frames_.size()) {
        return nullptr;
    }
    return &frames_[index];
}

VMStackStatus VMStack::setFrame(std::size_t index, const VMFrame& frame) {
    if (index >= frames_.size()) {
        return VMStackStatus::InvalidArgument;
    }

    frames_[index] = frame;
    frames_[index].frame_index = index;
    return VMStackStatus::Ok;
}

VMStackStatus VMStack::setFrame(std::size_t index, VMFrame&& frame) {
    if (index >= frames_.size()) {
        return VMStackStatus::InvalidArgument;
    }

    frames_[index] = std::move(frame);
    frames_[index].frame_index = index;
    return VMStackStatus::Ok;
}

std::size_t VMStack::frameCount() const noexcept {
    return frames_.size();
}

std::size_t VMStack::frameCapacity() const noexcept {
    return frames_.capacity();
}

bool VMStack::framesEmpty() const noexcept {
    return frames_.empty();
}

VMStackStatus VMStack::enterFrame(const VMFrame& frame) {
    return pushFrame(frame);
}

VMStackStatus VMStack::leaveFrame() {
    return popFrame();
}

void VMStack::clearValues() noexcept {
    values_.clear();
    refreshStats();
}

void VMStack::clearFrames() noexcept {
    frames_.clear();
    refreshStats();
}

void VMStack::clear() noexcept {
    values_.clear();
    frames_.clear();
    refreshStats();
}

std::vector<VMValue>& VMStack::values() noexcept {
    return values_;
}

const std::vector<VMValue>& VMStack::values() const noexcept {
    return values_;
}

std::vector<VMFrame>& VMStack::frames() noexcept {
    return frames_;
}

const std::vector<VMFrame>& VMStack::frames() const noexcept {
    return frames_;
}

bool VMStack::isWellFormed() const noexcept {
    if (!isValid(config_)) {
        return false;
    }

    if (values_.size() > config_.max_value_stack_slots) {
        return false;
    }

    if (frames_.size() > config_.max_call_frames) {
        return false;
    }

    for (std::size_t i = 0; i < frames_.size(); ++i) {
        if (!vm::isWellFormed(frames_[i])) {
            return false;
        }
        if (frames_[i].frame_index != i) {
            return false;
        }
    }

    return true;
}

void VMStack::refreshStats() noexcept {
    stats_.value_count = values_.size();
    stats_.value_capacity = values_.capacity();
    if (stats_.value_count > stats_.peak_value_count) {
        stats_.peak_value_count = stats_.value_count;
    }

    stats_.frame_count = frames_.size();
    stats_.frame_capacity = frames_.capacity();
    if (stats_.frame_count > stats_.peak_frame_count) {
        stats_.peak_frame_count = stats_.frame_count;
    }
}

VMStackStatus VMStack::makeCapacityError(std::size_t requested, std::size_t max_allowed) noexcept {
    (void)requested;
    (void)max_allowed;
    return VMStackStatus::Overflow;
}

const char* toString(VMStackStatus status) noexcept {
    switch (status) {
        case VMStackStatus::Ok:
            return "ok";
        case VMStackStatus::InvalidArgument:
            return "invalid-argument";
        case VMStackStatus::InvalidState:
            return "invalid-state";
        case VMStackStatus::Overflow:
            return "overflow";
        case VMStackStatus::Underflow:
            return "underflow";
        case VMStackStatus::OutOfMemory:
            return "out-of-memory";
        default:
            return "unknown";
    }
}

} /* namespace vm */
} /* namespace veyra */
