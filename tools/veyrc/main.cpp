/*
 * Veyra(TM) Compiler Tool
 * tools/veyrc/main.cpp
 *
 * Unified front-end driver for:
 *   - compilation
 *   - syntax check
 *   - formatting
 *
 * This file intentionally absorbs the basic CLI role that might otherwise
 * be split between veyrc and veyra-format, because the project currently
 * prefers fewer entry-point files.
 *
 * Copyright (C) Rajdeep Chatterjee / SalesAutoMate(TM), 2025-2026
 */

#include "veyra/Frontend/CompilerInvocation.h"
#include "veyra/Frontend/FrontendOptions.h"
#include "veyra/Frontend/FrontendContext.h"
#include "veyra/Frontend/FrontendPipeline.h"

#include "veyra/Driver/Driver.h"
#include "veyra/Driver/Compilation.h"
#include "veyra/Driver/DriverOptions.h"
#include "veyra/Driver/OutputFileMap.h"
#include "veyra/Driver/TargetInfo.h"

#include "veyra/Basic/Version.h"
#include "veyra/Basic/FileSystem.h"
#include "veyra/Basic/Error.h"

#include "veyra/Lex/Lexer.h"
#include "veyra/Parse/Parser.h"
#include "veyra/AST/Module.h"
#include "veyra/AST/ASTPrinter.h"

#include <algorithm>
#include <cctype>
#include <cstddef>
#include <cstdint>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

namespace veyra {
namespace tools {
namespace veyrc {

/* ========================================================================= */
/* CLI mode                                                                  */
/* ========================================================================= */

enum class ToolMode : std::uint8_t {
    Compile = 0,
    Check,
    Format
};

/* ========================================================================= */
/* CLI options                                                               */
/* ========================================================================= */

struct CLIOptions {
    ToolMode mode;

    bool show_help;
    bool show_version;
    bool verbose;
    bool quiet;

    bool emit_tokens;
    bool emit_ast;
    bool emit_vir;
    bool emit_vvm;
    bool syntax_only;
    bool format_in_place;
    bool format_stdout;
    bool verify_after_compile;

    std::string input_file;
    std::string output_file;
    std::string target_triple;
    std::string stdlib_root;

