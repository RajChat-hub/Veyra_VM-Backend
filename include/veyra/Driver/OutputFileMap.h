//===--- OutputFileMap.h - Veyra Output File Mapping -----------------------===//
//
// This header file is part of the SalesAutoMate(TM) Veyra project
//
// Copyright (C) 2025-2026 SalesAutoMate(TM) / Rajdeep Chatterjee
// Authors: Rajdeep Chatterjee, ChatGPT
//
//===----------------------------------------------------------------------===//
//
// Public output-file-map declarations for the Veyra compiler toolchain.
// This subsystem defines stable output-mapping structures used by the driver
// to associate input files and compilation stages with concrete output paths
// in a deterministic, diagnostics-friendly form.
//
//===----------------------------------------------------------------------===//

#ifndef VEYRA_DRIVER_OUTPUTFILEMAP_H
#define VEYRA_DRIVER_OUTPUTFILEMAP_H

#include "veyra/Basic/StringRef.h"

#include <cstddef>
#include <cstdint>
#include <string>
#include <unordered_map>
#include <vector>

namespace veyra {
namespace driver {

//===----------------------------------------------------------------------===//
// Output kind
//===----------------------------------------------------------------------===//

enum class OutputKind : std::uint8_t {
  Invalid = 0,
  Tokens,
  AST,
  VIR,
  LLVMIR,
  Assembly,
  Object,
  Executable,
  Diagnostics,
  DependencyFile,
  Custom
};

[[nodiscard]] const char *toString(OutputKind kind) noexcept;

//===----------------------------------------------------------------------===//
// Output file map entry
//===----------------------------------------------------------------------===//

class OutputFileMapEntry final {
public:
  OutputFileMapEntry() = default;

  explicit OutputFileMapEntry(OutputKind kind) noexcept
      : Kind_(kind) {}

  OutputFileMapEntry(OutputKind kind,
                     basic::StringRef inputPath,
                     basic::StringRef outputPath)
      : Kind_(kind),
        InputPath_(inputPath.str()),
        OutputPath_(outputPath.str()) {}

  [[nodiscard]] OutputKind getKind() const noexcept {
    return Kind_;
  }

  void setKind(OutputKind kind) noexcept {
    Kind_ = kind;
  }

  [[nodiscard]] basic::StringRef getInputPath() const noexcept {
    return basic::StringRef(InputPath_);
  }

  void setInputPath(basic::StringRef path) {
    InputPath_ = path.str();
  }

  [[nodiscard]] bool hasInputPath() const noexcept {
    return !InputPath_.empty();
  }

  [[nodiscard]] basic::StringRef getOutputPath() const noexcept {
    return basic::StringRef(OutputPath_);
  }

  void setOutputPath(basic::StringRef path) {
    OutputPath_ = path.str();
  }

  [[nodiscard]] bool hasOutputPath() const noexcept {
    return !OutputPath_.empty();
  }

  [[nodiscard]] bool isTemporary() const noexcept {
    return Temporary_;
  }

  void setTemporary(bool value) noexcept {
    Temporary_ = value;
  }

  [[nodiscard]] bool overwriteEnabled() const noexcept {
    return Overwrite_;
  }

  void setOverwriteEnabled(bool value) noexcept {
    Overwrite_ = value;
  }

  [[nodiscard]] basic::StringRef getTag() const noexcept {
    return basic::StringRef(Tag_);
  }

  void setTag(basic::StringRef tag) {
    Tag_ = tag.str();
  }

  [[nodiscard]] bool hasTag() const noexcept {
    return !Tag_.empty();
  }

  [[nodiscard]] bool isValid() const noexcept {
    return Kind_ != OutputKind::Invalid && !OutputPath_.empty();
  }

  void clear() noexcept {
    Kind_ = OutputKind::Invalid;
    InputPath_.clear();
    OutputPath_.clear();
    Temporary_ = false;
    Overwrite_ = true;
    Tag_.clear();
  }

private:
  OutputKind Kind_ = OutputKind::Invalid;
  std::string InputPath_;
  std::string OutputPath_;
  bool Temporary_ = false;
  bool Overwrite_ = true;
  std::string Tag_;
};

//===----------------------------------------------------------------------===//
// Output file map
//===----------------------------------------------------------------------===//

class OutputFileMap final {
public:
  OutputFileMap() = default;

  OutputFileMap(const OutputFileMap &) = default;
  OutputFileMap &operator=(const OutputFileMap &) = default;

  OutputFileMap(OutputFileMap &&) noexcept = default;
  OutputFileMap &operator=(OutputFileMap &&) noexcept = default;

  ~OutputFileMap() = default;

  //===--------------------------------------------------------------------===//
  // Entry storage
  //===--------------------------------------------------------------------===//

  [[nodiscard]] const std::vector<OutputFileMapEntry> &getEntries() const
      noexcept {
    return Entries_;
  }

  [[nodiscard]] std::vector<OutputFileMapEntry> &getEntries() noexcept {
    return Entries_;
  }

  void addEntry(const OutputFileMapEntry &entry) {
    Entries_.push_back(entry);
  }

