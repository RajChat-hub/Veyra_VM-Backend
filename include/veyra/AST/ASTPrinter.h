//===--- ASTPrinter.h - Veyra AST Pretty Printer ---------------------------===//
//
// This header file is part of the SalesAutoMate(TM) Veyra project
//
// Copyright (C) 2025-2026 SalesAutoMate(TM) / Rajdeep Chatterjee
// Authors: Rajdeep Chatterjee, ChatGPT
//
//===----------------------------------------------------------------------===//
//
// Public AST printer declarations for the Veyra compiler toolchain.
// This subsystem defines the stable AST printing interface used to render
// declarations, statements, expressions, types, attributes, and modules into
// deterministic, diagnostics-friendly textual form.
//
//===----------------------------------------------------------------------===//

#ifndef VEYRA_AST_ASTPRINTER_H
#define VEYRA_AST_ASTPRINTER_H

#include "veyra/AST/Attribute.h"
#include "veyra/AST/Decl.h"
#include "veyra/AST/Expr.h"
#include "veyra/AST/Module.h"
#include "veyra/AST/Stmt.h"
#include "veyra/AST/Type.h"
#include "veyra/Basic/StringRef.h"

#include <cstddef>
#include <cstdint>
#include <string>

namespace veyra {
namespace ast {

//===----------------------------------------------------------------------===//
// AST print style
//===----------------------------------------------------------------------===//

enum class ASTPrintStyle : std::uint8_t {
  Invalid = 0,
  Pretty,
  Compact,
  Tree,
  Debug
};

[[nodiscard]] const char *toString(ASTPrintStyle style) noexcept;

//===----------------------------------------------------------------------===//
// AST print flags
//===----------------------------------------------------------------------===//

enum class ASTPrintFlags : std::uint32_t {
  None = 0u,
  ShowSourceLocations = 1u << 0u,
  ShowNodeKinds = 1u << 1u,
  ShowTypeAnnotations = 1u << 2u,
  ShowAttributes = 1u << 3u,
  ShowNullNodes = 1u << 4u,
  UseColors = 1u << 5u,
  EmitTrailingNewline = 1u << 6u
};

[[nodiscard]] inline ASTPrintFlags
operator|(ASTPrintFlags lhs, ASTPrintFlags rhs) noexcept {
  return static_cast<ASTPrintFlags>(
      static_cast<std::uint32_t>(lhs) |
      static_cast<std::uint32_t>(rhs));
}

[[nodiscard]] inline ASTPrintFlags
operator&(ASTPrintFlags lhs, ASTPrintFlags rhs) noexcept {
  return static_cast<ASTPrintFlags>(
      static_cast<std::uint32_t>(lhs) &
      static_cast<std::uint32_t>(rhs));
}

inline ASTPrintFlags &operator|=(ASTPrintFlags &lhs,
                                 ASTPrintFlags rhs) noexcept {
  lhs = lhs | rhs;
  return lhs;
}

inline ASTPrintFlags &operator&=(ASTPrintFlags &lhs,
                                 ASTPrintFlags rhs) noexcept {
  lhs = lhs & rhs;
  return lhs;
}

[[nodiscard]] inline bool hasFlag(ASTPrintFlags value,
                                  ASTPrintFlags flag) noexcept {
  return (static_cast<std::uint32_t>(value) &
          static_cast<std::uint32_t>(flag)) != 0u;
}

//===----------------------------------------------------------------------===//
// AST print options
//===----------------------------------------------------------------------===//

class ASTPrintOptions final {
public:
  ASTPrintOptions() = default;

  [[nodiscard]] ASTPrintStyle getStyle() const noexcept {
    return Style_;
  }

  void setStyle(ASTPrintStyle style) noexcept {
    Style_ = style;
  }

  [[nodiscard]] bool hasValidStyle() const noexcept {
    return Style_ != ASTPrintStyle::Invalid;
  }

  [[nodiscard]] ASTPrintFlags getFlags() const noexcept {
    return Flags_;
  }

  void setFlags(ASTPrintFlags flags) noexcept {
    Flags_ = flags;
  }

