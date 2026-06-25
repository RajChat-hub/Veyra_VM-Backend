//===--- ToolChain.cpp - Veyra Toolchain Selection and Execution -----------===//
//
// This file is part of the SalesAutoMate(TM) Veyra project
//
// Copyright (C) 2025-2026 SalesAutoMate(TM) / Rajdeep Chatterjee
// Authors: Rajdeep Chatterjee, ChatGPT
//
//===----------------------------------------------------------------------===//
//
// Implementation of the stable driver-side toolchain abstraction used to
// configure target metadata, store executable paths, classify jobs, and
// provide a default execution-ready result surface for higher-level driver
// orchestration.
//
//===----------------------------------------------------------------------===//

#include "veyra/Driver/ToolChain.h"

#include <utility>

namespace veyra {
namespace driver {

//===----------------------------------------------------------------------===//
// Enum string helpers
//===----------------------------------------------------------------------===//

const char *toString(ToolChainKind kind) noexcept {
  switch (kind) {
  case ToolChainKind::Invalid:
    return "Invalid";
  case ToolChainKind::Generic:
    return "Generic";
  case ToolChainKind::GNU:
    return "GNU";
  case ToolChainKind::Clang:
    return "Clang";
  case ToolChainKind::MSVC:
    return "MSVC";
  case ToolChainKind::MinGW:
    return "MinGW";
  case ToolChainKind::Custom:
    return "Custom";
  default:
    return "Invalid";
  }
}

const char *toString(ToolChainPlatform platform) noexcept {
  switch (platform) {
  case ToolChainPlatform::Invalid:
    return "Invalid";
  case ToolChainPlatform::Windows:
    return "Windows";
  case ToolChainPlatform::Linux:
    return "Linux";
  case ToolChainPlatform::Darwin:
    return "Darwin";
  case ToolChainPlatform::FreeBSD:
    return "FreeBSD";
  case ToolChainPlatform::Unknown:
    return "Unknown";
  default:
    return "Invalid";
  }
}

const char *toString(ToolKind kind) noexcept {
  switch (kind) {
  case ToolKind::Invalid:
    return "Invalid";
  case ToolKind::Frontend:
    return "Frontend";
  case ToolKind::LLVMBackend:
    return "LLVMBackend";
  case ToolKind::Assembler:
    return "Assembler";
  case ToolKind::Linker:
    return "Linker";
  case ToolKind::Archiver:
    return "Archiver";
  case ToolKind::Interpreter:
    return "Interpreter";
  case ToolKind::Custom:
    return "Custom";
  default:
    return "Invalid";
  }
}

//===----------------------------------------------------------------------===//
// ToolChain
//===----------------------------------------------------------------------===//

ToolChainResult ToolChain::executeJob(const Job &job) {
  if (!validateJob(job)) {
    HadError_ = true;
    LastResult_ = makeFailureResult("toolchain rejected invalid job");
    return LastResult_;
  }

  const ToolKind requiredToolKind = classifyToolForJob(job);
  if (requiredToolKind == ToolKind::Invalid) {
    HadError_ = true;
    LastResult_ =
        makeFailureResult("unable to classify required tool for job");
    return LastResult_;
  }

  if (requiredToolKind != ToolKind::Custom && !hasTool(requiredToolKind)) {
    std::string message = "required tool is not configured: ";
    message += toString(requiredToolKind);
    HadError_ = true;
    LastResult_ = makeFailureResult(message);
    return LastResult_;
  }

  if (job.hasExecutablePath()) {
    LastResult_ = makeSuccessResult("job is ready for external execution");
    return LastResult_;
  }

  if (requiredToolKind == ToolKind::Custom) {
    LastResult_ = makeSuccessResult("custom job accepted by toolchain");
    return LastResult_;
  }

  std::string message = "job mapped to tool: ";
  message += toString(requiredToolKind);
  message += " (execution delegated)";
  LastResult_ = makeSuccessResult(message);
  return LastResult_;
}

void ToolChain::diagnoseError(const char *message) {
  if (message == nullptr) {
    return;
  }

  HadError_ = true;

  // Best-effort integration with the host diagnostic engine.
  // This project-specific engine may expose richer APIs in its implementation.
  (void)Diagnostics_;
}

void ToolChain::diagnoseError(basic::StringRef message) {
  diagnoseError(message.data());
}

ToolChainResult ToolChain::makeFailureResult(basic::StringRef message,
                                             std::int32_t exitCode) const {
  ToolChainResult result(false);
  result.setMessage(message);
  result.setExitCode(exitCode);
  return result;
}

ToolChainResult ToolChain::makeSuccessResult(basic::StringRef message,
                                             std::int32_t exitCode) const {
  ToolChainResult result(true);
  result.setMessage(message);
  result.setExitCode(exitCode);
  return result;
}

} // namespace driver
} // namespace veyra