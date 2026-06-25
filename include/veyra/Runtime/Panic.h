//===--- Panic.h - Veyra Runtime Panic Interfaces --------------------------===//
//
// This header file is part of the SalesAutoMate(TM) Veyra project
//
// Copyright (C) 2025-2026 SalesAutoMate(TM) / Rajdeep Chatterjee
// Authors: Rajdeep Chatterjee, ChatGPT
//
//===----------------------------------------------------------------------===//
//
// Public panic declarations for the Veyra compiler toolchain.
// This subsystem defines stable runtime panic structures used to describe
// panic kinds, panic payloads, stack-frame summaries, panic handlers, and
// termination/reporting helpers in a deterministic, diagnostics-friendly
// form.
//
//===----------------------------------------------------------------------===//

#ifndef VEYRA_RUNTIME_PANIC_H
#define VEYRA_RUNTIME_PANIC_H

#include "veyra/Basic/SourceLocation.h"
#include "veyra/Basic/StringRef.h"

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace veyra {
namespace runtime {

//===----------------------------------------------------------------------===//
// Panic kind
//===----------------------------------------------------------------------===//

enum class PanicKind : std::uint8_t {
  Invalid = 0,
  Generic,
  AssertionFailed,
  Unreachable,
  NullDereference,
  IndexOutOfBounds,
  SliceOutOfBounds,
  DivisionByZero,
  ArithmeticOverflow,
  InvalidCast,
  InvalidState,
  AllocationFailure,
  NotImplemented,
  User
};

[[nodiscard]] const char *toString(PanicKind kind) noexcept;

//===----------------------------------------------------------------------===//
// Panic severity
//===----------------------------------------------------------------------===//

enum class PanicSeverity : std::uint8_t {
  Invalid = 0,
  Recoverable,
  Fatal
};

[[nodiscard]] const char *toString(PanicSeverity severity) noexcept;

//===----------------------------------------------------------------------===//
// Panic action
//===----------------------------------------------------------------------===//

enum class PanicAction : std::uint8_t {
  Invalid = 0,
  Ignore,
  Report,
  Abort,
  Trap,
  ThrowLike,
  Custom
};

[[nodiscard]] const char *toString(PanicAction action) noexcept;

//===----------------------------------------------------------------------===//
// Panic flags
//===----------------------------------------------------------------------===//

enum class PanicFlags : std::uint32_t {
  None = 0u,
  HasLocation = 1u << 0u,
  HasFunctionName = 1u << 1u,
  HasModuleName = 1u << 2u,
  HasPayload = 1u << 3u,
  HasBacktrace = 1u << 4u,
  RuntimeGenerated = 1u << 5u,
  UserVisible = 1u << 6u
};

[[nodiscard]] inline PanicFlags
operator|(PanicFlags lhs, PanicFlags rhs) noexcept {
  return static_cast<PanicFlags>(
      static_cast<std::uint32_t>(lhs) |
      static_cast<std::uint32_t>(rhs));
}

[[nodiscard]] inline PanicFlags
operator&(PanicFlags lhs, PanicFlags rhs) noexcept {
  return static_cast<PanicFlags>(
      static_cast<std::uint32_t>(lhs) &
      static_cast<std::uint32_t>(rhs));
}

inline PanicFlags &operator|=(PanicFlags &lhs, PanicFlags rhs) noexcept {
  lhs = lhs | rhs;
  return lhs;
}

inline PanicFlags &operator&=(PanicFlags &lhs, PanicFlags rhs) noexcept {
  lhs = lhs & rhs;
  return lhs;
}

[[nodiscard]] inline bool hasFlag(PanicFlags value,
                                  PanicFlags flag) noexcept {
  return (static_cast<std::uint32_t>(value) &
          static_cast<std::uint32_t>(flag)) != 0u;
}

//===----------------------------------------------------------------------===//
// Panic source frame
//===----------------------------------------------------------------------===//

class PanicFrame final {
public:
  PanicFrame() = default;

  explicit PanicFrame(basic::StringRef functionName)
      : FunctionName_(functionName.str()) {}

  PanicFrame(basic::StringRef functionName,
             basic::StringRef filePath)
      : FunctionName_(functionName.str()),
        FilePath_(filePath.str()) {}

  [[nodiscard]] basic::StringRef getFunctionName() const noexcept {
    return basic::StringRef(FunctionName_);
  }

  void setFunctionName(basic::StringRef name) {
    FunctionName_ = name.str();
  }

  [[nodiscard]] bool hasFunctionName() const noexcept {
    return !FunctionName_.empty();
  }

  [[nodiscard]] basic::StringRef getFilePath() const noexcept {
    return basic::StringRef(FilePath_);
  }

  void setFilePath(basic::StringRef path) {
    FilePath_ = path.str();
  }

  [[nodiscard]] bool hasFilePath() const noexcept {
    return !FilePath_.empty();
  }

  [[nodiscard]] std::uint32_t getLine() const noexcept {
    return Line_;
  }

  void setLine(std::uint32_t value) noexcept {
    Line_ = value;
  }

  [[nodiscard]] std::uint32_t getColumn() const noexcept {
    return Column_;
  }

  void setColumn(std::uint32_t value) noexcept {
    Column_ = value;
  }

  [[nodiscard]] bool hasSourcePosition() const noexcept {
    return Line_ != 0 || Column_ != 0;
  }

  [[nodiscard]] std::uintptr_t getInstructionAddress() const noexcept {
    return InstructionAddress_;
  }

  void setInstructionAddress(std::uintptr_t value) noexcept {
    InstructionAddress_ = value;
  }

  [[nodiscard]] bool hasInstructionAddress() const noexcept {
    return InstructionAddress_ != 0;
  }

  [[nodiscard]] bool isValid() const noexcept {
    return !FunctionName_.empty() || !FilePath_.empty() ||
           InstructionAddress_ != 0;
  }

  void clear() noexcept {
    FunctionName_.clear();
    FilePath_.clear();
    Line_ = 0;
    Column_ = 0;
    InstructionAddress_ = 0;
  }

private:
  std::string FunctionName_;
  std::string FilePath_;
  std::uint32_t Line_ = 0;
  std::uint32_t Column_ = 0;
  std::uintptr_t InstructionAddress_ = 0;
};

//===----------------------------------------------------------------------===//
// Panic payload
//===----------------------------------------------------------------------===//

class PanicPayload final {
public:
  PanicPayload() = default;

  explicit PanicPayload(basic::StringRef message)
      : Message_(message.str()) {}

  [[nodiscard]] basic::StringRef getMessage() const noexcept {
    return basic::StringRef(Message_);
  }

  void setMessage(basic::StringRef message) {
    Message_ = message.str();
  }

  [[nodiscard]] bool hasMessage() const noexcept {
    return !Message_.empty();
  }

  [[nodiscard]] basic::StringRef getDetail() const noexcept {
    return basic::StringRef(Detail_);
  }

  void setDetail(basic::StringRef detail) {
    Detail_ = detail.str();
  }

  [[nodiscard]] bool hasDetail() const noexcept {
    return !Detail_.empty();
  }

  [[nodiscard]] std::int64_t getIntegerValue() const noexcept {
    return IntegerValue_;
  }

  void setIntegerValue(std::int64_t value) noexcept {
    IntegerValue_ = value;
    HasIntegerValue_ = true;
  }

  [[nodiscard]] bool hasIntegerValue() const noexcept {
    return HasIntegerValue_;
  }

  [[nodiscard]] std::uint64_t getUnsignedValue() const noexcept {
    return UnsignedValue_;
  }

  void setUnsignedValue(std::uint64_t value) noexcept {
    UnsignedValue_ = value;
    HasUnsignedValue_ = true;
  }

  [[nodiscard]] bool hasUnsignedValue() const noexcept {
    return HasUnsignedValue_;
  }

  [[nodiscard]] std::uintptr_t getAddressValue() const noexcept {
    return AddressValue_;
  }

  void setAddressValue(std::uintptr_t value) noexcept {
    AddressValue_ = value;
    HasAddressValue_ = true;
  }

  [[nodiscard]] bool hasAddressValue() const noexcept {
    return HasAddressValue_;
  }

  [[nodiscard]] bool empty() const noexcept {
    return Message_.empty() &&
           Detail_.empty() &&
           !HasIntegerValue_ &&
           !HasUnsignedValue_ &&
           !HasAddressValue_;
  }

  [[nodiscard]] bool isValid() const noexcept {
    return !empty();
  }

  void clear() noexcept {
    Message_.clear();
    Detail_.clear();
    IntegerValue_ = 0;
    UnsignedValue_ = 0;
    AddressValue_ = 0;
    HasIntegerValue_ = false;
    HasUnsignedValue_ = false;
    HasAddressValue_ = false;
  }

private:
  std::string Message_;
  std::string Detail_;
  std::int64_t IntegerValue_ = 0;
  std::uint64_t UnsignedValue_ = 0;
  std::uintptr_t AddressValue_ = 0;
  bool HasIntegerValue_ = false;
  bool HasUnsignedValue_ = false;
  bool HasAddressValue_ = false;
};

//===----------------------------------------------------------------------===//
// Panic info
//===----------------------------------------------------------------------===//

class PanicInfo final {
public:
  PanicInfo() = default;

  explicit PanicInfo(PanicKind kind) noexcept
      : Kind_(kind) {}

  PanicInfo(PanicKind kind,
            basic::StringRef message)
      : Kind_(kind) {
    Payload_.setMessage(message);
    Flags_ |= PanicFlags::HasPayload;
  }

  [[nodiscard]] PanicKind getKind() const noexcept {
    return Kind_;
  }

  void setKind(PanicKind kind) noexcept {
    Kind_ = kind;
  }

  [[nodiscard]] PanicSeverity getSeverity() const noexcept {
    return Severity_;
  }

  void setSeverity(PanicSeverity severity) noexcept {
    Severity_ = severity;
  }

  [[nodiscard]] PanicAction getRecommendedAction() const noexcept {
    return RecommendedAction_;
  }

  void setRecommendedAction(PanicAction action) noexcept {
    RecommendedAction_ = action;
  }

  [[nodiscard]] basic::StringRef getModuleName() const noexcept {
    return basic::StringRef(ModuleName_);
  }

  void setModuleName(basic::StringRef name) {
    ModuleName_ = name.str();
    if (!ModuleName_.empty()) {
      Flags_ |= PanicFlags::HasModuleName;
    }
  }

  [[nodiscard]] bool hasModuleName() const noexcept {
    return !ModuleName_.empty();
  }

  [[nodiscard]] basic::StringRef getFunctionName() const noexcept {
    return basic::StringRef(FunctionName_);
  }

  void setFunctionName(basic::StringRef name) {
    FunctionName_ = name.str();
    if (!FunctionName_.empty()) {
      Flags_ |= PanicFlags::HasFunctionName;
    }
  }

  [[nodiscard]] bool hasFunctionName() const noexcept {
    return !FunctionName_.empty();
  }

  [[nodiscard]] basic::SourceLocation getLocation() const noexcept {
    return Location_;
  }

  void setLocation(basic::SourceLocation location) noexcept {
    Location_ = location;
    if (location.isValid()) {
      Flags_ |= PanicFlags::HasLocation;
    }
  }

  [[nodiscard]] bool hasLocation() const noexcept {
    return Location_.isValid();
  }

  [[nodiscard]] const PanicPayload &getPayload() const noexcept {
    return Payload_;
  }

  [[nodiscard]] PanicPayload &getPayload() noexcept {
    return Payload_;
  }

  void setPayload(const PanicPayload &payload) {
    Payload_ = payload;
    if (Payload_.isValid()) {
      Flags_ |= PanicFlags::HasPayload;
    }
  }

  void setPayload(PanicPayload &&payload) {
    Payload_ = std::move(payload);
    if (Payload_.isValid()) {
      Flags_ |= PanicFlags::HasPayload;
    }
  }

  [[nodiscard]] bool hasPayload() const noexcept {
    return Payload_.isValid();
  }

  [[nodiscard]] const std::vector<PanicFrame> &getFrames() const noexcept {
    return Frames_;
  }

  [[nodiscard]] std::vector<PanicFrame> &getFrames() noexcept {
    return Frames_;
  }

  void addFrame(const PanicFrame &frame) {
    Frames_.push_back(frame);
    if (!Frames_.empty()) {
      Flags_ |= PanicFlags::HasBacktrace;
    }
  }

  void addFrame(PanicFrame &&frame) {
    Frames_.push_back(std::move(frame));
    if (!Frames_.empty()) {
      Flags_ |= PanicFlags::HasBacktrace;
    }
  }

  [[nodiscard]] std::size_t getFrameCount() const noexcept {
    return Frames_.size();
  }

  [[nodiscard]] bool hasFrames() const noexcept {
    return !Frames_.empty();
  }

  [[nodiscard]] const PanicFrame *getFrame(std::size_t index) const noexcept {
    if (index >= Frames_.size()) {
      return nullptr;
    }
    return &Frames_[index];
  }

  [[nodiscard]] PanicFrame *getFrame(std::size_t index) noexcept {
    if (index >= Frames_.size()) {
      return nullptr;
    }
    return &Frames_[index];
  }

  void clearFrames() noexcept {
    Frames_.clear();
    Flags_ = static_cast<PanicFlags>(
        static_cast<std::uint32_t>(Flags_) &
        ~static_cast<std::uint32_t>(PanicFlags::HasBacktrace));
  }

  [[nodiscard]] PanicFlags getFlags() const noexcept {
    return Flags_;
  }

  void setFlags(PanicFlags flags) noexcept {
    Flags_ = flags;
  }

  void addFlags(PanicFlags flags) noexcept {
    Flags_ |= flags;
  }

  [[nodiscard]] bool hasFlag(PanicFlags flag) const noexcept {
    return runtime::hasFlag(Flags_, flag);
  }

  [[nodiscard]] bool isValid() const noexcept {
    return Kind_ != PanicKind::Invalid &&
           Severity_ != PanicSeverity::Invalid &&
           RecommendedAction_ != PanicAction::Invalid;
  }

  void clear() noexcept {
    Kind_ = PanicKind::Invalid;
    Severity_ = PanicSeverity::Fatal;
    RecommendedAction_ = PanicAction::Abort;
    ModuleName_.clear();
    FunctionName_.clear();
    Location_ = basic::SourceLocation();
    Payload_.clear();
    Frames_.clear();
    Flags_ = PanicFlags::None;
  }

private:
  PanicKind Kind_ = PanicKind::Invalid;
  PanicSeverity Severity_ = PanicSeverity::Fatal;
  PanicAction RecommendedAction_ = PanicAction::Abort;
  std::string ModuleName_;
  std::string FunctionName_;
  basic::SourceLocation Location_;
  PanicPayload Payload_;
  std::vector<PanicFrame> Frames_;
  PanicFlags Flags_ = PanicFlags::None;
};

//===----------------------------------------------------------------------===//
// Panic result
//===----------------------------------------------------------------------===//

class PanicResult final {
public:
  PanicResult() = default;

  explicit PanicResult(bool handled) noexcept
      : Handled_(handled) {}

  [[nodiscard]] bool handled() const noexcept {
    return Handled_;
  }

  [[nodiscard]] bool unhandled() const noexcept {
    return !Handled_;
  }

  void setHandled(bool value) noexcept {
    Handled_ = value;
  }

  [[nodiscard]] PanicAction getActionTaken() const noexcept {
    return ActionTaken_;
  }

  void setActionTaken(PanicAction action) noexcept {
    ActionTaken_ = action;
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
    Handled_ = false;
    ActionTaken_ = PanicAction::Invalid;
    Message_.clear();
  }

private:
  bool Handled_ = false;
  PanicAction ActionTaken_ = PanicAction::Invalid;
  std::string Message_;
};

//===----------------------------------------------------------------------===//
// Panic handler interface
//===----------------------------------------------------------------------===//

class PanicHandler {
public:
  PanicHandler() = default;
  PanicHandler(const PanicHandler &) = delete;
  PanicHandler &operator=(const PanicHandler &) = delete;
  PanicHandler(PanicHandler &&) = delete;
  PanicHandler &operator=(PanicHandler &&) = delete;
  virtual ~PanicHandler() = default;

  [[nodiscard]] virtual PanicResult handle(const PanicInfo &info) = 0;
};

//===----------------------------------------------------------------------===//
// Panic runtime service
//===----------------------------------------------------------------------===//

class PanicRuntime final {
public:
  PanicRuntime() = default;

  [[nodiscard]] PanicHandler *getHandler() noexcept {
    return Handler_;
  }

  [[nodiscard]] const PanicHandler *getHandler() const noexcept {
    return Handler_;
  }

  void setHandler(PanicHandler *handler) noexcept {
    Handler_ = handler;
  }

  [[nodiscard]] bool hasHandler() const noexcept {
    return Handler_ != nullptr;
  }

  [[nodiscard]] const PanicInfo &getLastPanic() const noexcept {
    return LastPanic_;
  }

  [[nodiscard]] PanicInfo &getLastPanic() noexcept {
    return LastPanic_;
  }

  void setLastPanic(const PanicInfo &info) {
    LastPanic_ = info;
  }

  void setLastPanic(PanicInfo &&info) {
    LastPanic_ = std::move(info);
  }

  [[nodiscard]] const PanicResult &getLastResult() const noexcept {
    return LastResult_;
  }

  [[nodiscard]] PanicResult &getLastResult() noexcept {
    return LastResult_;
  }

  void setLastResult(const PanicResult &result) {
    LastResult_ = result;
  }

  void setLastResult(PanicResult &&result) {
    LastResult_ = std::move(result);
  }

  [[nodiscard]] std::uint64_t getPanicCount() const noexcept {
    return PanicCount_;
  }

  void setPanicCount(std::uint64_t value) noexcept {
    PanicCount_ = value;
  }

  void incrementPanicCount() noexcept {
    ++PanicCount_;
  }

  [[nodiscard]] bool abortOnFatal() const noexcept {
    return AbortOnFatal_;
  }

  void setAbortOnFatal(bool value) noexcept {
    AbortOnFatal_ = value;
  }

  [[nodiscard]] bool captureBacktrace() const noexcept {
    return CaptureBacktrace_;
  }

  void setCaptureBacktrace(bool value) noexcept {
    CaptureBacktrace_ = value;
  }

  [[nodiscard]] PanicResult panic(const PanicInfo &info) {
    LastPanic_ = info;
    ++PanicCount_;

    if (Handler_ != nullptr) {
      LastResult_ = Handler_->handle(LastPanic_);
      return LastResult_;
    }

    PanicResult result(false);
    result.setActionTaken(info.getRecommendedAction());
    result.setMessage(info.hasPayload()
                          ? info.getPayload().getMessage()
                          : basic::StringRef("unhandled panic"));
    LastResult_ = result;
    return LastResult_;
  }

  [[nodiscard]] PanicResult panic(PanicKind kind,
                                  basic::StringRef message) {
    PanicInfo info(kind, message);
    return panic(info);
  }

  void clear() noexcept {
    Handler_ = nullptr;
    LastPanic_.clear();
    LastResult_.clear();
    PanicCount_ = 0;
    AbortOnFatal_ = true;
    CaptureBacktrace_ = true;
  }

private:
  PanicHandler *Handler_ = nullptr;
  PanicInfo LastPanic_;
  PanicResult LastResult_;
  std::uint64_t PanicCount_ = 0;
  bool AbortOnFatal_ = true;
  bool CaptureBacktrace_ = true;
};

} // namespace runtime
} // namespace veyra

#endif // VEYRA_RUNTIME_PANIC_H