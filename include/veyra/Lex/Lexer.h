//===--- Lexer.h - Veyra Source Lexer -------------------------------------===//
//
// This header file is part of the SalesAutoMate(TM) Veyra project
//
// Copyright (C) 2025-2026 SalesAutoMate(TM) / Rajdeep Chatterjee
// Authors: Rajdeep Chatterjee, ChatGPT
//
//===----------------------------------------------------------------------===//
//
// Public lexer declarations for the Veyra compiler toolchain. This subsystem
// provides source-buffer tokenization for the Veyra language grammar, turning
// source text into a stream of source-attached tokens suitable for parsing,
// diagnostics, semantic analysis, and later lowering stages.
//
//===----------------------------------------------------------------------===//

#ifndef VEYRA_LEX_LEXER_H
#define VEYRA_LEX_LEXER_H

#include "veyra/Basic/Diagnostics.h"
#include "veyra/Basic/SourceManager.h"
#include "veyra/Lex/Token.h"

#include <cstddef>
#include <cstdint>
#include <vector>

namespace veyra {
namespace lex {

class Lexer final {
public:
  Lexer(basic::SourceManager &sourceManager,
        basic::DiagnosticEngine &diagnostics,
        basic::FileID fileID);

  [[nodiscard]] basic::FileID getFileID() const noexcept;
  [[nodiscard]] basic::StringRef getBuffer() const noexcept;
  [[nodiscard]] std::size_t getBufferSize() const noexcept;

  [[nodiscard]] std::uint32_t getCurrentOffset() const noexcept;
  [[nodiscard]] bool isAtEnd() const noexcept;

  [[nodiscard]] Token nextToken();
  [[nodiscard]] Token peekToken();
  [[nodiscard]] std::vector<Token> lexAll();

  void reset() noexcept;
  void resetToOffset(std::uint32_t offset) noexcept;

private:
  [[nodiscard]] Token lexToken();

  void skipWhitespaceAndComments();

  [[nodiscard]] Token lexIdentifierOrKeyword();
  [[nodiscard]] Token lexNumberLiteral();
  [[nodiscard]] Token lexStringLiteral();

  [[nodiscard]] Token lexSlashOrLineCommentOrBlockComment();
  [[nodiscard]] Token lexOperatorOrPunctuator();
  [[nodiscard]] Token makeToken(TokenKind kind,
                                std::uint32_t beginOffset,
                                std::uint32_t endOffset);
  [[nodiscard]] Token makeErrorToken(std::uint32_t beginOffset,
                                     std::uint32_t endOffset,
                                     basic::DiagnosticID diagID,
                                     const char *message);

  [[nodiscard]] char currentChar() const noexcept;
  [[nodiscard]] char peekChar(std::uint32_t lookahead = 1) const noexcept;
  [[nodiscard]] bool match(char ch) noexcept;
  [[nodiscard]] bool startsWith(const char *text) const noexcept;

  void advance(std::uint32_t count = 1) noexcept;

private:
  basic::SourceManager &SourceManager_;
  basic::DiagnosticEngine &Diagnostics_;
  basic::FileID FileID_ = 0;
  basic::StringRef Buffer_;
  std::uint32_t Offset_ = 0;
};

} // namespace lex
} // namespace veyra

#endif // VEYRA_LEX_LEXER_H