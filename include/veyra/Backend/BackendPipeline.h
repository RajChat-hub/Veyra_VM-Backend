#ifndef VEYRA_BACKEND_BACKENDPIPELINE_H
#define VEYRA_BACKEND_BACKENDPIPELINE_H

/* Copyright (C) Rajdeep Chatterjee / SalesAutoMate(TM), 2025-2026 */

#include "veyra/Backend/BackendAction.h"
#include "veyra/Backend/BackendContext.h"
#include "veyra/Backend/BackendOptions.h"
#include "veyra/VIR/VIRModule.h"
#include "veyra/VVM/VVMModule.h"

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace veyra {
namespace backend {

/* ========================================================================= */
/* Backend Pipeline Status                                                   */
/* ========================================================================= */

enum class BackendPipelineStatus : std::uint8_t {
    Ok = 0,
    InvalidArgument,
    InvalidState,
    ContextInitializationFailed,
    ActionFailed,
    UnsupportedInput
};

/* ========================================================================= */
/* Backend Pipeline Stage                                                    */
/* ========================================================================= */

enum class BackendPipelineStage : std::uint8_t {
    None = 0,
    InitializeContext,
    AttachInput,
    LowerToVVM,
    VerifyVVM,
    EmitOutput,
    Finalize
};

/* ========================================================================= */
/* Backend Pipeline Message                                                  */
/* ========================================================================= */

struct BackendPipelineMessage {
    BackendPipelineStage stage;
    std::string text;

    BackendPipelineMessage()
        : stage(BackendPipelineStage::None),
          text() {}

    BackendPipelineMessage(BackendPipelineStage pipeline_stage, std::string message_text)
        : stage(pipeline_stage),
          text(std::move(message_text)) {}
};

/* ========================================================================= */
/* Backend Pipeline Result                                                   */
/* ========================================================================= */

struct BackendPipelineResult {
    BackendPipelineStatus status;
    std::string message;

    BackendActionResult action_result;
    std::vector<BackendPipelineMessage> messages;

    BackendPipelineResult() noexcept
        : status(BackendPipelineStatus::Ok),
          message(),
          action_result(),
          messages() {}

    bool ok() const noexcept {
        return status == BackendPipelineStatus::Ok;
    }
};

/* ========================================================================= */
/* Backend Pipeline                                                          */
/* ========================================================================= */

class BackendPipeline {
public:
    BackendPipeline();
    explicit BackendPipeline(BackendOptions options) noexcept;

    const BackendOptions& getOptions() const noexcept;
    void setOptions(const BackendOptions& options) noexcept;

    BackendContext& context() noexcept;
    const BackendContext& context() const noexcept;

    BackendPipelineResult runOnVIR(const vir::VIRModule& input_module);
    BackendPipelineResult runOnVVM(const vvm::VVMModule& input_module);

    static BackendPipelineResult runVIR(
        const vir::VIRModule& input_module,
        const BackendOptions& options);

    static BackendPipelineResult runVVM(
        const vvm::VVMModule& input_module,
        const BackendOptions& options);

private:
    BackendOptions options_;
    BackendContext context_;
    BackendAction action_;

    static BackendPipelineResult makeError(
        BackendPipelineStatus status,
        const std::string& message) noexcept;

    static void addMessage(
        BackendPipelineResult& result,
        BackendPipelineStage stage,
        const std::string& text);

    BackendPipelineResult initializeContext();
};

} /* namespace backend */
} /* namespace veyra */

#endif /* VEYRA_BACKEND_BACKENDPIPELINE_H */