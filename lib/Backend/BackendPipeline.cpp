#include "veyra/Backend/BackendPipeline.h"

/* Copyright (C) Rajdeep Chatterjee / SalesAutoMate(TM), 2025-2026 */

namespace veyra {
namespace backend {

/* ========================================================================= */
/* Constructors                                                              */
/* ========================================================================= */

BackendPipeline::BackendPipeline()
    : options_(),
      context_(options_),
      action_(options_) {}

BackendPipeline::BackendPipeline(BackendOptions options) noexcept
    : options_(options),
      context_(options),
      action_(options) {}

/* ========================================================================= */
/* Options                                                                   */
/* ========================================================================= */

const BackendOptions& BackendPipeline::getOptions() const noexcept {
    return options_;
}

void BackendPipeline::setOptions(const BackendOptions& options) noexcept {
    options_ = options;
    context_.setOptions(options);
    action_.setOptions(options);
}

/* ========================================================================= */
/* Context access                                                            */
/* ========================================================================= */

BackendContext& BackendPipeline::context() noexcept {
    return context_;
}

const BackendContext& BackendPipeline::context() const noexcept {
    return context_;
}

/* ========================================================================= */
/* Static helpers                                                            */
/* ========================================================================= */

BackendPipelineResult BackendPipeline::runVIR(
    const vir::VIRModule& input_module,
    const BackendOptions& options) {
    BackendPipeline pipeline(options);
    return pipeline.runOnVIR(input_module);
}

BackendPipelineResult BackendPipeline::runVVM(
    const vvm::VVMModule& input_module,
    const BackendOptions& options) {
    BackendPipeline pipeline(options);
    return pipeline.runOnVVM(input_module);
}

/* ========================================================================= */
/* Pipeline entry points                                                     */
/* ========================================================================= */

BackendPipelineResult BackendPipeline::runOnVIR(const vir::VIRModule& input_module) {
    BackendPipelineResult result = initializeContext();
    if (!result.ok()) {
        return result;
    }

    context_.attachVIRModule(&input_module);
    addMessage(result, BackendPipelineStage::AttachInput, "Attached VIR input module");

    addMessage(result, BackendPipelineStage::LowerToVVM, "Starting VIR -> VVM lowering and backend emission");
    result.action_result = action_.runOnVIR(input_module);

    if (!result.action_result.ok()) {
        result.status = BackendPipelineStatus::ActionFailed;
        result.message = result.action_result.message.empty()
            ? "Backend action failed for VIR input"
            : result.action_result.message;
        return result;
    }

    if (isVVMBackendKind(options_.kind)) {
        addMessage(result, BackendPipelineStage::VerifyVVM, "VVM verification stage completed inside backend action");
        addMessage(result, BackendPipelineStage::EmitOutput, "Backend output emitted successfully");
    }

    addMessage(result, BackendPipelineStage::Finalize, "Backend pipeline finished successfully");
    result.status = BackendPipelineStatus::Ok;
    return result;
}

BackendPipelineResult BackendPipeline::runOnVVM(const vvm::VVMModule& input_module) {
    BackendPipelineResult result = initializeContext();
    if (!result.ok()) {
        return result;
    }

    context_.attachVVMModule(&input_module);
    addMessage(result, BackendPipelineStage::AttachInput, "Attached VVM input module");

    if (!isVVMBackendKind(options_.kind)) {
        result.status = BackendPipelineStatus::UnsupportedInput;
        result.message = "Current backend kind does not support direct VVM input";
        return result;
    }

    addMessage(result, BackendPipelineStage::VerifyVVM, "Starting VVM verification and emission");
    result.action_result = action_.runOnVVM(input_module);

    if (!result.action_result.ok()) {
        result.status = BackendPipelineStatus::ActionFailed;
        result.message = result.action_result.message.empty()
            ? "Backend action failed for VVM input"
            : result.action_result.message;
        return result;
    }

    addMessage(result, BackendPipelineStage::EmitOutput, "Backend output emitted successfully");
    addMessage(result, BackendPipelineStage::Finalize, "Backend pipeline finished successfully");

    result.status = BackendPipelineStatus::Ok;
    return result;
}

/* ========================================================================= */
/* Internal helpers                                                          */
/* ========================================================================= */

BackendPipelineResult BackendPipeline::initializeContext() {
    BackendPipelineResult result;

    if (!isWellFormed(options_)) {
        result.status = BackendPipelineStatus::InvalidArgument;
        result.message = "Backend options are not well formed";
        return result;
    }

    context_.reset();
    context_.setOptions(options_);
    action_.setOptions(options_);

    addMessage(result, BackendPipelineStage::InitializeContext, "Initializing backend context");

    const BackendContextStatus init_status = context_.initialize();
    if (init_status != BackendContextStatus::Ok) {
        result.status = BackendPipelineStatus::ContextInitializationFailed;

        if (context_.hasError()) {
            result.message = context_.getLastError();
        } else {
            switch (init_status) {
                case BackendContextStatus::InvalidArgument:
                    result.message = "Backend context rejected invalid arguments";
                    break;
                case BackendContextStatus::InvalidState:
                    result.message = "Backend context entered an invalid state";
                    break;
                case BackendContextStatus::NotInitialized:
                    result.message = "Backend context could not be initialized";
                    break;
                case BackendContextStatus::AlreadyInitialized:
                    result.message = "Backend context was already initialized";
                    break;
                case BackendContextStatus::Ok:
                default:
                    result.message = "Unknown backend context initialization failure";
                    break;
            }
        }

        return result;
    }

    addMessage(result, BackendPipelineStage::InitializeContext, "Backend context initialized successfully");
    result.status = BackendPipelineStatus::Ok;
    return result;
}

BackendPipelineResult BackendPipeline::makeError(
    BackendPipelineStatus status,
    const std::string& message) noexcept {
    BackendPipelineResult result;
    result.status = status;
    result.message = message;
    return result;
}

void BackendPipeline::addMessage(
    BackendPipelineResult& result,
    BackendPipelineStage stage,
    const std::string& text) {
    result.messages.emplace_back(stage, text);
}

} /* namespace backend */
} /* namespace veyra */