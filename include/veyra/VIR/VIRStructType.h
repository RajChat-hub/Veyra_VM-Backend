//===--- VIRStructType.h - Veyra Intermediate Representation Struct Type ---===//
//
// This header file is part of the SalesAutoMate(TM) Veyra project
//
// Copyright (C) 2025-2026 SalesAutoMate(TM) / Rajdeep Chatterjee
// Authors: Rajdeep Chatterjee, ChatGPT
//
//===----------------------------------------------------------------------===//
//
// Public VIR struct-type declarations for the Veyra compiler toolchain.
// This subsystem defines a stable aggregate type descriptor used by VIR for
// lowered user-defined struct layouts. It is backend-neutral, deterministic,
// and suitable for VIR -> VVM / LLVM lowering.
//
//===----------------------------------------------------------------------===//

#ifndef VEYRA_VIR_VIRSTRUCTTYPE_H
#define VEYRA_VIR_VIRSTRUCTTYPE_H

#include "veyra/Basic/StringRef.h"
#include "veyra/VIR/VIRType.h"

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace veyra {
namespace vir {

class VIRStructType final {
public:
using Field = VIRStructField;
using FieldList = std::vector<Field>;
using size_type = FieldList::size_type;

VIRStructType() noexcept = default;

explicit VIRStructType(basic::StringRef name)
: Name_(name.str()) {}

explicit VIRStructType(const std::string &name)
: Name_(name) {}

explicit VIRStructType(std::string &&name) noexcept
: Name_(std::move(name)) {}

VIRStructType(const VIRStructType &) = default;
VIRStructType &operator=(const VIRStructType &) = default;

VIRStructType(VIRStructType &&) noexcept = default;
VIRStructType &operator=(VIRStructType &&) noexcept = default;

~VIRStructType() = default;

[[nodiscard]] basic::StringRef getName() const noexcept {
return basic::StringRef(Name_);
}

[[nodiscard]] const std::string &getNameString() const noexcept {
return Name_;
}

void setName(basic::StringRef name) {
Name_ = name.str();
}

void setName(const std::string &name) {
Name_ = name;
}

void setName(std::string &&name) noexcept {
Name_ = std::move(name);
}

[[nodiscard]] bool hasName() const noexcept {
return !Name_.empty();
}

[[nodiscard]] const FieldList &getFields() const noexcept {
return Fields_;
}

[[nodiscard]] FieldList &getFields() noexcept {
return Fields_;
}

void addField(const Field &field) {
Fields_.push_back(field);
}

void addField(Field &&field) {
Fields_.push_back(std::move(field));
}

void addField(basic::StringRef name,
              const VIRType *type,
              std::size_t offset = 0,
              std::size_t index = 0,
              std::size_t alignment = 0) {
  (void)offset;
  (void)index;
  (void)alignment;
  Fields_.emplace_back(name, const_cast<VIRType *>(type));
}

[[nodiscard]] size_type getFieldCount() const noexcept {
return Fields_.size();
}

[[nodiscard]] bool hasFields() const noexcept {
return !Fields_.empty();
}

[[nodiscard]] bool empty() const noexcept {
return Fields_.empty();
}

[[nodiscard]] const Field *getField(size_type index) const noexcept {
if (index >= Fields_.size()) {
return nullptr;
}
return &Fields_[index];
}

[[nodiscard]] Field *getField(size_type index) noexcept {
if (index >= Fields_.size()) {
return nullptr;
}
return &Fields_[index];
}

[[nodiscard]] const Field *findField(basic::StringRef name) const noexcept {
for (const Field &field : Fields_) {
if (field.getName() == name) {
return &field;
}
}
return nullptr;
}

[[nodiscard]] Field *findField(basic::StringRef name) noexcept {
for (Field &field : Fields_) {
if (field.getName() == name) {
return &field;
}
}
return nullptr;
}

[[nodiscard]] bool hasFieldNamed(basic::StringRef name) const noexcept {
return findField(name) != nullptr;
}

void clearFields() noexcept {
Fields_.clear();
}

[[nodiscard]] std::size_t getSizeInBytes() const noexcept {
return SizeInBytes_;
}

void setSizeInBytes(std::size_t value) noexcept {
SizeInBytes_ = value;
}

[[nodiscard]] std::size_t getAlignment() const noexcept {
return Alignment_;
}

void setAlignment(std::size_t value) noexcept {
Alignment_ = value;
}

[[nodiscard]] bool isPacked() const noexcept {
return Packed_;
}

void setPacked(bool value) noexcept {
Packed_ = value;
}

[[nodiscard]] bool isOpaque() const noexcept {
return Opaque_;
}

void setOpaque(bool value) noexcept {
Opaque_ = value;
}

[[nodiscard]] bool isValid() const noexcept {
return !Name_.empty();
}

[[nodiscard]] std::string getDisplayName() const {
return Name_.empty() ? std::string("<anonymous-vir-struct>") : Name_;
}

private:
std::string Name_;
FieldList Fields_;
std::size_t SizeInBytes_ = 0;
std::size_t Alignment_ = 1;
bool Packed_ = false;
bool Opaque_ = false;
};

} // namespace vir
} // namespace veyra

#endif // VEYRA_VIR_VIRSTRUCTTYPE_H