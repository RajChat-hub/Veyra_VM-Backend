#ifndef VEYRAVM_VMSTACK_H
#define VEYRAVM_VMSTACK_H

/* Copyright (C) Rajdeep Chatterjee / SalesAutoMate(TM), 2025-2026 */

#include "veyravm/VMFrame.h"
#include "veyravm/VMValue.h"

#include <cstddef>
#include <cstdint>
#include <vector>

namespace veyra {
namespace vm {

enum class VMStackStatus : std::uint8_t {
    Ok = 0,
    InvalidArgument,
    InvalidState,
    Overflow,
    Underflow,
    OutOfMemory
};

struct VMStackConfig {
    std::size_t initial_value_capacity;
    std::size_t max_value_capacity;
    std::size_t initial_frame_capacity;
    std::size_t max_frame_capacity;
    bool zero_initialize_values;
    bool zero_initialize_frames;

    VMStackConfig() noexcept
        : initial_value_capacity(1024u),
          max_value_capacity(1024u * 1024u),
          initial_frame_capacity(128u),
          max_frame_capacity(64u * 1024u),
          zero_initialize_values(false),
          zero_initialize_frames(false) {}
};

struct VMStackStats {
    std::size_t value_count;
    std::size_t value_capacity;
    std::size_t peak_value_count;

    std::size_t frame_count;
    std::size_t frame_capacity;
    std::size_t peak_frame_count;

    std::size_t push_count;
    std::size_t pop_count;

    VMStackStats() noexcept
        : value_count(0),
          value_capacity(0),
          peak_value_count(0),
          frame_count(0),
          frame_capacity(0),
          peak_frame_count(0),
          push_count(0),
          pop_count(0) {}
};

class VMStack {
public:
    VMStack() noexcept;
    explicit VMStack(VMStackConfig config) noexcept;

    const VMStackConfig& getConfig() const noexcept;
    void setConfig(const VMStackConfig& config) noexcept;

    const VMStackStats& getStats() const noexcept;
    void resetStats() noexcept;

    VMStackStatus reserveValues(std::size_t capacity);
    VMStackStatus reserveFrames(std::size_t capacity);

    VMStackStatus pushValue(const VMValue& value);
    VMStackStatus pushValue(VMValue&& value);
    VMStackStatus popValue();
    VMStackStatus popValues(std::size_t count);
    VMValue* topValue() noexcept;
    const VMValue* topValue() const noexcept;

    VMValue* getValue(std::size_t index) noexcept;
    const VMValue* getValue(std::size_t index) const noexcept;

    VMStackStatus setValue(std::size_t index, const VMValue& value);
    VMStackStatus setValue(std::size_t index, VMValue&& value);

    std::size_t valueCount() const noexcept;
    std::size_t valueCapacity() const noexcept;
    bool valuesEmpty() const noexcept;

    VMStackStatus pushFrame(const VMFrame& frame);
    VMStackStatus pushFrame(VMFrame&& frame);
    VMStackStatus popFrame();
    VMFrame* topFrame() noexcept;
    const VMFrame* topFrame() const noexcept;

    VMFrame* getFrame(std::size_t index) noexcept;
    const VMFrame* getFrame(std::size_t index) const noexcept;

    VMStackStatus setFrame(std::size_t index, const VMFrame& frame);
    VMStackStatus setFrame(std::size_t index, VMFrame&& frame);

    std::size_t frameCount() const noexcept;
    std::size_t frameCapacity() const noexcept;
    bool framesEmpty() const noexcept;

    VMStackStatus enterFrame(const VMFrame& frame);
    VMStackStatus leaveFrame();

    void clearValues() noexcept;
    void clearFrames() noexcept;
    void clear() noexcept;

    std::vector<VMValue>& values() noexcept;
    const std::vector<VMValue>& values() const noexcept;

    std::vector<VMFrame>& frames() noexcept;
    const std::vector<VMFrame>& frames() const noexcept;

    bool isWellFormed() const noexcept;

private:
    VMStackConfig config_;
    VMStackStats stats_;
    std::vector<VMValue> values_;
    std::vector<VMFrame> frames_;

    void refreshStats() noexcept;
    static VMStackStatus makeCapacityError(std::size_t requested, std::size_t max_allowed) noexcept;
};

constexpr bool isValid(const VMStackConfig& config) noexcept {
    return config.initial_value_capacity <= config.max_value_capacity &&
           config.initial_frame_capacity <= config.max_frame_capacity;
}

const char* toString(VMStackStatus status) noexcept;

} /* namespace vm */
} /* namespace veyra */

#endif /* VEYRAVM_VMSTACK_H */