  void addFlags(ASTPrintFlags flags) noexcept {
    Flags_ |= flags;
  }

  [[nodiscard]] bool hasFlag(ASTPrintFlags flag) const noexcept {
    return ast::hasFlag(Flags_, flag);
  }

  [[nodiscard]] std::uint32_t getIndentWidth() const noexcept {
    return IndentWidth_;
  }

  void setIndentWidth(std::uint32_t value) noexcept {
    IndentWidth_ = value;
  }

  [[nodiscard]] std::uint32_t getInitialIndentLevel() const noexcept {
    return InitialIndentLevel_;
  }

  void setInitialIndentLevel(std::uint32_t value) noexcept {
    InitialIndentLevel_ = value;
  }

  [[nodiscard]] bool multiline() const noexcept {
    return Multiline_;
  }

  void setMultiline(bool value) noexcept {
    Multiline_ = value;
  }

  [[nodiscard]] std::size_t getMaxDepth() const noexcept {
    return MaxDepth_;
  }

  void setMaxDepth(std::size_t value) noexcept {
    MaxDepth_ = value;
  }

  [[nodiscard]] bool isValid() const noexcept {
    return Style_ != ASTPrintStyle::Invalid && IndentWidth_ != 0;
  }

  void clear() noexcept {
    Style_ = ASTPrintStyle::Pretty;
    Flags_ = ASTPrintFlags::EmitTrailingNewline;
    IndentWidth_ = 2;
    InitialIndentLevel_ = 0;
    Multiline_ = true;
    MaxDepth_ = 0;
  }

private:
  ASTPrintStyle Style_ = ASTPrintStyle::Pretty;
  ASTPrintFlags Flags_ = ASTPrintFlags::EmitTrailingNewline;
  std::uint32_t IndentWidth_ = 2;
  std::uint32_t InitialIndentLevel_ = 0;
  bool Multiline_ = true;
  std::size_t MaxDepth_ = 0;
};

//===----------------------------------------------------------------------===//
// AST print result
//===----------------------------------------------------------------------===//

class ASTPrintResult final {
public:
  ASTPrintResult() = default;

  explicit ASTPrintResult(bool success) noexcept
      : Success_(success) {}

  [[nodiscard]] bool succeeded() const noexcept {
    return Success_;
  }

  [[nodiscard]] bool failed() const noexcept {
    return !Success_;
  }

  void setSuccess(bool value) noexcept {
    Success_ = value;
  }

  [[nodiscard]] basic::StringRef getText() const noexcept {
    return basic::StringRef(Text_);
  }

  void setText(basic::StringRef text) {
    Text_ = text.str();
  }

  [[nodiscard]] bool hasText() const noexcept {
    return !Text_.empty();
  }

  [[nodiscard]] basic::StringRef getMessage() const noexcept {
    return basic::StringRef(Message_);
  }

  void setMessage(basic::StringRef message) {
    Message_ = message.str();
  }

  [[nodiscard]] bool hasMessage() const noexcept {
    return !Message_.empty();
  }

  void clear() noexcept {
    Success_ = false;
    Text_.clear();
    Message_.clear();
  }

private:
  bool Success_ = false;
  std::string Text_;
  std::string Message_;
};

//===----------------------------------------------------------------------===//
// AST printer
//===----------------------------------------------------------------------===//

class ASTPrinter final {
public:
  ASTPrinter() = default;

  explicit ASTPrinter(const ASTPrintOptions &options)
      : Options_(options) {}

  ASTPrinter(const ASTPrinter &) = default;
  ASTPrinter &operator=(const ASTPrinter &) = default;

  ASTPrinter(ASTPrinter &&) noexcept = default;
  ASTPrinter &operator=(ASTPrinter &&) noexcept = default;

  ~ASTPrinter() = default;

  //===--------------------------------------------------------------------===//
  // Options / buffer access
  //===--------------------------------------------------------------------===//

  [[nodiscard]] const ASTPrintOptions &getOptions() const noexcept {
    return Options_;
  }

  [[nodiscard]] ASTPrintOptions &getOptions() noexcept {
    return Options_;
  }

