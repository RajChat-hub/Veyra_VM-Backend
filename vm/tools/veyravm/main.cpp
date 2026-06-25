/*
 * Veyra Virtual Machine
 * veyravm main.cpp
 *
 * Copyright (C) Rajdeep Chatterjee / SalesAutoMate(TM), 2025-2026
 */

#include "veyravm/VM.h"
#include "veyravm/VMConfig.h"
#include "veyravm/VMError.h"

#include <cstdlib>
#include <fstream>
#include <iostream>
#include <iterator>
#include <string>
#include <vector>

namespace veyra {
namespace vm {
namespace tool {

/* ========================================================================= */
/* CLI options                                                               */
/* ========================================================================= */

struct CLIOptions {
    bool show_help;
    bool show_version;
    bool verify_only;
    bool trace;
    bool no_verify;
    bool no_native;
    bool checked;
    bool quiet;

    std::string input_file;
    std::string target_triple;
    std::size_t max_steps;

    CLIOptions() noexcept
        : show_help(false),
          show_version(false),
          verify_only(false),
          trace(false),
          no_verify(false),
          no_native(false),
          checked(true),
          quiet(false),
          input_file(),
          target_triple(),
          max_steps(0) {}
};

/* ========================================================================= */
/* Text helpers                                                              */
/* ========================================================================= */

static void printBanner(std::ostream& os) {
    os << "Veyra Virtual Machine (" << getVMShortName() << ") "
       << getVMVersionString() << '\n';
    os << "Copyright (C) Rajdeep Chatterjee / SalesAutoMate(TM), 2025-2026\n";
}

static void printUsage(std::ostream& os, const char* argv0) {
    printBanner(os);
    os << '\n';
    os << "Usage:\n";
    os << "  " << argv0 << " [options] <module.vvm>\n";
    os << '\n';
    os << "Options:\n";
    os << "  --help               Show this help text\n";
    os << "  --version            Show version information\n";
    os << "  --verify-only        Load and verify module, do not run it\n";
    os << "  --trace              Enable trace interpreter mode\n";
    os << "  --checked            Enable checked interpreter mode (default)\n";
    os << "  --no-verify          Disable load-time verification\n";
    os << "  --no-native          Disable native bridge calls\n";
    os << "  --quiet              Reduce non-error output\n";
    os << "  --target <triple>    Override target triple\n";
    os << "  --max-steps <n>      Stop interpreter after at most n steps\n";
    os << '\n';
    os << "Examples:\n";
    os << "  " << argv0 << " hello.vvm\n";
    os << "  " << argv0 << " --verify-only program.vvm\n";
    os << "  " << argv0 << " --trace --max-steps 500 app.vvm\n";
}

static void printVersion(std::ostream& os) {
    printBanner(os);
    os << "VM name: " << getVMName() << '\n';
    os << "Status:  experimental v" << getVMVersionString() << '\n';
}

static bool parseUnsigned(const std::string& text, std::size_t& out_value) {
    if (text.empty()) {
        return false;
    }

    std::size_t value = 0u;
    for (char ch : text) {
        if (ch < '0' || ch > '9') {
            return false;
        }

        const std::size_t digit = static_cast<std::size_t>(ch - '0');
        if (value > (static_cast<std::size_t>(-1) - digit) / 10u) {
            return false;
        }

        value = (value * 10u) + digit;
    }

    out_value = value;
    return true;
}

/* ========================================================================= */
/* Parsing                                                                   */
/* ========================================================================= */

static bool parseArguments(
    int argc,
    char** argv,
    CLIOptions& out_options,
    std::string& out_error) {
    for (int i = 1; i < argc; ++i) {
        const std::string arg(argv[i] != nullptr ? argv[i] : "");

        if (arg == "--help" || arg == "-h") {
            out_options.show_help = true;
            continue;
        }

        if (arg == "--version" || arg == "-v") {
            out_options.show_version = true;
            continue;
        }

        if (arg == "--verify-only") {
            out_options.verify_only = true;
            continue;
        }

        if (arg == "--trace") {
            out_options.trace = true;
            out_options.checked = false;
            continue;
        }

        if (arg == "--checked") {
            out_options.checked = true;
            out_options.trace = false;
            continue;
        }

        if (arg == "--no-verify") {
            out_options.no_verify = true;
            continue;
        }

        if (arg == "--no-native") {
            out_options.no_native = true;
            continue;
        }

        if (arg == "--quiet" || arg == "-q") {
            out_options.quiet = true;
            continue;
        }

        if (arg == "--target") {
            if (i + 1 >= argc) {
                out_error = "--target requires a value";
                return false;
            }

            out_options.target_triple = argv[++i] != nullptr ? argv[i] : "";
            if (out_options.target_triple.empty()) {
                out_error = "--target requires a non-empty value";
                return false;
            }
            continue;
        }

        if (arg == "--max-steps") {
            if (i + 1 >= argc) {
                out_error = "--max-steps requires a numeric value";
                return false;
            }

            std::size_t parsed = 0u;
            if (!parseUnsigned(argv[++i] != nullptr ? argv[i] : "", parsed)) {
                out_error = "--max-steps requires a valid unsigned integer";
                return false;
            }

            out_options.max_steps = parsed;
            continue;
        }

        if (!arg.empty() && arg[0] == '-') {
            out_error = "unknown option: " + arg;
            return false;
        }

        if (!out_options.input_file.empty()) {
            out_error = "multiple input files were provided";
            return false;
        }

        out_options.input_file = arg;
    }

    return true;
}

/* ========================================================================= */
/* Config                                                                    */
/* ========================================================================= */

static VMConfig buildConfig(const CLIOptions& options) {
    VMConfig config = makeDefaultVMConfig();

    if (options.trace) {
        config.execution_mode = VMExecutionMode::TraceInterpreter;
        config.dispatch.enable_trace_logging = true;
    } else if (options.checked) {
        config.execution_mode = VMExecutionMode::CheckedInterpreter;
    } else {
        config.execution_mode = VMExecutionMode::Interpreter;
    }

    if (options.no_verify) {
        config.verification_level = VMVerificationLevel::None;
        config.loader.verify_on_load = false;
    } else {
        config.verification_level = VMVerificationLevel::Full;
        config.loader.verify_on_load = true;
    }

    if (options.no_native) {
        config.runtime_binding.native_bridge_mode = VMNativeBridgeMode::Disabled;
        config.runtime_binding.enable_extern_calls = false;
    }

    if (!options.target_triple.empty()) {
        config.target_triple = options.target_triple;
    }

    return config;
}

/* ========================================================================= */
/* Diagnostics                                                               */
/* ========================================================================= */

static void printVMErrors(const VM& vm, std::ostream& os) {
    const VMErrorState& state = vm.errors();
    if (state.empty()) {
        return;
    }

    os << "VM diagnostics:\n";
    os << state.formatAll() << '\n';
}

static void printRunResult(
    const VMRunResult& result,
    const CLIOptions& options,
    std::ostream& os) {
    if (options.quiet && result.ok()) {
        return;
    }

    os << "Run status: " << toString(result.status) << '\n';

    if (!result.message.empty()) {
        os << "Message:    " << result.message << '\n';
    }

    os << "Exit code:  " << result.exit_code << '\n';
    os << "Steps:      " << result.executed_steps << '\n';

    os << "Interpreter: " << toString(result.interpreter_result.status) << '\n';
    if (!result.interpreter_result.message.empty()) {
        os << "Interp msg: " << result.interpreter_result.message << '\n';
    }

    os << "Dispatch:   "
       << toString(result.interpreter_result.last_dispatch.status)
       << " / "
       << toString(result.interpreter_result.last_dispatch.action)
       << '\n';
}

/* ========================================================================= */
/* Tool execution                                                            */
/* ========================================================================= */

static int runVerifyOnly(const CLIOptions& options) {
    const VMConfig config = buildConfig(options);
    VM vm(config);

    const VMStatus init_status = vm.initialize();
    if (init_status != VMStatus::Ok) {
        std::cerr << "error: failed to initialize VM: "
                  << toString(init_status) << '\n';
        printVMErrors(vm, std::cerr);
        return 1;
    }

    const ModuleLoaderResult load_result = vm.loadModuleFromFile(options.input_file);
    if (!load_result.ok()) {
        std::cerr << "error: failed to load module: "
                  << toString(load_result.status) << '\n';
        if (!load_result.message.empty()) {
            std::cerr << load_result.message << '\n';
        }
        printVMErrors(vm, std::cerr);
        return 1;
    }

    if (!options.quiet) {
        std::cout << "module verified successfully: "
                  << options.input_file << '\n';
        std::cout << "module index: " << load_result.module_index << '\n';
        std::cout << "loaded modules: " << vm.moduleCount() << '\n';
    }

    return 0;
}

static int runModule(const CLIOptions& options) {
    const VMConfig config = buildConfig(options);
    VM vm(config);

    const VMStatus init_status = vm.initialize();
    if (init_status != VMStatus::Ok) {
        std::cerr << "error: failed to initialize VM: "
                  << toString(init_status) << '\n';
        printVMErrors(vm, std::cerr);
        return 1;
    }

    const ModuleLoaderResult load_result = vm.loadModuleFromFile(options.input_file);
    if (!load_result.ok()) {
        std::cerr << "error: failed to load module: "
                  << toString(load_result.status) << '\n';
        if (!load_result.message.empty()) {
            std::cerr << load_result.message << '\n';
        }
        printVMErrors(vm, std::cerr);
        return 1;
    }

    if (options.max_steps != 0u) {
        Interpreter* interpreter = vm.getInterpreter();
        if (interpreter != nullptr) {
            InterpreterOptions interp_options = interpreter->getOptions();
            interp_options.max_steps_per_run = options.max_steps;
            interpreter->setOptions(interp_options);
        }
    }

    const VMRunResult run_result = vm.run();
    printRunResult(run_result, options, std::cout);

    if (!run_result.ok()) {
        printVMErrors(vm, std::cerr);
        return 1;
    }

    return static_cast<int>(run_result.exit_code & 0xffu);
}

} /* namespace tool */
} /* namespace vm */
} /* namespace veyra */

/* ========================================================================= */
/* main                                                                      */
/* ========================================================================= */

int main(int argc, char** argv) {
    using namespace veyra::vm;
    using namespace veyra::vm::tool;

    CLIOptions options;
    std::string parse_error;

    if (!parseArguments(argc, argv, options, parse_error)) {
        std::cerr << "error: " << parse_error << '\n';
        printUsage(std::cerr, argc > 0 && argv[0] != nullptr ? argv[0] : "veyravm");
        return 1;
    }

    if (options.show_help) {
        printUsage(std::cout, argc > 0 && argv[0] != nullptr ? argv[0] : "veyravm");
        return 0;
    }

    if (options.show_version) {
        printVersion(std::cout);
        return 0;
    }

    if (options.input_file.empty()) {
        std::cerr << "error: no input module file was provided\n";
        printUsage(std::cerr, argc > 0 && argv[0] != nullptr ? argv[0] : "veyravm");
        return 1;
    }

    if (options.verify_only) {
        return runVerifyOnly(options);
    }

    return runModule(options);
}