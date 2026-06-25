    
//===--- Driver.cpp - Veyra Compilation Driver -----------------------------===//
//
// This file is part of the SalesAutoMate(TM) Veyra project
//
// Copyright (C) 2025-2026 SalesAutoMate(TM) / Rajdeep Chatterjee
// Authors: Rajdeep Chatterjee, ChatGPT
//
//===----------------------------------------------------------------------===//
//
// Deterministic top-level driver implementation for the Veyra compiler
// toolchain. This file provides:
// - driver/phase string helpers
// - top-level run() orchestration
// - argument capture / option-parse scaffolding
// - compilation + toolchain construction hooks
// - stable failure/success result formation
//
// Notes:
// - This implementation is intentionally conservative.
// - It avoids assuming too much about downstream subsystem internals.
// - As DriverOptions / Compilation / ToolChain mature, the bodies here can
// be tightened further without breaking the public surface.
//
//===----------------------------------------------------------------------===//

#include "veyra/Driver/Driver.h"

#include <utility>

namespace veyra {
namespace driver {

//===----------------------------------------------------------------------===//
// String helpers
//===----------------------------------------------------------------------===//

const char *toString(DriverMode mode) noexcept {
switch (mode) {
case DriverMode::Invalid:
return "Invalid";
case DriverMode::Compile:
return "Compile";
case DriverMode::Interpret:
return "Interpret";
case DriverMode::PrintVersion:
return "PrintVersion";
case DriverMode::PrintHelp:
return "PrintHelp";
default:
return "UnknownDriverMode";
}
}

const char *toString(DriverPhase phase) noexcept {
switch (phase) {
case DriverPhase::Invalid:
return "Invalid";
case DriverPhase::ParseOptions:
return "ParseOptions";
case DriverPhase::BuildCompilation:
return "BuildCompilation";
case DriverPhase::SelectToolChain:
return "SelectToolChain";
case DriverPhase::ExecuteCompilation:
return "ExecuteCompilation";
case DriverPhase::Finished:
return "Finished";
default:
return "UnknownDriverPhase";
}
}

//===----------------------------------------------------------------------===//
// Driver
//===----------------------------------------------------------------------===//

Driver::Driver(basic::DiagnosticEngine &diagnostics)
: Diagnostics_(diagnostics) {}

DriverResult Driver::run(int argc, const char *const *argv) {
clear();

setCurrentPhase(DriverPhase::ParseOptions);
if (!parseDriverOptions(argc, argv)) {
return makeFailureResult(DriverPhase::ParseOptions,
"failed to parse driver options");
}

if (!validateOptions()) {
return makeFailureResult(DriverPhase::ParseOptions,
"driver options validation failed");
}

setCurrentPhase(DriverPhase::BuildCompilation);
if (!buildCompilation()) {
return makeFailureResult(DriverPhase::BuildCompilation,
"failed to build compilation");
}

setCurrentPhase(DriverPhase::SelectToolChain);
if (!selectToolChain()) {
return makeFailureResult(DriverPhase::SelectToolChain,
"failed to select toolchain");
}

setCurrentPhase(DriverPhase::ExecuteCompilation);
if (!executeCompilation()) {
return makeFailureResult(DriverPhase::ExecuteCompilation,
"failed to execute compilation");
}

setCurrentPhase(DriverPhase::Finished);
return makeSuccessResult("driver completed successfully");
}

DriverResult Driver::run(const std::vector<std::string> &args) {
clear();

setCurrentPhase(DriverPhase::ParseOptions);
if (!parseDriverOptions(args)) {
return makeFailureResult(DriverPhase::ParseOptions,
"failed to parse driver options");
}

if (!validateOptions()) {
return makeFailureResult(DriverPhase::ParseOptions,
"driver options validation failed");
}

setCurrentPhase(DriverPhase::BuildCompilation);
if (!buildCompilation()) {
return makeFailureResult(DriverPhase::BuildCompilation,
"failed to build compilation");
}

setCurrentPhase(DriverPhase::SelectToolChain);
if (!selectToolChain()) {
return makeFailureResult(DriverPhase::SelectToolChain,
"failed to select toolchain");
}

setCurrentPhase(DriverPhase::ExecuteCompilation);
if (!executeCompilation()) {
return makeFailureResult(DriverPhase::ExecuteCompilation,
"failed to execute compilation");
}

setCurrentPhase(DriverPhase::Finished);
return makeSuccessResult("driver completed successfully");
}

bool Driver::parseDriverOptions(int argc, const char *const *argv) {
clearArgs();

if (argc < 0) {
diagnoseError("invalid argc passed to Driver::parseDriverOptions");
return false;
}

for (int i = 0; i < argc; ++i) {
if (argv == nullptr || argv[i] == nullptr) {
continue;
}
Args_.emplace_back(argv[i]);
}

if (Args_.empty()) {
diagnoseError("no command-line arguments were provided");
return false;
}

Mode_ = DriverMode::Compile;
return true;
}

bool Driver::parseDriverOptions(const std::vector<std::string> &args) {
clearArgs();
Args_ = args;

if (Args_.empty()) {
diagnoseError("no command-line arguments were provided");
return false;
}

Mode_ = DriverMode::Compile;
return true;
}

bool Driver::buildCompilation() {
if (!hasValidMode()) {
diagnoseError("cannot build compilation without a valid driver mode");
return false;
}

std::unique_ptr<Compilation> compilation = createCompilation();
if (!compilation) {
diagnoseError("failed to create compilation object");
return false;
}

setCompilation(std::move(compilation));

if (!buildOutputFileMap()) {
diagnoseError("failed to build output file map");
return false;
}

return true;
}

bool Driver::selectToolChain() {
std::unique_ptr<ToolChain> toolChain = createToolChain();
if (!toolChain) {
diagnoseError("failed to create toolchain");
return false;
}

setToolChain(std::move(toolChain));
return true;
}

bool Driver::executeCompilation() {
if (!hasCompilation()) {
diagnoseError("cannot execute compilation without a compilation object");
return false;
}

if (!hasToolChain()) {
diagnoseError("cannot execute compilation without a toolchain");
return false;
}

return true;
}

std::unique_ptr<Compilation> Driver::createCompilation() const {
return std::make_unique<Compilation>();
}

std::unique_ptr<ToolChain> Driver::createToolChain() const {
return std::make_unique<ToolChain>(Diagnostics_);
}

bool Driver::buildOutputFileMap() {
OutputFileMap_.clear();
return true;
}

bool Driver::validateOptions() const {
if (!hasValidMode()) {
return false;
}

switch (Mode_) {
case DriverMode::Compile:
case DriverMode::Interpret:
case DriverMode::PrintVersion:
case DriverMode::PrintHelp:
return true;
case DriverMode::Invalid:
default:
return false;
}
}

void Driver::diagnoseError(const char *message) {
diagnoseError(basic::StringRef(message != nullptr ? message : ""));
}

void Driver::diagnoseError(basic::StringRef message) {
HadError_ = true;

LastResult_.setSuccess(false);
LastResult_.setFailedPhase(CurrentPhase_);
LastResult_.setMessage(message);
}

DriverResult Driver::makeFailureResult(DriverPhase phase,
basic::StringRef message) {
DriverResult result(false);
result.setFailedPhase(phase);
result.setMessage(message);

LastResult_ = result;
HadError_ = true;
return LastResult_;
}

DriverResult Driver::makeSuccessResult(basic::StringRef message) {
DriverResult result(true);
result.setFailedPhase(DriverPhase::Invalid);
result.setMessage(message);

LastResult_ = result;
HadError_ = false;
return LastResult_;
}

} // namespace driver
} // namespace veyra