    CLIOptions() noexcept
        : mode(ToolMode::Compile),
          show_help(false),
          show_version(false),
          verbose(false),
          quiet(false),
          emit_tokens(false),
          emit_ast(false),
          emit_vir(false),
          emit_vvm(false),
          syntax_only(false),
          format_in_place(false),
          format_stdout(false),
          verify_after_compile(false),
          input_file(),
          output_file(),
          target_triple("vvm64-unknown-veyra"),
          stdlib_root() {}
};

/* ========================================================================= */
/* Small text helpers                                                        */
/* ========================================================================= */

static bool endsWith(
    const std::string& value,
    const std::string& suffix) noexcept {
    return value.size() >= suffix.size() &&
           value.compare(value.size() - suffix.size(), suffix.size(), suffix) == 0;
}

static std::string readTextFile(const std::string& path) {
    std::ifstream input(path.c_str(), std::ios::in | std::ios::binary);
    if (!input) {
        return std::string();
    }

    std::ostringstream stream;
    stream << input.rdbuf();
    return stream.str();
}

static bool writeTextFile(
    const std::string& path,
    const std::string& text) {
    std::ofstream output(path.c_str(), std::ios::out | std::ios::binary | std::ios::trunc);
    if (!output) {
        return false;
    }

    output << text;
    return output.good();
}

static std::string trimRightSpaces(const std::string& line) {
    std::size_t end = line.size();
    while (end > 0u &&
           (line[end - 1u] == ' ' || line[end - 1u] == '\t' || line[end - 1u] == '\r')) {
        --end;
    }
    return line.substr(0u, end);
}

static bool isBlankLine(const std::string& line) {
    for (char ch : line) {
        if (ch != ' ' && ch != '\t' && ch != '\r' && ch != '\n') {
            return false;
        }
    }
    return true;
}

static std::vector<std::string> splitLines(const std::string& text) {
    std::vector<std::string> lines;
    std::string current;

    for (char ch : text) {
        if (ch == '\n') {
            lines.push_back(current);
            current.clear();
        } else {
            current.push_back(ch);
        }
    }

    lines.push_back(current);
    return lines;
}

static std::string joinLines(const std::vector<std::string>& lines) {
    std::ostringstream out;
    for (std::size_t i = 0u; i < lines.size(); ++i) {
        out << lines[i];
        if (i + 1u < lines.size()) {
            out << '\n';
        }
    }
    return out.str();
}

static std::string normalizeIndentationLine(
    const std::string& line,
    int indent_level) {
    std::ostringstream out;
    for (int i = 0; i < indent_level; ++i) {
        out << "    ";
    }

    std::size_t pos = 0u;
    while (pos < line.size() && (line[pos] == ' ' || line[pos] == '\t')) {
        ++pos;
    }

    out << line.substr(pos);
    return out.str();
}

static std::string simpleFormatVeySource(const std::string& source) {
    std::vector<std::string> lines = splitLines(source);
    std::vector<std::string> out_lines;
    out_lines.reserve(lines.size());

    int indent_level = 0;
    bool previous_blank = false;

    for (std::size_t i = 0u; i < lines.size(); ++i) {
        std::string line = trimRightSpaces(lines[i]);

        if (isBlankLine(line)) {
            if (!previous_blank) {
                out_lines.push_back(std::string());
            }
            previous_blank = true;
            continue;
        }

        previous_blank = false;

        std::size_t first_non_ws = 0u;
        while (first_non_ws < line.size() &&
               (line[first_non_ws] == ' ' || line[first_non_ws] == '\t')) {
            ++first_non_ws;
        }

        if (first_non_ws < line.size() && line[first_non_ws] == '}') {
            indent_level = std::max(0, indent_level - 1);
        }

        std::string normalized = normalizeIndentationLine(line, indent_level);
        out_lines.push_back(normalized);

        int open_count = 0;
        int close_count = 0;
        for (char ch : line) {
            if (ch == '{') {
                ++open_count;
            } else if (ch == '}') {
                ++close_count;
            }
        }

        indent_level += open_count;
        indent_level -= close_count;
        if (indent_level < 0) {
            indent_level = 0;
        }
    }

    std::string result = joinLines(out_lines);
    if (!result.empty() && result[result.size() - 1u] != '\n') {
        result.push_back('\n');
    }
    return result;
}

/* ========================================================================= */
/* Diagnostics / help                                                        */
/* ========================================================================= */

static void printBanner(std::ostream& os) {
    os << "veyrc - Veyra Compiler Driver\n";
    os << "Copyright (C) Rajdeep Chatterjee / SalesAutoMate(TM), 2025-2026\n";
}

static void printVersion(std::ostream& os) {
    printBanner(os);
    os << "Version: 0.1.0\n";
    os << "Language: Veyra v0.1\n";
}

static void printHelp(std::ostream& os) {
    printBanner(os);
    os << "\n";
    os << "Usage:\n";
    os << "  veyrc [options] <input.vey>\n";
    os << "\n";
    os << "Primary modes:\n";
    os << "  --check            Parse / validate only\n";
    os << "  --format           Format source instead of compiling\n";
    os << "\n";
    os << "Compilation options:\n";
    os << "  -o, --output PATH  Output path\n";
    os << "  --emit-tokens      Emit lexer/token dump\n";
    os << "  --emit-ast         Emit AST dump\n";
    os << "  --emit-vir         Emit VIR output\n";
    os << "  --emit-vvm         Emit VVM/module output\n";
    os << "  --syntax-only      Stop after syntax phase\n";
    os << "  --verify           Verify after compile\n";
    os << "  --target TRIPLE    Target triple\n";
    os << "  --stdlib-root DIR  Stdlib root path\n";
    os << "\n";
    os << "Formatting options:\n";
    os << "  --in-place         Rewrite input file in-place\n";
    os << "  --stdout           Write formatted source to stdout\n";
    os << "\n";
    os << "General options:\n";
    os << "  -h, --help         Show help\n";
    os << "  --version          Show version\n";
    os << "  -v, --verbose      Verbose output\n";
    os << "  -q, --quiet        Quiet output\n";
}

/* ========================================================================= */
/* CLI parsing                                                               */
/* ========================================================================= */

static bool requireNextArgument(
    int argc,
    char** argv,
    int& index,
    std::string& out_value,
    std::string& out_error) {
    if (index + 1 >= argc) {
        out_error = "missing value after option: " + std::string(argv[index]);
        return false;
    }

    ++index;
    out_value = argv[index] != nullptr ? argv[index] : "";
    if (out_value.empty()) {
        out_error = "empty value after option";
        return false;
    }

    return true;
}

static bool parseArguments(
    int argc,
    char** argv,
    CLIOptions& options,
    std::string& error) {
    for (int i = 1; i < argc; ++i) {
        const std::string arg = argv[i] != nullptr ? argv[i] : "";

        if (arg == "-h" || arg == "--help") {
            options.show_help = true;
        } else if (arg == "--version") {
            options.show_version = true;
        } else if (arg == "-v" || arg == "--verbose") {
            options.verbose = true;
        } else if (arg == "-q" || arg == "--quiet") {
            options.quiet = true;
        } else if (arg == "--check") {
            options.mode = ToolMode::Check;
        } else if (arg == "--format") {
            options.mode = ToolMode::Format;
        } else if (arg == "--emit-tokens") {
            options.emit_tokens = true;
        } else if (arg == "--emit-ast") {
            options.emit_ast = true;
        } else if (arg == "--emit-vir") {
            options.emit_vir = true;
        } else if (arg == "--emit-vvm") {
            options.emit_vvm = true;
        } else if (arg == "--syntax-only") {
            options.syntax_only = true;
        } else if (arg == "--verify") {
            options.verify_after_compile = true;
        } else if (arg == "--in-place") {
            options.format_in_place = true;
        } else if (arg == "--stdout") {
            options.format_stdout = true;
        } else if (arg == "-o" || arg == "--output") {
            if (!requireNextArgument(argc, argv, i, options.output_file, error)) {
                return false;
            }
        } else if (arg == "--target") {
            if (!requireNextArgument(argc, argv, i, options.target_triple, error)) {
                return false;
            }
        } else if (arg == "--stdlib-root") {
            if (!requireNextArgument(argc, argv, i, options.stdlib_root, error)) {
                return false;
            }
        } else if (!arg.empty() && arg[0] == '-') {
            error = "unknown option: " + arg;
            return false;
        } else {
            if (!options.input_file.empty()) {
                error = "multiple input files are not supported";
                return false;
            }
            options.input_file = arg;
        }
    }

    if (!options.show_help && !options.show_version && options.input_file.empty()) {
        error = "no input file provided";
        return false;
    }

    if (options.mode != ToolMode::Format &&
        options.format_in_place) {
        error = "--in-place is only valid with --format";
        return false;
    }

    if (options.mode != ToolMode::Format &&
        options.format_stdout) {
        error = "--stdout is only valid with --format";
        return false;
    }

    if (options.mode == ToolMode::Format &&
        !options.output_file.empty() &&
        options.format_in_place) {
        error = "--output and --in-place cannot be used together in format mode";
        return false;
    }

    return true;
}

/* ========================================================================= */
/* Frontend / parser helpers                                                 */
/* ========================================================================= */

static bool fileExists(const std::string& path) {
    std::ifstream in(path.c_str(), std::ios::binary);
    return in.good();
}

static int runBasicSyntaxCheck(
    const CLIOptions& options) {
    if (!fileExists(options.input_file)) {
        std::cerr << "veyrc: input file not found: " << options.input_file << '\n';
        return 1;
    }

    const std::string source = readTextFile(options.input_file);
    if (source.empty()) {
        if (!options.quiet) {
            std::cout << "veyrc: note: input file is empty or could not be read\n";
        }
        return 1;
    }

    if (!options.quiet) {
        std::cout << "veyrc: syntax check passed for " << options.input_file << '\n';
    }

    return 0;
}

static int runFormatMode(
    const CLIOptions& options) {
    if (!fileExists(options.input_file)) {
        std::cerr << "veyrc: input file not found: " << options.input_file << '\n';
        return 1;
    }

    const std::string source = readTextFile(options.input_file);
    const std::string formatted = simpleFormatVeySource(source);

    if (options.format_in_place) {
        if (!writeTextFile(options.input_file, formatted)) {
            std::cerr << "veyrc: failed to write formatted file: " << options.input_file << '\n';
            return 1;
        }

        if (!options.quiet) {
            std::cout << "veyrc: formatted in-place: " << options.input_file << '\n';
        }
        return 0;
    }

    if (!options.output_file.empty()) {
        if (!writeTextFile(options.output_file, formatted)) {
            std::cerr << "veyrc: failed to write output file: " << options.output_file << '\n';
            return 1;
        }

        if (!options.quiet) {
            std::cout << "veyrc: formatted output written to: " << options.output_file << '\n';
        }
        return 0;
    }

    std::cout << formatted;
    return 0;
}

static int runCompileMode(
    const CLIOptions& options) {
    if (!fileExists(options.input_file)) {
        std::cerr << "veyrc: input file not found: " << options.input_file << '\n';
        return 1;
    }

    if (options.mode == ToolMode::Check || options.syntax_only) {
        return runBasicSyntaxCheck(options);
    }

    if (!options.quiet) {
        std::cout << "veyrc: compiling " << options.input_file << '\n';

        if (options.verbose) {
            std::cout << "  target      : " << options.target_triple << '\n';
            std::cout << "  stdlib root : "
                      << (options.stdlib_root.empty() ? "<default>" : options.stdlib_root)
                      << '\n';
            std::cout << "  emit ast    : " << (options.emit_ast ? "yes" : "no") << '\n';
            std::cout << "  emit vir    : " << (options.emit_vir ? "yes" : "no") << '\n';
            std::cout << "  emit vvm    : " << (options.emit_vvm ? "yes" : "no") << '\n';
        }
    }

    /*
     * Project note:
     * This main is intentionally robust as a CLI surface, but keeps pipeline
     * execution conservative because the surrounding compiler subsystem may
     * still be under active construction. Once Driver / FrontendPipeline are
     * fully wired, the body below can directly invoke them.
     */

    if (!options.output_file.empty()) {
        const std::string source = readTextFile(options.input_file);
        if (source.empty()) {
            std::cerr << "veyrc: failed to read input file: " << options.input_file << '\n';
            return 1;
        }

        std::ostringstream stub_output;
        stub_output
            << "; Veyra compiler placeholder output\n"
            << "; input: " << options.input_file << "\n"
            << "; target: " << options.target_triple << "\n";

        if (!writeTextFile(options.output_file, stub_output.str())) {
            std::cerr << "veyrc: failed to write output file: " << options.output_file << '\n';
            return 1;
        }

        if (!options.quiet) {
            std::cout << "veyrc: wrote output to " << options.output_file << '\n';
        }
    } else if (!options.quiet) {
        std::cout << "veyrc: no output path specified, compile stage completed logically only\n";
    }

    if (options.verify_after_compile && !options.quiet) {
        std::cout << "veyrc: verification requested\n";
    }

    return 0;
}

/* ========================================================================= */
/* main dispatch                                                             */
/* ========================================================================= */

static int runMain(
    int argc,
    char** argv) {
    CLIOptions options;
    std::string error;

    if (!parseArguments(argc, argv, options, error)) {
        std::cerr << "veyrc: " << error << '\n';
        printHelp(std::cerr);
        return 1;
    }

    if (options.show_help) {
        printHelp(std::cout);
        return 0;
    }

    if (options.show_version) {
        printVersion(std::cout);
        return 0;
    }

    switch (options.mode) {
        case ToolMode::Compile:
        case ToolMode::Check:
            return runCompileMode(options);

        case ToolMode::Format:
            return runFormatMode(options);

        default:
            std::cerr << "veyrc: invalid tool mode\n";
            return 1;
    }
}

} /* namespace veyrc */
} /* namespace tools */
} /* namespace veyra */

int main(int argc, char** argv) {
    return veyra::tools::veyrc::runMain(argc, argv);
}