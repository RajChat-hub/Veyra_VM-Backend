//===--- VIR.h - Veyra Intermediate Representation Umbrella Header ---------===//
//
// This header file is part of the SalesAutoMate(TM) Veyra project
//
// Copyright (C) 2025-2026 SalesAutoMate(TM) / Rajdeep Chatterjee
// Authors: Rajdeep Chatterjee, ChatGPT
//
//===----------------------------------------------------------------------===//
//
// Public umbrella header for the Veyra Intermediate Representation subsystem.
// This header provides a single include point for the complete VIR layer,
// including modules, functions, basic blocks, instructions, types, values,
// builders, printers, verifiers, and lowering support.
//
//===----------------------------------------------------------------------===//

#ifndef VEYRA_VIR_VIR_H
#define VEYRA_VIR_VIR_H

#include "veyra/VIR/VIRModule.h"
#include "veyra/VIR/VIRFunction.h"
#include "veyra/VIR/VIRBlock.h"
#include "veyra/VIR/VIRInst.h"
#include "veyra/VIR/VIRType.h"
#include "veyra/VIR/VIRValue.h"
#include "veyra/VIR/VIRBuilder.h"
#include "veyra/VIR/VIRPrinter.h"
#include "veyra/VIR/VIRVerifier.h"
#include "veyra/VIR/LowerToVIR.h"

#endif // VEYRA_VIR_VIR_H