  void addEntry(OutputFileMapEntry &&entry) {
    Entries_.push_back(std::move(entry));
  }

  void addEntry(OutputKind kind,
                basic::StringRef inputPath,
                basic::StringRef outputPath) {
    Entries_.emplace_back(kind, inputPath, outputPath);
  }

  [[nodiscard]] std::size_t getEntryCount() const noexcept {
    return Entries_.size();
  }

  [[nodiscard]] bool hasEntries() const noexcept {
    return !Entries_.empty();
  }

  [[nodiscard]] const OutputFileMapEntry *getEntry(std::size_t index) const
      noexcept {
    if (index >= Entries_.size()) {
      return nullptr;
    }
    return &Entries_[index];
  }

  [[nodiscard]] OutputFileMapEntry *getEntry(std::size_t index) noexcept {
    if (index >= Entries_.size()) {
      return nullptr;
    }
    return &Entries_[index];
  }

  void clearEntries() noexcept {
    Entries_.clear();
  }

  //===--------------------------------------------------------------------===//
  // Lookup helpers
  //===--------------------------------------------------------------------===//

  [[nodiscard]] const OutputFileMapEntry *findEntry(
      basic::StringRef inputPath,
      OutputKind kind) const noexcept {
    for (const OutputFileMapEntry &entry : Entries_) {
      if (entry.getKind() == kind &&
          entry.getInputPath() == inputPath) {
        return &entry;
      }
    }
    return nullptr;
  }

  [[nodiscard]] OutputFileMapEntry *findEntry(basic::StringRef inputPath,
                                              OutputKind kind) noexcept {
    for (OutputFileMapEntry &entry : Entries_) {
      if (entry.getKind() == kind &&
          entry.getInputPath() == inputPath) {
        return &entry;
      }
    }
    return nullptr;
  }

  [[nodiscard]] bool hasEntry(basic::StringRef inputPath,
                              OutputKind kind) const noexcept {
    return findEntry(inputPath, kind) != nullptr;
  }

  [[nodiscard]] basic::StringRef getOutputPath(
      basic::StringRef inputPath,
      OutputKind kind) const noexcept {
    const OutputFileMapEntry *entry = findEntry(inputPath, kind);
    if (entry == nullptr) {
      return basic::StringRef();
    }
    return entry->getOutputPath();
  }

  //===--------------------------------------------------------------------===//
  // Default / primary outputs
  //===--------------------------------------------------------------------===//

  [[nodiscard]] basic::StringRef getPrimaryOutputPath() const noexcept {
    return basic::StringRef(PrimaryOutputPath_);
  }

  void setPrimaryOutputPath(basic::StringRef path) {
    PrimaryOutputPath_ = path.str();
  }

  [[nodiscard]] bool hasPrimaryOutputPath() const noexcept {
    return !PrimaryOutputPath_.empty();
  }

  [[nodiscard]] OutputKind getPrimaryOutputKind() const noexcept {
    return PrimaryOutputKind_;
  }

  void setPrimaryOutputKind(OutputKind kind) noexcept {
    PrimaryOutputKind_ = kind;
  }

  [[nodiscard]] bool hasValidPrimaryOutputKind() const noexcept {
    return PrimaryOutputKind_ != OutputKind::Invalid;
  }

  //===--------------------------------------------------------------------===//
  // Global defaults
  //===--------------------------------------------------------------------===//

  [[nodiscard]] bool overwriteEnabled() const noexcept {
    return Overwrite_;
  }

  void setOverwriteEnabled(bool value) noexcept {
    Overwrite_ = value;
  }

  [[nodiscard]] bool emitTemporaryFiles() const noexcept {
    return EmitTemporaryFiles_;
  }

  void setEmitTemporaryFiles(bool value) noexcept {
    EmitTemporaryFiles_ = value;
  }

  //===--------------------------------------------------------------------===//
  // Validation / maintenance
  //===--------------------------------------------------------------------===//

  [[nodiscard]] bool empty() const noexcept {
    return Entries_.empty() &&
           PrimaryOutputPath_.empty() &&
           PrimaryOutputKind_ == OutputKind::Invalid;
  }

  [[nodiscard]] bool isValid() const noexcept {
    if (Entries_.empty()) {
      return false;
    }

    for (const OutputFileMapEntry &entry : Entries_) {
      if (!entry.isValid()) {
        return false;
      }
    }
    return true;
  }

  void clear() noexcept {
    Entries_.clear();
    PrimaryOutputPath_.clear();
    PrimaryOutputKind_ = OutputKind::Invalid;
    Overwrite_ = true;
    EmitTemporaryFiles_ = false;
  }

private:
  std::vector<OutputFileMapEntry> Entries_;
  std::string PrimaryOutputPath_;
  OutputKind PrimaryOutputKind_ = OutputKind::Invalid;
  bool Overwrite_ = true;
  bool EmitTemporaryFiles_ = false;
};

} // namespace driver
} // namespace veyra

#endif // VEYRA_DRIVER_OUTPUTFILEMAP_H