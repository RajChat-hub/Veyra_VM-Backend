#include "veyravm/VMConfig.h"

namespace veyra {
namespace vm {

const char* toString(VMExecutionMode mode) noexcept {
    switch (mode) {
        case VMExecutionMode::Interpreter:
            return "interpreter";
        case VMExecutionMode::CheckedInterpreter:
            return "checked-interpreter";
        case VMExecutionMode::TraceInterpreter:
            return "trace-interpreter";
        default:
            return "invalid";
    }
}

const char* toString(VMStackGrowthPolicy policy) noexcept {
    switch (policy) {
        case VMStackGrowthPolicy::Fixed:
            return "fixed";
        case VMStackGrowthPolicy::Geometric:
            return "geometric";
        default:
            return "invalid";
    }
}

const char* toString(VMVerificationLevel level) noexcept {
    switch (level) {
        case VMVerificationLevel::None:
            return "none";
        case VMVerificationLevel::Basic:
            return "basic";
        case VMVerificationLevel::Full:
            return "full";
        default:
            return "invalid";
    }
}

const char* toString(VMNativeBridgeMode mode) noexcept {
    switch (mode) {
        case VMNativeBridgeMode::Disabled:
            return "disabled";
        case VMNativeBridgeMode::Safe:
            return "safe";
        case VMNativeBridgeMode::Trusted:
            return "trusted";
        default:
            return "invalid";
    }
}

} /* namespace vm */
} /* namespace veyra */