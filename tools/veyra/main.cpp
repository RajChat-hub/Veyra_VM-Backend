//===--- main.cpp - Veyra Unified Frontend Tool ----------------------------===//
//
// This file is part of the SalesAutoMate(TM) Veyra project
//
// Copyright (C) 2025-2026 SalesAutoMate(TM) / Rajdeep Chatterjee
// Authors: Rajdeep Chatterjee, ChatGPT
//
//===----------------------------------------------------------------------===//
//
// veyra:
//   Unified user-facing frontend for:
//     - compile / build delegation
//     - documentation generation workflows
//     - language server protocol workflows
//
// This file intentionally consolidates the old:
//   tools/veyra/main.cpp
//   tools/veyra-doc/main.cpp
//   tools/veyra-lsp/main.cpp
//
// into one stable executable.
//
// Example usage:
//   veyra build hello.vey
//   veyra run hello.vey
//   veyra doc generate stdlib/core/prelude.vey -o docs/prelude.md
//   veyra doc symbols hello.vey
//   veyra lsp
//   veyra lsp --stdio
//   veyra lsp --check-config
//   veyra version
//   veyra help
//
// Notes:
//   - This is the high-level umbrella CLI.
//   - Build-style commands are delegated to the unified veyrc tool contract.
//   - Doc and LSP flows are handled here directly.
//   - Real compiler/doc/lsp subsystem wiring can be attached later behind the
//     helper functions without changing the CLI surface.
//
//===----------------------------------------------------------------------===//

#include "veyra/Basic/StringRef.h"
#include "veyra/Driver/DriverOptions.h"

#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

namespace veyra {
namespace tools {
namespace {

static constexpr const char *kToolName = "veyra";
static constexpr const char *kDelegatedCompilerTool = "veyrc";
static constexpr const char *kToolVersion = "0.1.0";
static constexpr const char *kVendor = "SalesAutoMate(TM)";

enum class MainCommandKind {
  Invalid = 0,
  Help,
  Version,
  Build,
  Run,
  Parse,
  Sema,
  EmitVIR,
  EmitLLVM,
  EmitAssembly,
  EmitObject,
  Doc,
  LSP
};

enum class DocCommandKind {
  Invalid = 0,
  Generate,
  Symbols,
  Module,
  DumpAST
};

enum class LSPModeKind {
  Invalid = 0,
  Stdio,
  CheckConfig,
  PrintCapabilities
};

struct CLIState final {
  MainCommandKind MainCommand = MainCommandKind::Invalid;
  DocCommandKind DocCommand = DocCommandKind::Invalid;
  LSPModeKind LSPMode = LSPModeKind::Stdio;

  std::vector<std::string> Inputs;
  std::string OutputPath;
  std::string ModuleName;
  std::string TargetTriple;
  std::string WorkingDirectory;
  std::string SysRoot;

  std::vector<std::string> ImportSearchPaths;
  std::vector<std::string> IncludeSearchPaths;
  std::vector<std::string> LibrarySearchPaths;
  std::vector<std::string> LinkLibraries;

  bool ShowHelp = false;
  bool ShowVersion = false;
  bool Verbose = false;
  bool Color = true;
  bool DebugInfo = false;
  bool PIC = false;
  bool SyntaxOnly = false;
  bool Optimize = false;
  std::uint32_t OptimizationLevel = 0;

  bool DocIncludePrivate = false;
  bool DocEmitTOC = true;
  bool DocEmitSourceLocations = false;

