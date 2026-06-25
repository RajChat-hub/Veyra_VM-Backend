#include "veyra/Backend/BackendAction.h"

#include "veyra/VVM/VVM.h"

#include <fstream>

namespace veyra {
namespace backend {

/* ========================================================================= */
/* Constructors                                                              */
/* ========================================================================= */

BackendAction::BackendAction()
    : options_() {}

BackendAction::BackendAction(BackendOptions options) noexcept
    : options_(options) {}

/* ========================================================================= */
/* Options                                                                   */
/* ========================================================================= */

const BackendOptions& BackendAction::getOptions() const noexcept {
    return options_;
}

void BackendAction::setOptions(const BackendOptions& options) noexcept {
    options_ = options;
}

/* ========================================================================= */
/* Entry points                                                              */
/* ========================================================================= */

BackendActionResult BackendAction::runOnVIR(
    const vir::VIRModule& input_module) {

    if (!isWellFormed(options_)) {
        return makeError(BackendActionStatus::InvalidArgument,
                         "Backend options are not well formed");
    }

    vvm::VVMModule vvm_module;

    auto lower_res = lowerToVVM(input_module, vvm_module);
    if (!lower_res.ok()) {
        return lower_res;
    }

    return runOnVVM(vvm_module);
}

BackendActionResult BackendAction::runOnVVM(
    const vvm::VVMModule& input_module) {

    if (!isWellFormed(options_)) {
        return makeError(BackendActionStatus::InvalidArgument,
                         "Backend options are not well formed");
    }

    BackendActionResult result;

    /* Verification */
    if (options_.enable_verification) {
        auto ver = verifyVVM(input_module);
        if (!ver.ok()) {
            return ver;
        }
    }

    /* Dispatch backend */
    switch (options_.kind) {
        case BackendKind::VVM:
            return emitVVM(input_module, result);

        case BackendKind::VVMText:
            return emitVVMText(input_module, result);

        default:
            return makeError(BackendActionStatus::UnsupportedBackend,
                             "Unsupported backend kind");
    }
}

/* ========================================================================= */
/* Static helpers                                                            */
/* ========================================================================= */

BackendActionResult BackendAction::runVIR(
    const vir::VIRModule& input_module,
    const BackendOptions& options) {

    BackendAction action(options);
    return action.runOnVIR(input_module);
}

BackendActionResult BackendAction::runVVM(
    const vvm::VVMModule& input_module,
    const BackendOptions& options) {

    BackendAction action(options);
    return action.runOnVVM(input_module);
}

/* ========================================================================= */
/* Pipeline steps                                                            */
/* ========================================================================= */

BackendActionResult BackendAction::lowerToVVM(
    const vir::VIRModule& input_module,
    vvm::VVMModule& out_module) const {

    auto res = vvm::VVMLowering::lowerVIRModule(
        input_module,
        out_module,
        options_.vvm.lowering);

    if (!res.ok()) {
        return makeError(BackendActionStatus::LoweringFailed,
                         res.message);
    }

    return BackendActionResult{};
}

BackendActionResult BackendAction::verifyVVM(
    const vvm::VVMModule& module) const {

    auto res = vvm::VVMVerifier::verifyModule(
        module,
        options_.vvm.verifier);

    if (!res.success) {
        return makeError(BackendActionStatus::VerificationFailed,
                         "VVM verification failed");
    }

    return BackendActionResult{};
}

BackendActionResult BackendAction::emitVVM(
    const vvm::VVMModule& module,
    BackendActionResult& io_result) const {

    std::vector<std::uint8_t> buffer;

    auto write_res = vvm::VVMModuleWriter::writeModuleToBuffer(
        module,
        buffer,
        options_.vvm.writer);

    if (!write_res.ok()) {
        return makeError(BackendActionStatus::EmissionFailed,
                         write_res.message);
    }

    io_result.output_buffer = std::move(buffer);
    io_result.bytes_emitted = io_result.output_buffer.size();

    if (options_.output.output_kind == BackendOutputKind::File) {
        std::ofstream ofs(options_.output.output_path,
                          std::ios::binary);

        if (!ofs) {
            return makeError(BackendActionStatus::IOFailure,
                             "Failed to open output file");
        }

        ofs.write(
            reinterpret_cast<const char*>(io_result.output_buffer.data()),
            static_cast<std::streamsize>(io_result.output_buffer.size()));
    }

    return io_result;
}

BackendActionResult BackendAction::emitVVMText(
    const vvm::VVMModule& module,
    BackendActionResult& io_result) const {

    std::string text = vvm::VVMPrinter::formatModule(
        module,
        options_.vvm.printer);

    io_result.output_buffer.assign(text.begin(), text.end());
    io_result.bytes_emitted = io_result.output_buffer.size();

    if (options_.output.output_kind == BackendOutputKind::File) {
        std::ofstream ofs(options_.output.output_path);

        if (!ofs) {
            return makeError(BackendActionStatus::IOFailure,
                             "Failed to open output file");
        }

        ofs.write(text.data(),
                  static_cast<std::streamsize>(text.size()));
    }

    return io_result;
}

/* ========================================================================= */
/* Helpers                                                                   */
/* ========================================================================= */

BackendActionResult BackendAction::makeError(
    BackendActionStatus status,
    const std::string& message) noexcept {

    BackendActionResult r;
    r.status = status;
    r.message = message;
    return r;
}

} /* namespace backend */
} /* namespace veyra */