/*
* Veyra(TM) Programming Language
* VIR Linkage
*
* Copyright (C) Rajdeep Chatterjee / SalesAutoMate(TM), 2025-2026
*/

#include "veyra/VIR/VIRLinkage.h"

namespace veyra {
namespace vir {

const char* toString(VIRLinkageKind kind) noexcept {
switch (kind) {
case VIRLinkageKind::Private:
return "private";
case VIRLinkageKind::Internal:
return "internal";
case VIRLinkageKind::External:
return "external";
case VIRLinkageKind::Exported:
return "exported";
case VIRLinkageKind::Import:
return "import";
default:
return "invalid";
}
}

} /* namespace vir */
} /* namespace veyra */