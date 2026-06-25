//===--- Version.cpp - Veyra Version Information --------------------------===//
//
// This source file is part of the SalesAutoMate(TM) Veyra project
//
// Copyright (C) 2025-2026 SalesAutoMate(TM) / Rajdeep Chatterjee
// Authors: Rakdeep Chatterjee, Rajdeep Chatterjee, ChatGPT
//
//===----------------------------------------------------------------------===//
//
// Implementation of version, vendor, ABI, and product identity queries for
// the Veyra compiler toolchain. This file centralizes stable textual and
// numeric version metadata so that the driver, frontend, diagnostics, runtime,
// documentation tools, and build system can report a consistent identity.
//
//===----------------------------------------------------------------------===//

#include "veyra/Basic/Version.h"

#include <sstream>

namespace veyra {
namespace basic {

namespace {
constexpr const char *kLanguageName = "Veyra";
constexpr const char *kCompilerName = "veyrc";
constexpr const char *kProjectName = "SalesAutoMate(TM) Veyra";
constexpr const char *kVendorName = "SalesAutoMate(TM)";
constexpr const char *kCopyrightText =
    "Copyright (C) 2025-2026 SalesAutoMate(TM) / Rajdeep Chatterjee";
constexpr const char *kDefaultTargetTriple = "unknown-unknown-unknown";
} // namespace

std::string toString(const Version &version) {
  std::ostringstream out;
  out << version.Major << '.' << version.Minor << '.' << version.Patch;
  return out.str();
}

Version VersionInfo::getLanguageVersion() noexcept {
  return Version(LanguageMajor, LanguageMinor, LanguagePatch);
}

Version VersionInfo::getCompilerVersion() noexcept {
  return Version(CompilerMajor, CompilerMinor, CompilerPatch);
}

const char *VersionInfo::getLanguageName() noexcept {
  return kLanguageName;
}

const char *VersionInfo::getCompilerName() noexcept {
  return kCompilerName;
}

const char *VersionInfo::getProjectName() noexcept {
  return kProjectName;
}

const char *VersionInfo::getVendorName() noexcept {
  return kVendorName;
}

const char *VersionInfo::getCopyright() noexcept {
  return kCopyrightText;
}

const char *VersionInfo::getDefaultTargetTriple() noexcept {
  return kDefaultTargetTriple;
}

std::string VersionInfo::getLanguageVersionString() {
  return toString(getLanguageVersion());
}

std::string VersionInfo::getCompilerVersionString() {
  return toString(getCompilerVersion());
}

std::string VersionInfo::getABIVersionString() {
  std::ostringstream out;
  out << ABIMajor << '.' << ABIMinor;
  return out.str();
}

std::string VersionInfo::getFullProductString() {
  std::ostringstream out;
  out << getProjectName()
      << " Language v" << getLanguageVersionString()
      << " / Compiler v" << getCompilerVersionString()
      << " / ABI v" << getABIVersionString();
  return out.str();
}

std::string VersionInfo::getFullCompilerBanner() {
  std::ostringstream out;
  out << getCompilerName() << " - "
      << getFullProductString()
      << " [" << getVendorName() << "]";
  return out.str();
}

} // namespace basic
} // namespace veyra