  void setOptions(const ASTPrintOptions &options) {
    Options_ = options;
  }

  void setOptions(ASTPrintOptions &&options) {
    Options_ = std::move(options);
  }

  [[nodiscard]] basic::StringRef getBuffer() const noexcept {
    return basic::StringRef(Buffer_);
  }

  [[nodiscard]] bool hasBuffer() const noexcept {
    return !Buffer_.empty();
  }

  void clearBuffer() noexcept {
    Buffer_.clear();
  }

  //===--------------------------------------------------------------------===//
  // Top-level print entry points
  //===--------------------------------------------------------------------===//

  [[nodiscard]] ASTPrintResult printModule(const ModuleDecl *module);
  [[nodiscard]] ASTPrintResult printDecl(const Decl *decl);
  [[nodiscard]] ASTPrintResult printStmt(const Stmt *stmt);
  [[nodiscard]] ASTPrintResult printExpr(const Expr *expr);
  [[nodiscard]] ASTPrintResult printType(const TypeNode *type);
  [[nodiscard]] ASTPrintResult printAttribute(const Attribute *attribute);

  //===--------------------------------------------------------------------===//
  // Append-style entry points
  //===--------------------------------------------------------------------===//

  void appendModule(const ModuleDecl *module);
  void appendDecl(const Decl *decl);
  void appendStmt(const Stmt *stmt);
  void appendExpr(const Expr *expr);
  void appendType(const TypeNode *type);
  void appendAttribute(const Attribute *attribute);

  //===--------------------------------------------------------------------===//
  // Raw text helpers
  //===--------------------------------------------------------------------===//

  void append(basic::StringRef text);
  void append(char ch);
  void appendSpace();
  void appendNewline();
  void appendIndent();
  void appendLine(basic::StringRef text);

  [[nodiscard]] std::uint32_t getIndentLevel() const noexcept {
    return IndentLevel_;
  }

  void setIndentLevel(std::uint32_t value) noexcept {
    IndentLevel_ = value;
  }

  void increaseIndent() noexcept {
    ++IndentLevel_;
  }

  void decreaseIndent() noexcept {
    if (IndentLevel_ != 0) {
      --IndentLevel_;
    }
  }

  //===--------------------------------------------------------------------===//
  // Result / state
  //===--------------------------------------------------------------------===//

  [[nodiscard]] const ASTPrintResult &getLastResult() const noexcept {
    return LastResult_;
  }

  [[nodiscard]] ASTPrintResult &getLastResult() noexcept {
    return LastResult_;
  }

  [[nodiscard]] bool hadError() const noexcept {
    return HadError_;
  }

  void setHadError(bool value) noexcept {
    HadError_ = value;
  }

  void clear() noexcept {
    Options_.clear();
    Buffer_.clear();
    IndentLevel_ = 0;
    LastResult_.clear();
    HadError_ = false;
  }

  //===--------------------------------------------------------------------===//
  // Static convenience helpers
  //===--------------------------------------------------------------------===//

  [[nodiscard]] static std::string
  toString(const ModuleDecl *module,
           const ASTPrintOptions &options = ASTPrintOptions());

  [[nodiscard]] static std::string
  toString(const Decl *decl,
           const ASTPrintOptions &options = ASTPrintOptions());

  [[nodiscard]] static std::string
  toString(const Stmt *stmt,
           const ASTPrintOptions &options = ASTPrintOptions());

  [[nodiscard]] static std::string
  toString(const Expr *expr,
           const ASTPrintOptions &options = ASTPrintOptions());

  [[nodiscard]] static std::string
  toString(const TypeNode *type,
           const ASTPrintOptions &options = ASTPrintOptions());

private:
  [[nodiscard]] ASTPrintResult makeSuccessResult();
  [[nodiscard]] ASTPrintResult makeFailureResult(basic::StringRef message);

private:
  ASTPrintOptions Options_;
  std::string Buffer_;
  std::uint32_t IndentLevel_ = 0;
  ASTPrintResult LastResult_;
  bool HadError_ = false;
};

} // namespace ast
} // namespace veyra

#endif // VEYRA_AST_ASTPRINTER_H