//===--- Version.h - Veyra Version Information ----------------------------===//
//
// This header file is part of the SalesAutoMate(TM) Veyra project
//
// Copyright (C) 2025-2026 SalesAutoMate(TM) / Rajdeep Chatterjee
// Authors: Rakdeep Chatterjee, Rajdeep Chatterjee, ChatGPT
//
//===----------------------------------------------------------------------===//
//
// Public version and product identity declarations for the Veyra compiler
// toolchain. This file provides a stable, low-level contract for querying
// language version, vendor identity, ABI version, and product strings across
// the Veyra frontend, VIR, LLVM bridge, runtime, tools, and diagnostics.
//
//===----------------------------------------------------------------------===//

#ifndef VEYRA_BASIC_VERSION_H
#define VEYRA_BASIC_VERSION_H

#include <cstdint>
#include <string>

namespace veyra {
namespace basic {

struct Version final {
  std::uint32_t Major;
  std::uint32_t Minor;
  std::uint32_t Patch;

  constexpr Version(std::uint32_t major = 0,
                    std::uint32_t minor = 0,
                    std::uint32_t patch = 0) noexcept
      : Major(major), Minor(minor), Patch(patch) {}

  [[nodiscard]] constexpr bool isZero() const noexcept {
    return Major == 0 && Minor == 0 && Patch == 0;
  }

  [[nodiscard]] constexpr bool operator==(const Version &other) const noexcept {
    return Major == other.Major &&
           Minor == other.Minor &&
           Patch == other.Patch;
  }

  [[nodiscard]] constexpr bool operator!=(const Version &other) const noexcept {
    return !(*this == other);
  }

  [[nodiscard]] constexpr bool operator<(const Version &other) const noexcept {
    return (Major < other.Major) ||
           (Major == other.Major && Minor < other.Minor) ||
           (Major == other.Major && Minor == other.Minor && Patch < other.Patch);
  }

  [[nodiscard]] constexpr bool operator>(const Version &other) const noexcept {
    return other < *this;
  }

  [[nodiscard]] constexpr bool operator<=(const Version &other) const noexcept {
    return !(*this > other);
  }

  [[nodiscard]] constexpr bool operator>=(const Version &other) const noexcept {
    return !(*this < other);
  }
};

class VersionInfo final {
public:
  static constexpr std::uint32_t LanguageMajor = 0;
  static constexpr std::uint32_t LanguageMinor = 1;
  static constexpr std::uint32_t LanguagePatch = 0;

  static constexpr std::uint32_t CompilerMajor = 0;
  static constexpr std::uint32_t CompilerMinor = 1;
  static constexpr std::uint32_t CompilerPatch = 0;

  static constexpr std::uint32_t ABIMajor = 0;
  static constexpr std::uint32_t ABIMinor = 1;

  [[nodiscard]] static Version getLanguageVersion() noexcept;
  [[nodiscard]] static Version getCompilerVersion() noexcept;

  [[nodiscard]] static const char *getLanguageName() noexcept;
  [[nodiscard]] static const char *getCompilerName() noexcept;
  [[nodiscard]] static const char *getProjectName() noexcept;
  [[nodiscard]] static const char *getVendorName() noexcept;
  [[nodiscard]] static const char *getCopyright() noexcept;
  [[nodiscard]] static const char *getDefaultTargetTriple() noexcept;

  [[nodiscard]] static std::string getLanguageVersionString();
  [[nodiscard]] static std::string getCompilerVersionString();
  [[nodiscard]] static std::string getABIVersionString();
  [[nodiscard]] static std::string getFullProductString();
  [[nodiscard]] static std::string getFullCompilerBanner();
};

[[nodiscard]] std::string toString(const Version &version);

} // namespace basic
} // namespace veyra

#endif // VEYRA_BASIC_VERSION_H