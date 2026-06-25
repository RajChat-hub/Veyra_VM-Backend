#ifndef VEYRA_VIR_VIRLINKAGE_H
#define VEYRA_VIR_VIRLINKAGE_H

/*
* Veyra(TM) Programming Language
* VIR Linkage
*
* Copyright (C) Rajdeep Chatterjee / SalesAutoMate(TM), 2025-2026
*/

#include <cstdint>

namespace veyra {
namespace vir {

enum class VIRLinkageKind : std::uint8_t {
Invalid = 0,
Private,
Internal,
External,
Exported,
Import
};

constexpr bool isValidVIRLinkageKind(VIRLinkageKind kind) noexcept {
switch (kind) {
case VIRLinkageKind::Private:
case VIRLinkageKind::Internal:
case VIRLinkageKind::External:
case VIRLinkageKind::Exported:
case VIRLinkageKind::Import:
return true;
default:
return false;
}
}

const char* toString(VIRLinkageKind kind) noexcept;

} /* namespace vir */
} /* namespace veyra */

#endif /* VEYRA_VIR_VIRLINKAGE_H */