  bool LSPUseStdio = true;
  bool LSPTrace = false;
};

[[nodiscard]] static std::string lowerCopy(std::string value) {
  std::transform(value.begin(), value.end(), value.begin(),
                 [](unsigned char ch) {
                   return static_cast<char>(std::tolower(ch));
                 });
  return value;
}

[[nodiscard]] static bool isOption(const std::string &arg) {
  return !arg.empty() && arg[0] == '-';
}

[[nodiscard]] static MainCommandKind parseMainCommand(const std::string &arg) {
  const std::string cmd = lowerCopy(arg);

  if (cmd == "help" || cmd == "--help" || cmd == "-h") {
    return MainCommandKind::Help;
  }
  if (cmd == "version" || cmd == "--version" || cmd == "-v") {
    return MainCommandKind::Version;
  }
  if (cmd == "build" || cmd == "compile") {
    return MainCommandKind::Build;
  }
  if (cmd == "run") {
    return MainCommandKind::Run;
  }
  if (cmd == "parse") {
    return MainCommandKind::Parse;
  }
  if (cmd == "sema") {
    return MainCommandKind::Sema;
  }
  if (cmd == "emit-vir" || cmd == "vir") {
    return MainCommandKind::EmitVIR;
  }
  if (cmd == "emit-llvm" || cmd == "llvm") {
    return MainCommandKind::EmitLLVM;
  }
  if (cmd == "emit-asm" || cmd == "asm") {
    return MainCommandKind::EmitAssembly;
  }
  if (cmd == "emit-obj" || cmd == "obj") {
    return MainCommandKind::EmitObject;
  }
  if (cmd == "doc") {
    return MainCommandKind::Doc;
  }
  if (cmd == "lsp") {
    return MainCommandKind::LSP;
  }

  return MainCommandKind::Invalid;
}

[[nodiscard]] static DocCommandKind parseDocCommand(const std::string &arg) {
  const std::string cmd = lowerCopy(arg);

  if (cmd == "generate" || cmd == "gen") {
    return DocCommandKind::Generate;
  }
  if (cmd == "symbols") {
    return DocCommandKind::Symbols;
  }
  if (cmd == "module") {
    return DocCommandKind::Module;
  }
  if (cmd == "dump-ast" || cmd == "ast") {
    return DocCommandKind::DumpAST;
  }

  return DocCommandKind::Invalid;
}

static void printBanner(std::ostream &os) {
  os << kToolName << " " << kToolVersion << " (" << kVendor << ")\n";
}

static void printUsage(std::ostream &os) {
  printBanner(os);
  os << "\n";
  os << "Usage:\n";
  os << "  veyra <command> [options] [inputs]\n";
  os << "\n";
  os << "Primary commands:\n";
  os << "  build              Build program (delegates to veyrc contract)\n";
  os << "  run                Run / interpret program\n";
  os << "  parse              Parse source\n";
  os << "  sema               Semantic analysis\n";
  os << "  emit-vir           Emit VIR\n";
  os << "  emit-llvm          Emit LLVM IR\n";
  os << "  emit-asm           Emit assembly\n";
  os << "  emit-obj           Emit object file\n";
  os << "  doc                Documentation workflows\n";
  os << "  lsp                Language server workflows\n";
  os << "  version            Print version\n";
  os << "  help               Print help\n";
  os << "\n";
  os << "Documentation subcommands:\n";
  os << "  veyra doc generate <inputs> [-o output]\n";
  os << "  veyra doc symbols <inputs>\n";
  os << "  veyra doc module <inputs>\n";
  os << "  veyra doc dump-ast <inputs>\n";
  os << "\n";
  os << "LSP modes:\n";
  os << "  veyra lsp\n";
  os << "  veyra lsp --stdio\n";
  os << "  veyra lsp --check-config\n";
  os << "  veyra lsp --print-capabilities\n";
  os << "\n";
  os << "Common options:\n";
  os << "  -o <path>               Output path\n";
  os << "  --module-name <name>    Explicit module name\n";
  os << "  --target <triple>       Target triple\n";
  os << "  --sysroot <path>        Sysroot\n";
  os << "  --working-dir <path>    Working directory\n";
  os << "  -I <path>               Import/include path\n";
  os << "  -L <path>               Library search path\n";
  os << "  -l <name>               Link library\n";
  os << "  -g                      Enable debug info\n";
  os << "  -fpic                   Enable PIC\n";
  os << "  -O0/-O1/-O2/-O3         Optimization level\n";
  os << "  --verbose               Verbose mode\n";
  os << "  --color / --no-color    Toggle color output\n";
  os << "\n";
  os << "Documentation options:\n";
  os << "  --include-private       Include private declarations\n";
  os << "  --no-toc                Disable table of contents\n";
  os << "  --show-locations        Emit source locations\n";
  os << "\n";
  os << "LSP options:\n";
  os << "  --trace                 Enable trace logging\n";
  os << "\n";
  os << "Examples:\n";
  os << "  veyra build app.vey -o app\n";
  os << "  veyra doc generate stdlib/core/prelude.vey -o prelude.md\n";
  os << "  veyra doc symbols hello.vey\n";
  os << "  veyra lsp --stdio\n";
}

static void printVersion(std::ostream &os) {
  printBanner(os);
  os << "Unified frontend + doc + LSP umbrella tool\n";
}

[[nodiscard]] static bool readTextFile(const std::string &path,
                                       std::string &outText,
                                       std::string &error) {
  std::ifstream in(path, std::ios::in | std::ios::binary);
  if (!in) {
    error = "unable to open file: " + path;
    return false;
  }

  std::ostringstream buffer;
  buffer << in.rdbuf();

  if (!in.good() && !in.eof()) {
    error = "failed while reading file: " + path;
    return false;
  }

  outText = buffer.str();
  return true;
}

[[nodiscard]] static bool writeTextFile(const std::string &path,
                                        const std::string &text,
                                        std::string &error) {
  std::ofstream out(path, std::ios::out | std::ios::binary | std::ios::trunc);
  if (!out) {
    error = "unable to open output file: " + path;
    return false;
  }

  out.write(text.data(), static_cast<std::streamsize>(text.size()));
  if (!out) {
    error = "failed while writing file: " + path;
    return false;
  }

  return true;
}

[[nodiscard]] static std::string join(const std::vector<std::string> &values,
                                      basic::StringRef separator) {
  std::ostringstream out;
  for (std::size_t index = 0; index < values.size(); ++index) {
    if (index != 0) {
      out << separator.str();
    }
    out << values[index];
  }
  return out.str();
}

[[nodiscard]] static std::string indentText(const std::string &text,
                                            const std::string &prefix) {
  std::istringstream in(text);
  std::ostringstream out;

  std::string line;
  bool first = true;
  while (std::getline(in, line)) {
    if (!first) {
      out << '\n';
    }
    first = false;
    out << prefix << line;
  }

  return out.str();
}

[[nodiscard]] static std::string makeMarkdownSafeTitle(std::string value) {
  if (value.empty()) {
    return "Untitled";
  }

  for (char &ch : value) {
    switch (ch) {
    case '#':
    case '*':
    case '`':
    case '[':
    case ']':
      ch = ' ';
      break;
    default:
      break;
    }
  }
  return value;
}

[[nodiscard]] static bool parseCLI(int argc,
                                   char **argv,
                                   CLIState &state,
                                   std::string &error) {
  if (argc <= 1) {
    state.MainCommand = MainCommandKind::Help;
    return true;
  }

  int index = 1;
  state.MainCommand = parseMainCommand(argv[index]);

  if (state.MainCommand == MainCommandKind::Invalid) {
    error = "unknown command: " + std::string(argv[index]);
    return false;
  }
  ++index;

  if (state.MainCommand == MainCommandKind::Doc) {
    if (index < argc && !isOption(argv[index])) {
      state.DocCommand = parseDocCommand(argv[index]);
      if (state.DocCommand != DocCommandKind::Invalid) {
        ++index;
      } else {
        error = "unknown doc subcommand: " + std::string(argv[index]);
        return false;
      }
    } else {
      state.DocCommand = DocCommandKind::Generate;
    }
  }

  auto requireValue = [&](const char *optionName) -> std::string {
    if (index + 1 >= argc) {
      error = std::string("missing value for option: ") + optionName;
      return std::string();
    }
    ++index;
    return std::string(argv[index]);
  };

  for (; index < argc; ++index) {
    const std::string arg = argv[index];

    if (arg == "-h" || arg == "--help") {
      state.ShowHelp = true;
      continue;
    }
    if (arg == "-v" || arg == "--version") {
      state.ShowVersion = true;
      continue;
    }
    if (arg == "--verbose") {
      state.Verbose = true;
      continue;
    }
    if (arg == "--color") {
      state.Color = true;
      continue;
    }
    if (arg == "--no-color") {
      state.Color = false;
      continue;
    }
    if (arg == "-g") {
      state.DebugInfo = true;
      continue;
    }
    if (arg == "-fpic") {
      state.PIC = true;
      continue;
    }
    if (arg == "--syntax-only") {
      state.SyntaxOnly = true;
      continue;
    }
    if (arg == "--include-private") {
      state.DocIncludePrivate = true;
      continue;
    }
    if (arg == "--no-toc") {
      state.DocEmitTOC = false;
      continue;
    }
    if (arg == "--show-locations") {
      state.DocEmitSourceLocations = true;
      continue;
    }
    if (arg == "--trace") {
      state.LSPTrace = true;
      continue;
    }
    if (arg == "--stdio") {
      state.LSPMode = LSPModeKind::Stdio;
      state.LSPUseStdio = true;
      continue;
    }
    if (arg == "--check-config") {
      state.LSPMode = LSPModeKind::CheckConfig;
      continue;
    }
    if (arg == "--print-capabilities") {
      state.LSPMode = LSPModeKind::PrintCapabilities;
      continue;
    }

    if (arg == "-O0" || arg == "-O1" || arg == "-O2" || arg == "-O3") {
      state.Optimize = true;
      state.OptimizationLevel =
          static_cast<std::uint32_t>(arg[2] - '0');
      continue;
    }

    if (arg == "-o") {
      state.OutputPath = requireValue("-o");
      if (!error.empty()) {
        return false;
      }
      continue;
    }
    if (arg == "--module-name") {
      state.ModuleName = requireValue("--module-name");
      if (!error.empty()) {
        return false;
      }
      continue;
    }
    if (arg == "--target") {
      state.TargetTriple = requireValue("--target");
      if (!error.empty()) {
        return false;
      }
      continue;
    }
    if (arg == "--sysroot") {
      state.SysRoot = requireValue("--sysroot");
      if (!error.empty()) {
        return false;
      }
      continue;
    }
    if (arg == "--working-dir") {
      state.WorkingDirectory = requireValue("--working-dir");
      if (!error.empty()) {
        return false;
      }
      continue;
    }
    if (arg == "-I") {
      const std::string path = requireValue("-I");
      if (!error.empty()) {
        return false;
      }
      state.ImportSearchPaths.push_back(path);
      state.IncludeSearchPaths.push_back(path);
      continue;
    }
    if (arg == "-L") {
      const std::string path = requireValue("-L");
      if (!error.empty()) {
        return false;
      }
      state.LibrarySearchPaths.push_back(path);
      continue;
    }
    if (arg == "-l") {
      const std::string lib = requireValue("-l");
      if (!error.empty()) {
        return false;
      }
      state.LinkLibraries.push_back(lib);
      continue;
    }

    if (!arg.empty() && arg[0] == '-') {
      error = "unknown option: " + arg;
      return false;
    }

    state.Inputs.push_back(arg);
  }

  if (state.ShowHelp) {
    state.MainCommand = MainCommandKind::Help;
  } else if (state.ShowVersion) {
    state.MainCommand = MainCommandKind::Version;
  }

  return true;
}

[[nodiscard]] static driver::DriverOptions
buildDriverOptions(const CLIState &state) {
  driver::DriverOptions options;

  switch (state.MainCommand) {
  case MainCommandKind::Build:
    options.setActionKind(driver::DriverActionKind::EmitExecutable);
    options.setRequestedOutputKind(driver::DriverOutputKind::Executable);
    break;
  case MainCommandKind::Run:
    options.setActionKind(driver::DriverActionKind::Interpret);
    options.setRequestedOutputKind(driver::DriverOutputKind::None);
    options.setInterpret(true);
    break;
  case MainCommandKind::Parse:
    options.setActionKind(driver::DriverActionKind::Parse);
    options.setRequestedOutputKind(driver::DriverOutputKind::None);
    break;
  case MainCommandKind::Sema:
    options.setActionKind(driver::DriverActionKind::Sema);
    options.setRequestedOutputKind(driver::DriverOutputKind::None);
    break;
  case MainCommandKind::EmitVIR:
    options.setActionKind(driver::DriverActionKind::EmitVIR);
    options.setRequestedOutputKind(driver::DriverOutputKind::VIR);
    options.setEmitVIR(true);
    break;
  case MainCommandKind::EmitLLVM:
    options.setActionKind(driver::DriverActionKind::EmitLLVM);
    options.setRequestedOutputKind(driver::DriverOutputKind::LLVMIR);
    options.setEmitLLVMIR(true);
    break;
  case MainCommandKind::EmitAssembly:
    options.setActionKind(driver::DriverActionKind::EmitAssembly);
    options.setRequestedOutputKind(driver::DriverOutputKind::Assembly);
    options.setEmitAssembly(true);
    break;
  case MainCommandKind::EmitObject:
    options.setActionKind(driver::DriverActionKind::EmitObject);
    options.setRequestedOutputKind(driver::DriverOutputKind::Object);
    options.setEmitObject(true);
    break;
  case MainCommandKind::Help:
    options.setActionKind(driver::DriverActionKind::PrintHelp);
    break;
  case MainCommandKind::Version:
    options.setActionKind(driver::DriverActionKind::PrintVersion);
    break;
  case MainCommandKind::Doc:
  case MainCommandKind::LSP:
  case MainCommandKind::Invalid:
  default:
    options.setActionKind(driver::DriverActionKind::Invalid);
    break;
  }

  for (const std::string &input : state.Inputs) {
    options.addInput(input, driver::DriverInputKind::Source);
  }

  if (!state.OutputPath.empty()) {
    options.setOutputPath(state.OutputPath);
  }
  if (!state.ModuleName.empty()) {
    options.setModuleName(state.ModuleName);
  }
  if (!state.TargetTriple.empty()) {
    options.setTargetTriple(state.TargetTriple);
  }
  if (!state.SysRoot.empty()) {
    options.setSysRoot(state.SysRoot);
  }
  if (!state.WorkingDirectory.empty()) {
    options.setWorkingDirectory(state.WorkingDirectory);
  }

  for (const std::string &path : state.ImportSearchPaths) {
    options.addImportSearchPath(path);
  }
  for (const std::string &path : state.IncludeSearchPaths) {
    options.addIncludeSearchPath(path);
  }
  for (const std::string &path : state.LibrarySearchPaths) {
    options.addLibrarySearchPath(path);
  }
  for (const std::string &lib : state.LinkLibraries) {
    options.addLinkLibrary(lib);
  }

  options.setOptimizationEnabled(state.Optimize);
  options.setOptimizationLevel(state.OptimizationLevel);
  options.setDebugInfoEnabled(state.DebugInfo);
  options.setPositionIndependentCodeEnabled(state.PIC);
  options.setSyntaxOnly(state.SyntaxOnly);
  options.setPrintDiagnostics(true);
  options.setShowColors(state.Color);
  options.setVerbose(state.Verbose);

  return options;
}

static int runDelegatedCompilerCommand(const CLIState &state) {
  if (state.Inputs.empty()) {
    std::cerr << kToolName << ": no input files provided\n";
    return 1;
  }

  const driver::DriverOptions options = buildDriverOptions(state);

  if (state.Verbose) {
    std::cout << "[veyra] compiler delegation target : "
              << kDelegatedCompilerTool << "\n";
    std::cout << "[veyra] command                    : ";
    switch (state.MainCommand) {
    case MainCommandKind::Build:
      std::cout << "build";
      break;
    case MainCommandKind::Run:
      std::cout << "run";
      break;
    case MainCommandKind::Parse:
      std::cout << "parse";
      break;
    case MainCommandKind::Sema:
      std::cout << "sema";
      break;
    case MainCommandKind::EmitVIR:
      std::cout << "emit-vir";
      break;
    case MainCommandKind::EmitLLVM:
      std::cout << "emit-llvm";
      break;
    case MainCommandKind::EmitAssembly:
      std::cout << "emit-asm";
      break;
    case MainCommandKind::EmitObject:
      std::cout << "emit-obj";
      break;
    default:
      std::cout << "unknown";
      break;
    }
    std::cout << "\n";
    std::cout << "[veyra] input count                 : "
              << options.getInputCount() << "\n";
    std::cout << "[veyra] output                      : "
              << (options.hasOutputPath() ? options.getOutputPath().str()
                                          : "<default>")
              << "\n";
  }

  // Integration point:
  // This umbrella tool delegates conceptually to veyrc.
  // For now we keep the CLI contract stable and emit a clear planned action.
  switch (state.MainCommand) {
  case MainCommandKind::Build:
    std::cout << "veyra: delegated build planned through veyrc for "
              << state.Inputs.front() << "\n";
    break;
  case MainCommandKind::Run:
    std::cout << "veyra: delegated run planned through veyrc for "
              << state.Inputs.front() << "\n";
    break;
  case MainCommandKind::Parse:
    std::cout << "veyra: delegated parse planned through veyrc for "
              << state.Inputs.front() << "\n";
    break;
  case MainCommandKind::Sema:
    std::cout << "veyra: delegated semantic analysis planned through veyrc for "
              << state.Inputs.front() << "\n";
    break;
  case MainCommandKind::EmitVIR:
    std::cout << "veyra: delegated VIR emission planned through veyrc for "
              << state.Inputs.front() << "\n";
    break;
  case MainCommandKind::EmitLLVM:
    std::cout << "veyra: delegated LLVM IR emission planned through veyrc for "
              << state.Inputs.front() << "\n";
    break;
  case MainCommandKind::EmitAssembly:
    std::cout << "veyra: delegated assembly emission planned through veyrc for "
              << state.Inputs.front() << "\n";
    break;
  case MainCommandKind::EmitObject:
    std::cout << "veyra: delegated object emission planned through veyrc for "
              << state.Inputs.front() << "\n";
    break;
  default:
    break;
  }

  return 0;
}

[[nodiscard]] static std::string buildGeneratedDoc(const CLIState &state,
                                                   const std::string &path,
                                                   const std::string &source) {
  std::ostringstream out;

  out << "# " << makeMarkdownSafeTitle(path) << "\n\n";

  if (state.DocEmitTOC) {
    out << "## Contents\n\n";
    out << "- Source summary\n";
    out << "- Exports overview\n";
    out << "- Raw source excerpt\n\n";
  }

  out << "## Source summary\n\n";
  out << "- File: `" << path << "`\n";
  out << "- Bytes: `" << source.size() << "`\n";
  if (!state.ModuleName.empty()) {
    out << "- Module override: `" << state.ModuleName << "`\n";
  }
  if (!state.TargetTriple.empty()) {
    out << "- Target: `" << state.TargetTriple << "`\n";
  }
  out << "\n";

  out << "## Exports overview\n\n";
  out << "This placeholder document was generated by the merged `veyra doc`\n";
  out << "pipeline. Real AST-driven symbol extraction can be wired here later.\n\n";

  out << "## Raw source excerpt\n\n";
  out << "```vey\n";
  out << source;
  if (source.empty() || source.back() != '\n') {
    out << '\n';
  }
  out << "```\n";

  return out.str();
}

static int runDocGenerate(const CLIState &state) {
  if (state.Inputs.empty()) {
    std::cerr << kToolName << ": doc generate requires at least one input file\n";
    return 1;
  }

  if (!state.OutputPath.empty() && state.Inputs.size() > 1) {
    std::cerr << kToolName
              << ": doc generate with -o currently expects exactly one input\n";
    return 1;
  }

  for (const std::string &path : state.Inputs) {
    std::string source;
    std::string error;
    if (!readTextFile(path, source, error)) {
      std::cerr << kToolName << ": " << error << "\n";
      return 1;
    }

    const std::string generated = buildGeneratedDoc(state, path, source);

    if (!state.OutputPath.empty()) {
      if (!writeTextFile(state.OutputPath, generated, error)) {
        std::cerr << kToolName << ": " << error << "\n";
        return 1;
      }
      std::cout << "generated documentation: " << state.OutputPath << "\n";
    } else {
      std::cout << generated;
      if (generated.empty() || generated.back() != '\n') {
        std::cout << '\n';
      }
    }
  }

  return 0;
}

static int runDocSymbols(const CLIState &state) {
  if (state.Inputs.empty()) {
    std::cerr << kToolName << ": doc symbols requires at least one input file\n";
    return 1;
  }

  for (const std::string &path : state.Inputs) {
    std::string source;
    std::string error;
    if (!readTextFile(path, source, error)) {
      std::cerr << kToolName << ": " << error << "\n";
      return 1;
    }

    std::cout << "== symbols for: " << path << " ==\n";
    std::cout << "planned symbol extraction pipeline\n";
    if (state.DocIncludePrivate) {
      std::cout << "including private declarations\n";
    }
    if (state.DocEmitSourceLocations) {
      std::cout << "source location emission enabled\n";
    }
    std::cout << "\n";
  }

  return 0;
}

static int runDocModule(const CLIState &state) {
  if (state.Inputs.empty()) {
    std::cerr << kToolName << ": doc module requires at least one input file\n";
    return 1;
  }

  for (const std::string &path : state.Inputs) {
    std::cout << "== module documentation plan for: " << path << " ==\n";
    std::cout << "module summary generation planned\n\n";
  }

  return 0;
}

static int runDocDumpAST(const CLIState &state) {
  if (state.Inputs.empty()) {
    std::cerr << kToolName << ": doc dump-ast requires at least one input file\n";
    return 1;
  }

  for (const std::string &path : state.Inputs) {
    std::cout << "== AST dump plan for: " << path << " ==\n";
    std::cout << "ASTPrinter integration point reserved here\n\n";
  }

  return 0;
}

static int runDocCommand(const CLIState &state) {
  switch (state.DocCommand) {
  case DocCommandKind::Generate:
    return runDocGenerate(state);
  case DocCommandKind::Symbols:
    return runDocSymbols(state);
  case DocCommandKind::Module:
    return runDocModule(state);
  case DocCommandKind::DumpAST:
    return runDocDumpAST(state);
  case DocCommandKind::Invalid:
  default:
    std::cerr << kToolName << ": invalid doc subcommand\n";
    return 1;
  }
}

static int runLSPCommand(const CLIState &state) {
  switch (state.LSPMode) {
  case LSPModeKind::Stdio:
    if (state.Verbose || state.LSPTrace) {
      std::cout << "[veyra-lsp] transport: stdio\n";
      std::cout << "[veyra-lsp] trace    : "
                << (state.LSPTrace ? "enabled" : "disabled") << "\n";
    }
    std::cout << "veyra: LSP stdio server bootstrap planned\n";
    return 0;

  case LSPModeKind::CheckConfig:
    std::cout << "veyra: LSP configuration check passed (stub)\n";
    return 0;

  case LSPModeKind::PrintCapabilities:
    std::cout << "{\n";
    std::cout << "  \"textDocumentSync\": 2,\n";
    std::cout << "  \"documentFormattingProvider\": true,\n";
    std::cout << "  \"definitionProvider\": true,\n";
    std::cout << "  \"hoverProvider\": true,\n";
    std::cout << "  \"referencesProvider\": true,\n";
    std::cout << "  \"documentSymbolProvider\": true\n";
    std::cout << "}\n";
    return 0;

  case LSPModeKind::Invalid:
  default:
    std::cerr << kToolName << ": invalid LSP mode\n";
    return 1;
  }
}

} // namespace
} // namespace tools
} // namespace veyra

int main(int argc, char **argv) {
  using namespace veyra::tools;

  CLIState state;
  std::string error;

  if (!parseCLI(argc, argv, state, error)) {
    std::cerr << "veyra: " << error << "\n\n";
    printUsage(std::cerr);
    return 1;
  }

  switch (state.MainCommand) {
  case MainCommandKind::Help:
    printUsage(std::cout);
    return 0;

  case MainCommandKind::Version:
    printVersion(std::cout);
    return 0;

  case MainCommandKind::Build:
  case MainCommandKind::Run:
  case MainCommandKind::Parse:
  case MainCommandKind::Sema:
  case MainCommandKind::EmitVIR:
  case MainCommandKind::EmitLLVM:
  case MainCommandKind::EmitAssembly:
  case MainCommandKind::EmitObject:
    return runDelegatedCompilerCommand(state);

  case MainCommandKind::Doc:
    return runDocCommand(state);

  case MainCommandKind::LSP:
    return runLSPCommand(state);

  case MainCommandKind::Invalid:
  default:
    std::cerr << "veyra: invalid command\n";
    return 1;
  }
}