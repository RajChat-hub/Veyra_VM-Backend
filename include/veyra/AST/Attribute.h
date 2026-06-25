//===--- Attribute.h - Veyra AST Attribute Model --------------------------===//
//
// This header file is part of the SalesAutoMate(TM) Veyra project
//
// Copyright (C) 2025-2026 SalesAutoMate(TM) / Rajdeep Chatterjee
// Authors: Rajdeep Chatterjee, ChatGPT
//
//===----------------------------------------------------------------------===//
//
// Public AST attribute declarations for the Veyra compiler toolchain. This
// subsystem defines a stable attribute model for declarations and other future
// attachable AST entities. Although user-defined attribute syntax is deferred
// in Veyra v0.1, the internal representation is established now so parsing,
// semantic analysis, diagnostics, code generation, and future language growth
// can rely on a consistent attribute abstraction.
//
//===----------------------------------------------------------------------===//

#ifndef VEYRA_AST_ATTRIBUTE_H
#define VEYRA_AST_ATTRIBUTE_H

#include "veyra/Basic/SourceLocation.h"
#include "veyra/Basic/StringRef.h"

#include <cstdint>
#include <string>
#include <vector>

namespace veyra {
namespace ast {

//===----------------------------------------------------------------------===//
// Attribute kinds
//===----------------------------------------------------------------------===//

enum class AttributeKind : std::uint16_t {
  Invalid = 0,

  // General code generation / ABI related
  Extern,
  Inline,
  NoInline,
  Export,
  Import,

  // Diagnostics / semantic intent
  Deprecated,
  Unused,
  MaybeUnused,

  // Runtime / control intent
  NoReturn,

  // Placeholder for unknown-but-preserved future attributes
  Custom
};

[[nodiscard]] const char *toString(AttributeKind kind) noexcept;

//===----------------------------------------------------------------------===//
// Attribute argument
//===----------------------------------------------------------------------===//

class AttributeArgument final {
public:
  AttributeArgument() = default;

  explicit AttributeArgument(basic::StringRef text)
      : Text_(text.str()) {}

  [[nodiscard]] basic::StringRef getText() const noexcept {
    return basic::StringRef(Text_);
  }

  void setText(basic::StringRef text) {
    Text_ = text.str();
  }

  [[nodiscard]] bool empty() const noexcept {
    return Text_.empty();
  }

private:
  std::string Text_;
};

//===----------------------------------------------------------------------===//
// Attribute
//===----------------------------------------------------------------------===//

class Attribute final {
public:
  Attribute() = default;

  Attribute(AttributeKind kind,
            basic::SourceRange range) noexcept
      : Kind_(kind), Range_(range) {}

  Attribute(AttributeKind kind,
            basic::SourceRange range,
            basic::StringRef spelling)
      : Kind_(kind),
        Range_(range),
        Spelling_(spelling.str()) {}

  [[nodiscard]] AttributeKind getKind() const noexcept {
    return Kind_;
  }

  void setKind(AttributeKind kind) noexcept {
    Kind_ = kind;
  }

  [[nodiscard]] const basic::SourceRange &getSourceRange() const noexcept {
    return Range_;
  }

  void setSourceRange(basic::SourceRange range) noexcept {
    Range_ = range;
  }

  [[nodiscard]] basic::SourceLocation getBeginLoc() const noexcept {
    return Range_.getBegin();
  }

  [[nodiscard]] basic::SourceLocation getEndLoc() const noexcept {
    return Range_.getEnd();
  }

  [[nodiscard]] basic::StringRef getSpelling() const noexcept {
    return basic::StringRef(Spelling_);
  }

  void setSpelling(basic::StringRef spelling) {
    Spelling_ = spelling.str();
  }

  [[nodiscard]] bool hasSpelling() const noexcept {
    return !Spelling_.empty();
  }

  [[nodiscard]] const std::vector<AttributeArgument> &getArguments() const noexcept {
    return Arguments_;
  }

  [[nodiscard]] std::vector<AttributeArgument> &getArguments() noexcept {
    return Arguments_;
  }

  void addArgument(const AttributeArgument &argument) {
    Arguments_.push_back(argument);
  }

  void addArgument(AttributeArgument &&argument) {
    Arguments_.push_back(std::move(argument));
  }

  [[nodiscard]] std::size_t getArgumentCount() const noexcept {
    return Arguments_.size();
  }

  [[nodiscard]] bool hasArguments() const noexcept {
    return !Arguments_.empty();
  }

  [[nodiscard]] bool isValid() const noexcept {
    return Kind_ != AttributeKind::Invalid;
  }

  [[nodiscard]] bool isCustom() const noexcept {
    return Kind_ == AttributeKind::Custom;
  }

private:
  AttributeKind Kind_ = AttributeKind::Invalid;
  basic::SourceRange Range_;
  std::string Spelling_;
  std::vector<AttributeArgument> Arguments_;
};

//===----------------------------------------------------------------------===//
// Attribute list
//===----------------------------------------------------------------------===//

class AttributeList final {
public:
  AttributeList() = default;

  [[nodiscard]] const std::vector<Attribute> &getAttributes() const noexcept {
    return Attributes_;
  }

  [[nodiscard]] std::vector<Attribute> &getAttributes() noexcept {
    return Attributes_;
  }

  void add(const Attribute &attribute) {
    Attributes_.push_back(attribute);
  }

  void add(Attribute &&attribute) {
    Attributes_.push_back(std::move(attribute));
  }

  void clear() noexcept {
    Attributes_.clear();
  }

  [[nodiscard]] std::size_t size() const noexcept {
    return Attributes_.size();
  }

  [[nodiscard]] bool empty() const noexcept {
    return Attributes_.empty();
  }

  [[nodiscard]] bool has(AttributeKind kind) const noexcept {
    for (const auto &attribute : Attributes_) {
      if (attribute.getKind() == kind) {
        return true;
      }
    }
    return false;
  }

  [[nodiscard]] const Attribute *find(AttributeKind kind) const noexcept {
    for (const auto &attribute : Attributes_) {
      if (attribute.getKind() == kind) {
        return &attribute;
      }
    }
    return nullptr;
  }

  [[nodiscard]] Attribute *find(AttributeKind kind) noexcept {
    for (auto &attribute : Attributes_) {
      if (attribute.getKind() == kind) {
        return &attribute;
      }
    }
    return nullptr;
  }

private:
  std::vector<Attribute> Attributes_;
};

//===----------------------------------------------------------------------===//
// Classification helpers
//===----------------------------------------------------------------------===//

[[nodiscard]] AttributeKind classifyAttributeName(basic::StringRef text) noexcept;

} // namespace ast
} // namespace veyra

#endif // VEYRA_AST_ATTRIBUTE_H