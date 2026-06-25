#ifndef VEYRA_DRIVER_TARGETINFO_H
#define VEYRA_DRIVER_TARGETINFO_H

/* Copyright (C) Rajdeep Chatterjee / SalesAutoMate(TM), 2025-2026 */

#include <cstddef>
#include <cstdint>
#include <string>

namespace veyra {
namespace driver {

/* ========================================================================= */
/* Target Architecture                                                       */
/* ========================================================================= */

enum class TargetArchitecture : std::uint8_t {
    Invalid = 0,
    VVM64,
    VVM32,
    X86_64,
    AArch64
};

/* ========================================================================= */
/* Target Operating System                                                   */
/* ========================================================================= */

enum class TargetOS : std::uint8_t {
    Unknown = 0,
    VeyraOS,
    Linux,
    Windows,
    MacOS
};

/* ========================================================================= */
/* Target ABI                                                                */
/* ========================================================================= */

enum class TargetABI : std::uint8_t {
    Invalid = 0,
    Portable64,
    SysV,
    Win64,
    AAPCS64
};

/* ========================================================================= */
/* Target Endianness                                                         */
/* ========================================================================= */

enum class TargetEndianness : std::uint8_t {
    Little = 0,
    Big
};

/* ========================================================================= */
/* Target Info                                                               */
/* ========================================================================= */

class TargetInfo {
public:
    TargetInfo() noexcept;
    explicit TargetInfo(std::string triple);

    /* --------------------------------------------------------------------- */
    /* Triple                                                                */
    /* --------------------------------------------------------------------- */

    const std::string& getTriple() const noexcept;
    void setTriple(const std::string& triple);
    void setTriple(std::string&& triple);

    /* --------------------------------------------------------------------- */
    /* Components                                                            */
    /* --------------------------------------------------------------------- */

    TargetArchitecture getArchitecture() const noexcept;
    void setArchitecture(TargetArchitecture arch) noexcept;

    TargetOS getOS() const noexcept;
    void setOS(TargetOS os) noexcept;

    TargetABI getABI() const noexcept;
    void setABI(TargetABI abi) noexcept;

    TargetEndianness getEndianness() const noexcept;
    void setEndianness(TargetEndianness endian) noexcept;

    /* --------------------------------------------------------------------- */
    /* Machine properties                                                    */
    /* --------------------------------------------------------------------- */

    std::uint32_t getPointerSize() const noexcept;
    void setPointerSize(std::uint32_t size) noexcept;

    std::uint32_t getPointerAlignment() const noexcept;
    void setPointerAlignment(std::uint32_t alignment) noexcept;

    bool isLittleEndian() const noexcept;
    bool is64Bit() const noexcept;

    /* --------------------------------------------------------------------- */
    /* Validation                                                            */
    /* --------------------------------------------------------------------- */

    bool isValid() const noexcept;

    /* --------------------------------------------------------------------- */
    /* Defaults                                                              */
    /* --------------------------------------------------------------------- */

    static TargetInfo makeDefaultVVM64() noexcept;
    static TargetInfo makeHostDefault();

private:
    std::string triple_;

    TargetArchitecture arch_;
    TargetOS os_;
    TargetABI abi_;
    TargetEndianness endian_;

    std::uint32_t pointer_size_;
    std::uint32_t pointer_alignment_;
};

/* ========================================================================= */
/* Helpers                                                                   */
/* ========================================================================= */

const char* toString(TargetArchitecture arch) noexcept;
const char* toString(TargetOS os) noexcept;
const char* toString(TargetABI abi) noexcept;
const char* toString(TargetEndianness endian) noexcept;

bool parseTargetTriple(const std::string& triple, TargetInfo& out_info);

} /* namespace driver */
} /* namespace veyra */

#endif /* VEYRA_DRIVER_TARGETINFO_H */