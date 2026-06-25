//===--- Platform.h - Host Platform and Toolchain Traits ------------------===//
//
// This header file is part of the SalesAutoMate(TM) Veyra project
//
// Copyright (C) 2025-2026 SalesAutoMate(TM) / Rajdeep Chatterjee
// Authors: Rajdeep Chatterjee, ChatGPT
//
//===----------------------------------------------------------------------===//
//
// Public host platform and toolchain trait declarations for the Veyra
// compiler toolchain. This subsystem provides stable platform classification,
// target naming, executable/object/library suffix queries, and basic host
// environment traits used by the driver, frontend, runtime, source manager,
// filesystem, and build pipeline.
//
//===----------------------------------------------------------------------===//

#ifndef VEYRA_BASIC_PLATFORM_H
#define VEYRA_BASIC_PLATFORM_H

#include <string>

namespace veyra {
namespace basic {

enum class HostOS : unsigned char {
  Unknown = 0,
  Windows,
  Linux,
  MacOS
};

enum class HostArch : unsigned char {
  Unknown = 0,
  X86,
  X86_64,
  ARM64
};

enum class BinaryFormat : unsigned char {
  Unknown = 0,
  COFF,
  ELF,
  MachO
};

class PlatformInfo final {
public:
  [[nodiscard]] static HostOS getHostOS() noexcept;
  [[nodiscard]] static HostArch getHostArch() noexcept;
  [[nodiscard]] static BinaryFormat getBinaryFormat() noexcept;

  [[nodiscard]] static const char *getHostOSName() noexcept;
  [[nodiscard]] static const char *getHostArchName() noexcept;
  [[nodiscard]] static const char *getBinaryFormatName() noexcept;

  [[nodiscard]] static bool isWindows() noexcept;
  [[nodiscard]] static bool isLinux() noexcept;
  [[nodiscard]] static bool isMacOS() noexcept;

  [[nodiscard]] static bool isX86() noexcept;
  [[nodiscard]] static bool isX86_64() noexcept;
  [[nodiscard]] static bool isARM64() noexcept;

  [[nodiscard]] static char getPathSeparator() noexcept;
  [[nodiscard]] static const char *getExecutableSuffix() noexcept;
  [[nodiscard]] static const char *getObjectFileSuffix() noexcept;
  [[nodiscard]] static const char *getAssemblyFileSuffix() noexcept;
  [[nodiscard]] static const char *getStaticLibraryPrefix() noexcept;
  [[nodiscard]] static const char *getStaticLibrarySuffix() noexcept;
  [[nodiscard]] static const char *getSharedLibraryPrefix() noexcept;
  [[nodiscard]] static const char *getSharedLibrarySuffix() noexcept;

  [[nodiscard]] static std::string getDefaultTargetTriple();
  [[nodiscard]] static std::string getHostSummary();
};

[[nodiscard]] const char *toString(HostOS os) noexcept;
[[nodiscard]] const char *toString(HostArch arch) noexcept;
[[nodiscard]] const char *toString(BinaryFormat format) noexcept;

} // namespace basic
} // namespace veyra

#endif // VEYRA_BASIC_PLATFORM_H