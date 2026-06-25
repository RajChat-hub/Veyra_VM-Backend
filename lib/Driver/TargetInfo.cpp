#include "veyra/Driver/TargetInfo.h"

/* Copyright (C) Rajdeep Chatterjee / SalesAutoMate(TM), 2025-2026 */

#include <algorithm>

namespace veyra {
namespace driver {

/* ========================================================================= */
/* TargetInfo                                                                */
/* ========================================================================= */

TargetInfo::TargetInfo() noexcept
    : triple_(),
      arch_(TargetArchitecture::Invalid),
      os_(TargetOS::Unknown),
      abi_(TargetABI::Invalid),
      endian_(TargetEndianness::Little),
      pointer_size_(0),
      pointer_alignment_(0) {}

TargetInfo::TargetInfo(std::string triple)
    : TargetInfo() {
    setTriple(std::move(triple));
}

/* ------------------------------------------------------------------------- */
/* Triple                                                                    */
/* ------------------------------------------------------------------------- */

const std::string& TargetInfo::getTriple() const noexcept {
    return triple_;
}

void TargetInfo::setTriple(const std::string& triple) {
    triple_ = triple;
    parseTargetTriple(triple_, *this);
}

void TargetInfo::setTriple(std::string&& triple) {
    triple_ = std::move(triple);
    parseTargetTriple(triple_, *this);
}

/* ------------------------------------------------------------------------- */
/* Components                                                                */
/* ------------------------------------------------------------------------- */

TargetArchitecture TargetInfo::getArchitecture() const noexcept {
    return arch_;
}

void TargetInfo::setArchitecture(TargetArchitecture arch) noexcept {
    arch_ = arch;
}

TargetOS TargetInfo::getOS() const noexcept {
    return os_;
}

void TargetInfo::setOS(TargetOS os) noexcept {
    os_ = os;
}

TargetABI TargetInfo::getABI() const noexcept {
    return abi_;
}

void TargetInfo::setABI(TargetABI abi) noexcept {
    abi_ = abi;
}

TargetEndianness TargetInfo::getEndianness() const noexcept {
    return endian_;
}

void TargetInfo::setEndianness(TargetEndianness endian) noexcept {
    endian_ = endian;
}

/* ------------------------------------------------------------------------- */
/* Machine properties                                                        */
/* ------------------------------------------------------------------------- */

std::uint32_t TargetInfo::getPointerSize() const noexcept {
    return pointer_size_;
}

void TargetInfo::setPointerSize(std::uint32_t size) noexcept {
    pointer_size_ = size;
}

std::uint32_t TargetInfo::getPointerAlignment() const noexcept {
    return pointer_alignment_;
}

void TargetInfo::setPointerAlignment(std::uint32_t alignment) noexcept {
    pointer_alignment_ = alignment;
}

bool TargetInfo::isLittleEndian() const noexcept {
    return endian_ == TargetEndianness::Little;
}

bool TargetInfo::is64Bit() const noexcept {
    return pointer_size_ == 8;
}

/* ------------------------------------------------------------------------- */
/* Validation                                                                */
/* ------------------------------------------------------------------------- */

bool TargetInfo::isValid() const noexcept {
    return arch_ != TargetArchitecture::Invalid &&
           abi_ != TargetABI::Invalid &&
           pointer_size_ != 0 &&
           pointer_alignment_ != 0;
}

/* ------------------------------------------------------------------------- */
/* Defaults                                                                  */
/* ------------------------------------------------------------------------- */

TargetInfo TargetInfo::makeDefaultVVM64() noexcept {
    TargetInfo info;
    info.triple_ = "vvm64-unknown-veyra";

    info.arch_ = TargetArchitecture::VVM64;
    info.os_ = TargetOS::VeyraOS;
    info.abi_ = TargetABI::Portable64;
    info.endian_ = TargetEndianness::Little;

    info.pointer_size_ = 8;
    info.pointer_alignment_ = 8;

    return info;
}

TargetInfo TargetInfo::makeHostDefault() {
#if defined(_WIN32)
    TargetInfo info("x86_64-pc-windows");
    info.setArchitecture(TargetArchitecture::X86_64);
    info.setOS(TargetOS::Windows);
    info.setABI(TargetABI::Win64);
#elif defined(__APPLE__)
    TargetInfo info("x86_64-apple-macos");
    info.setArchitecture(TargetArchitecture::X86_64);
    info.setOS(TargetOS::MacOS);
    info.setABI(TargetABI::SysV);
#elif defined(__linux__)
    TargetInfo info("x86_64-unknown-linux");
    info.setArchitecture(TargetArchitecture::X86_64);
    info.setOS(TargetOS::Linux);
    info.setABI(TargetABI::SysV);
#else
    TargetInfo info = makeDefaultVVM64();
#endif

    info.setEndianness(TargetEndianness::Little);
    info.setPointerSize(8);
    info.setPointerAlignment(8);

    return info;
}

/* ========================================================================= */
/* Helpers                                                                   */
/* ========================================================================= */

const char* toString(TargetArchitecture arch) noexcept {
    switch (arch) {
        case TargetArchitecture::Invalid: return "invalid";
        case TargetArchitecture::VVM64:   return "vvm64";
        case TargetArchitecture::VVM32:   return "vvm32";
        case TargetArchitecture::X86_64:  return "x86_64";
        case TargetArchitecture::AArch64: return "aarch64";
        default:                         return "unknown";
    }
}

const char* toString(TargetOS os) noexcept {
    switch (os) {
        case TargetOS::Unknown: return "unknown";
        case TargetOS::VeyraOS: return "veyra";
        case TargetOS::Linux:   return "linux";
        case TargetOS::Windows: return "windows";
        case TargetOS::MacOS:   return "macos";
        default:                return "unknown";
    }
}

const char* toString(TargetABI abi) noexcept {
    switch (abi) {
        case TargetABI::Invalid:    return "invalid";
        case TargetABI::Portable64: return "portable64";
        case TargetABI::SysV:       return "sysv";
        case TargetABI::Win64:      return "win64";
        case TargetABI::AAPCS64:    return "aapcs64";
        default:                    return "unknown";
    }
}

const char* toString(TargetEndianness endian) noexcept {
    switch (endian) {
        case TargetEndianness::Little: return "little";
        case TargetEndianness::Big:    return "big";
        default:                      return "unknown";
    }
}

/* ------------------------------------------------------------------------- */
/* Triple Parsing                                                            */
/* ------------------------------------------------------------------------- */

bool parseTargetTriple(const std::string& triple, TargetInfo& out_info) {
    std::string lower = triple;
    std::transform(lower.begin(), lower.end(), lower.begin(), ::tolower);

    if (lower.find("vvm64") != std::string::npos) {
        out_info.setArchitecture(TargetArchitecture::VVM64);
        out_info.setABI(TargetABI::Portable64);
    } else if (lower.find("vvm32") != std::string::npos) {
        out_info.setArchitecture(TargetArchitecture::VVM32);
        out_info.setABI(TargetABI::Portable64);
    } else if (lower.find("x86_64") != std::string::npos) {
        out_info.setArchitecture(TargetArchitecture::X86_64);
    } else if (lower.find("aarch64") != std::string::npos) {
        out_info.setArchitecture(TargetArchitecture::AArch64);
        out_info.setABI(TargetABI::AAPCS64);
    }

    if (lower.find("windows") != std::string::npos) {
        out_info.setOS(TargetOS::Windows);
        out_info.setABI(TargetABI::Win64);
    } else if (lower.find("linux") != std::string::npos) {
        out_info.setOS(TargetOS::Linux);
        out_info.setABI(TargetABI::SysV);
    } else if (lower.find("macos") != std::string::npos ||
               lower.find("darwin") != std::string::npos) {
        out_info.setOS(TargetOS::MacOS);
        out_info.setABI(TargetABI::SysV);
    } else if (lower.find("veyra") != std::string::npos) {
        out_info.setOS(TargetOS::VeyraOS);
    }

    out_info.setEndianness(TargetEndianness::Little);

    if (out_info.getArchitecture() == TargetArchitecture::VVM32) {
        out_info.setPointerSize(4);
        out_info.setPointerAlignment(4);
    } else {
        out_info.setPointerSize(8);
        out_info.setPointerAlignment(8);
    }

    return out_info.isValid();
}

} /* namespace driver */
} /* namespace veyra */