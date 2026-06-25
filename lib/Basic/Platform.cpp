//===--- Platform.cpp - Host Platform and Toolchain Traits ----------------===//
//
// This source file is part of the SalesAutoMate(TM) Veyra project
//
// Copyright (C) 2025-2026 SalesAutoMate(TM) / Rajdeep Chatterjee
// Authors: Rajdeep Chatterjee, ChatGPT
//
//===----------------------------------------------------------------------===//
//
// Implementation of host platform and toolchain trait support for the Veyra
// compiler toolchain. This file provides stable host OS, host architecture,
// binary format, path, file suffix, and default target naming logic used by
// the driver, frontend, runtime, source management, and build integration.
//
//===----------------------------------------------------------------------===//

#include "veyra/Basic/Platform.h"

#include <sstream>

namespace veyra {
namespace basic {

HostOS PlatformInfo::getHostOS() noexcept {
#if defined(_WIN32)
  return HostOS::Windows;
#elif defined(__APPLE__) && defined(__MACH__)
  return HostOS::MacOS;
#elif defined(__linux__)
  return HostOS::Linux;
#else
  return HostOS::Unknown;
#endif
}

HostArch PlatformInfo::getHostArch() noexcept {
#if defined(_M_X64) || defined(__x86_64__)
  return HostArch::X86_64;
#elif defined(_M_IX86) || defined(__i386__)
  return HostArch::X86;
#elif defined(_M_ARM64) || defined(__aarch64__)
  return HostArch::ARM64;
#else
  return HostArch::Unknown;
#endif
}

BinaryFormat PlatformInfo::getBinaryFormat() noexcept {
#if defined(_WIN32)
  return BinaryFormat::COFF;
#elif defined(__APPLE__) && defined(__MACH__)
  return BinaryFormat::MachO;
#elif defined(__linux__)
  return BinaryFormat::ELF;
#else
  return BinaryFormat::Unknown;
#endif
}

const char *PlatformInfo::getHostOSName() noexcept {
  return toString(getHostOS());
}

const char *PlatformInfo::getHostArchName() noexcept {
  return toString(getHostArch());
}

const char *PlatformInfo::getBinaryFormatName() noexcept {
  return toString(getBinaryFormat());
}

bool PlatformInfo::isWindows() noexcept {
  return getHostOS() == HostOS::Windows;
}

bool PlatformInfo::isLinux() noexcept {
  return getHostOS() == HostOS::Linux;
}

bool PlatformInfo::isMacOS() noexcept {
  return getHostOS() == HostOS::MacOS;
}

bool PlatformInfo::isX86() noexcept {
  return getHostArch() == HostArch::X86;
}

bool PlatformInfo::isX86_64() noexcept {
  return getHostArch() == HostArch::X86_64;
}

bool PlatformInfo::isARM64() noexcept {
  return getHostArch() == HostArch::ARM64;
}

char PlatformInfo::getPathSeparator() noexcept {
#if defined(_WIN32)
  return '\\';
#else
  return '/';
#endif
}

const char *PlatformInfo::getExecutableSuffix() noexcept {
#if defined(_WIN32)
  return ".exe";
#else
  return "";
#endif
}

const char *PlatformInfo::getObjectFileSuffix() noexcept {
#if defined(_WIN32)
  return ".obj";
#else
  return ".o";
#endif
}

const char *PlatformInfo::getAssemblyFileSuffix() noexcept {
#if defined(_WIN32)
  return ".asm";
#else
  return ".s";
#endif
}

const char *PlatformInfo::getStaticLibraryPrefix() noexcept {
#if defined(_WIN32)
  return "";
#else
  return "lib";
#endif
}

const char *PlatformInfo::getStaticLibrarySuffix() noexcept {
#if defined(_WIN32)
  return ".lib";
#else
  return ".a";
#endif
}

const char *PlatformInfo::getSharedLibraryPrefix() noexcept {
#if defined(_WIN32)
  return "";
#else
  return "lib";
#endif
}

const char *PlatformInfo::getSharedLibrarySuffix() noexcept {
#if defined(_WIN32)
  return ".dll";
#elif defined(__APPLE__) && defined(__MACH__)
  return ".dylib";
#else
  return ".so";
#endif
}

std::string PlatformInfo::getDefaultTargetTriple() {
  std::ostringstream out;
  out << getHostArchName() << '-';

  switch (getHostOS()) {
  case HostOS::Windows:
    out << "pc-windows-msvc";
    break;
  case HostOS::Linux:
    out << "unknown-linux-gnu";
    break;
  case HostOS::MacOS:
    out << "apple-darwin";
    break;
  case HostOS::Unknown:
    out << "unknown-unknown-unknown";
    break;
  }

  return out.str();
}

std::string PlatformInfo::getHostSummary() {
  std::ostringstream out;
  out << "os=" << getHostOSName()
      << ", arch=" << getHostArchName()
      << ", format=" << getBinaryFormatName()
      << ", target=" << getDefaultTargetTriple();
  return out.str();
}

const char *toString(HostOS os) noexcept {
  switch (os) {
  case HostOS::Unknown:
    return "unknown";
  case HostOS::Windows:
    return "windows";
  case HostOS::Linux:
    return "linux";
  case HostOS::MacOS:
    return "macos";
  }
  return "unknown";
}

const char *toString(HostArch arch) noexcept {
  switch (arch) {
  case HostArch::Unknown:
    return "unknown";
  case HostArch::X86:
    return "x86";
  case HostArch::X86_64:
    return "x86_64";
  case HostArch::ARM64:
    return "arm64";
  }
  return "unknown";
}

const char *toString(BinaryFormat format) noexcept {
  switch (format) {
  case BinaryFormat::Unknown:
    return "unknown";
  case BinaryFormat::COFF:
    return "coff";
  case BinaryFormat::ELF:
    return "elf";
  case BinaryFormat::MachO:
    return "macho";
  }
  return "unknown";
}

} // namespace basic
} // namespace veyra