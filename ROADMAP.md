# Veyra Roadmap

Veyra(TM) Programming Language  
SalesAutoMate(TM) / Rajdeep Chatterjee

---

## Vision

Veyra is being developed as a serious, commercial-grade programming language with a strong compiler architecture, deterministic parsing, a typed IR pipeline, a runtime layer, a standard library, and a disciplined toolchain layout.

The project is currently structured as a native-compiler-oriented system with these major stages:

- lexer
- parser
- AST
- semantic analysis
- VIR typed IR
- backend bridge
- runtime
- stdlib
- driver/tooling

The current implementation direction is **frontend-complete first**, with **LLVM-friendly lowering** and a native toolchain structure.

At the same time, the long-term architectural decision is:

> after the frontend and language core mature enough, Veyra will evolve toward a VM-style architecture with a dedicated **VeyraVM**, plus a **class emitter / class-file generator**, in a Java-like ecosystem design.

That means:

- the **frontend remains intact**
- the **language grammar remains intact**
- the **parser/sema/type system remain the long-lived core**
- the backend may later shift from native-first emphasis to **VM/classfile-first execution architecture**

So this roadmap intentionally reflects **two horizons**:

1. **Current execution plan** — native compiler pipeline and language bring-up
2. **Later strategic plan** — VeyraVM and class-emission architecture

---

## Guiding Principles

- deterministic grammar
- sema-friendly AST design
- strongly structured compiler pipeline
- clean separation between frontend and backend
- runtime ABI discipline
- commercial-quality repository layout
- future backend replaceability
- stable language core even if execution backend changes
- practical standard library before advanced language experiments
- tools that help real development, not only toy examples

---

## Current Major Direction

### Phase A — Repository Foundation and Build Discipline

Goal: make the repository buildable, navigable, and extensible.

Status focus:

- root CMake system
- modular build includes
- compiler options
- install rules
- LLVM/Clang detection plumbing
- project versioning
- docs skeleton
- tool entry points
- runtime folder separation
- stdlib source layout
- tests / validation / benchmark layout

### Deliverables

- clean root build
- predictable include paths
- library targets for major compiler subsystems
- runtime build separation
- tool executable layout
- stdlib packaging layout
- future-proof file discovery for newly added modules

---

## Phase B — Language Frontend Core

Goal: make the language itself real and coherent.

This is the most important phase because it is the part intended to survive future backend changes.

### 1. Lexing

Target:

- token kinds locked to language grammar
- keywords/operators/delimiters stable
- string literal parsing
- numeric literal parsing
- comment handling
- source position tracking
- diagnostics-aware lexing

### 2. Parsing

Target:

- recursive descent declaration parsing
- statement parsing
- expression parsing with precedence/Pratt style
- type parsing
- block/loop/control flow parsing
- struct/enum/function parsing
- extern/import/module parsing

### 3. AST Layer

Target:

- stable AST node hierarchy
- decl/stmt/expr/type separation
- source location support
- module ownership model
- AST visitors
- AST pretty printer
- future semantic annotations compatibility

### 4. Semantic Analysis

Target:

- symbol table
- scope handling
- name lookup
- builtin registration
- type checking
- const rules
- mutability rules
- return checking
- loop control validation
- struct/enum correctness checks
- extern declaration validation

This phase defines the real language behavior.

---

## Phase C — VIR Typed IR

Goal: create a serious intermediate representation that is not just a thin accident of backend codegen.

### VIR objectives

- typed instructions
- explicit blocks
- explicit values
- explicit control flow
- easy verification
- printable textual form
- easy lowering from AST/sema
- backend-neutral enough to survive backend changes later

### Deliverables

- VIR type system
- VIR module/function/block/value/instruction model
- VIR builder
- VIR printer
- VIR verifier
- AST/sema to VIR lowering pipeline

### Why VIR matters

Even if the backend later changes from native LLVM-style codegen to a VM/classfile architecture, VIR can remain:

- the semantic lowering boundary
- an optimization boundary
- a portability layer
- a backend handoff layer

---

## Phase D — Native Runtime and ABI Bring-up

Goal: establish the runtime contract needed by early generated code and stdlib.

### Runtime scope

Current runtime scope includes:

- runtime ABI metadata
- host/target ABI helpers
- heap models
- allocation API
- arena support
- panic system
- reflection metadata structures
- runtime startup/shutdown surface
- core runtime helpers
- stable C ABI surface for generated code

### Deliverables

- runtime/include C-facing headers
- CRT entry/startup/shutdown
- alloc/arena/string helpers
- panic/reporting helpers
- io/math/time helpers
- allocator statistics
- stable panic payload transport
- runtime status/query helpers

This phase is required for both:

- native generated code now
- VM runtime substrate later

---

## Phase E — Standard Library Bring-up

Goal: make the language usable with a practical library surface.

### Current stdlib groups

#### core
- `prelude.vey`
- `option.vey`
- `result.vey`
- `string.vey`
- `array.vey`
- `math.vey`

#### sys
- `io.vey`
- `fs.vey`
- `env.vey`
- `os.vey` planned / added direction

#### collections
- `vec.vey`
- `map.vey`
- `set.vey`

### Priority order

1. prelude
2. option/result
3. string/array
4. math
5. sys basics
6. collections
7. richer algorithms and utilities later

### Library philosophy

- stay close to grammar reality
- avoid pretending unsupported language features exist
- keep v0.1 stdlib explicit and minimal-but-real
- use extern runtime hooks where necessary
- design names now that can survive backend transition later

---

## Phase F — Toolchain Usability

Goal: make the project operable by humans, not just compilable by CMake.

### Current tool consolidation direction

Instead of many fragmented tools, the direction is to merge them into two stronger entry tools:

#### `veyrc`
Merged responsibilities:
- compile
- check
- parse
- lex
- print AST
- emit VIR
- emit LLVM IR later
- format-related subcommands if desired
- compile driver and developer-facing compiler shell

#### `veyra`
Merged responsibilities:
- documentation generation
- language inspection
- project tooling
- future LSP/dev-mode integration
- frontend analysis helpers
- developer experience commands

### Deliverables

- clear subcommand design
- stable CLI option parsing
- predictable diagnostics output
- frontend pipeline hooks
- library/runtime path configuration
- tool/help/version/report commands

---

## Phase G — Native Backend Completion

Goal: finish the original native direction enough to validate language correctness.

### Native backend objectives

- LLVM type lowering
- LLVM function lowering
- module code generation
- target configuration
- object emission
- native linking path
- runtime/stdlib integration
- compile-pass examples
- compile-fail diagnostics tests

### Important note

This phase is still valuable even though Veyra is later intended to move toward a VM/classfile architecture.

Why?

Because native bring-up proves:

- the frontend is real
- the type system is real
- the IR is real
- runtime boundaries are real
- stdlib design is grounded

So native backend work is not wasted work. It is validation work.

---

## Phase H — Testing, Validation, and Stability

Goal: move from architecture skeleton to reliable engineering system.

### Test layers

#### unittests
- Basic
- Lex
- AST
- Parse
- Sema
- VIR
- LLVMBridge
- Driver

#### validation tests
- diagnostics
- compile-pass
- compile-fail
- linker
- interop

#### runtime tests
- allocator correctness
- arena behavior
- panic propagation
- string/runtime utilities
- time/io/math behavior

#### stdlib tests
- option/result semantics
- arrays/vectors/maps/sets
- sys module behavior
- math correctness
- formatting behavior

#### benchmarks
- parser
- sema
- VIR
- codegen

---

# Later Strategic Direction: VeyraVM

## Long-Term Architectural Shift

After the language frontend, semantic model, VIR, runtime contract, and stdlib shape become stable enough, Veyra is planned to move toward:

- a dedicated **VeyraVM**
- a **class emitter / class file generator**
- a runtime execution architecture closer in spirit to Java-style systems

This is a strategic backend evolution, not a restart of the language.

### What remains intact

The following are intended to remain fundamentally intact:

- grammar
- lexer
- parser
- AST
- semantic analysis
- symbol system
- type checker
- much of the stdlib surface
- diagnostics philosophy
- likely VIR or an evolved IR boundary

### What changes later

The following may evolve significantly:

- LLVM-first lowering path
- native object emission priority
- runtime execution model
- binary artifact format
- backend code generation strategy
- packaging model
- deployment architecture

---

## Planned VeyraVM Direction

### VeyraVM Goals

- managed execution model
- portable bytecode/class artifact format
- stable verifier-friendly instruction model
- runtime metadata support
- stronger reflection potential
- better long-term distribution story
- easier cross-platform execution
- Java-like operational discipline, but Veyra-owned architecture

### Class File / Class Emitter Goals

- structured emitted artifact format
- module/type/function metadata embedding
- runtime linking support
- constant pool style or equivalent shared metadata model
- verifier-friendly method bodies
- stable symbol encoding
- backend artifact suitable for VM loading/execution

### Why this direction exists

This shift is intended to make Veyra:

- more portable
- more ecosystem-driven
- less dependent on system-native binary toolchains
- more distributable in managed environments
- better suited for future tooling, packaging, sandboxing, and VM-driven execution

---

## Transition Strategy

The transition is not planned as:

> throw away current compiler and start over

It is planned as:

> preserve the language frontend and evolve the backend architecture

### Transition stages

#### Stage 1
Frontend becomes solid:
- grammar stable
- parser stable
- AST stable
- sema stable
- stdlib baseline stable

#### Stage 2
VIR becomes mature enough to serve as backend boundary.

#### Stage 3
Introduce VM-aware lowering concepts beside native lowering.

#### Stage 4
Design VeyraVM bytecode/class artifact model.

#### Stage 5
Add class emitter backend.

#### Stage 6
Bring up VeyraVM runtime and loader.

#### Stage 7
Shift project emphasis from native-first to VM-first.

#### Stage 8
Keep native path either:
- as secondary backend
- as bootstrap toolchain
- or as optional long-term target

---

## Detailed Near-Term Roadmap

## Milestone 0.1 — Language Skeleton Bring-up

Target:
- repository builds
- lexer compiles
- parser scaffolding compiles
- AST node graph compiles
- tool entry points compile
- runtime headers stable enough
- stdlib folder begins filling with real `.vey` sources

Success looks like:
- `veyrc` can tokenize and parse simple source files
- AST printing works
- core runtime interfaces build

---

## Milestone 0.2 — Frontend Correctness Pass

Target:
- declaration parsing mostly complete
- statement parsing complete
- expression precedence complete
- type parsing complete
- AST printer reliable
- semantic symbol pass begins
- diagnostics become readable

Success looks like:
- non-trivial programs parse
- invalid programs produce structured errors
- AST and module model stabilize

---

## Milestone 0.3 — Semantic Foundation

Target:
- symbol tables
- scopes
- builtin types
- function signatures
- const/let/var rules
- return checking
- loop control diagnostics
- struct/enum semantic checks

Success looks like:
- parser output is meaningfully validated
- simple compile-pass and compile-fail suites begin growing

---

## Milestone 0.4 — VIR + Runtime Integration

Target:
- AST to VIR lowering
- VIR verifier
- runtime ABI usage
- panic/alloc linkage hooks
- stdlib core modules use real runtime externs

Success looks like:
- simple programs lower to VIR
- generated/runtime boundaries are testable

---

## Milestone 0.5 — Native Backend Validation

Target:
- LLVM module generation
- basic native emission
- minimal working binary generation
- runtime startup integration
- stdlib linkage basics

Success looks like:
- simple Veyra programs compile and execute
- backend pipeline is proven end-to-end

---

## Milestone 0.6 — Stdlib and Tooling Usability

Target:
- richer core/sys/collections modules
- usable CLI subcommands
- better diagnostics
- formatting/doc/language inspection workflow through merged tools

Success looks like:
- the language can be explored as a usable system, not just a compiler skeleton

---

# Longer-Term VM Roadmap

## VM Milestone 1 — VM Architecture Design

- define VeyraVM execution principles
- define bytecode/class artifact schema
- define verifier model
- define metadata layout
- define loader/runtime responsibilities

## VM Milestone 2 — Backend Split

- separate native backend concerns from backend-neutral lowering
- identify what VIR keeps and what evolves
- add VM-emission path

## VM Milestone 3 — Class Emitter

- implement class file generation
- emit constants, methods, metadata, module info
- create first inspectable Veyra class artifacts

## VM Milestone 4 — VM Runtime Bring-up

- loader
- method dispatch
- stack model
- object model
- runtime panic/error pathway
- managed memory direction

## VM Milestone 5 — Standard Library Adaptation

- adapt core library modules to VM runtime environment
- unify extern/runtime contracts
- preserve language-visible APIs where possible

## VM Milestone 6 — VM-first Toolchain

- `veyrc` emits Veyra class artifacts by default
- `veyra` gains inspect/disassemble/doc/VM integration commands
- native backend becomes optional or secondary

---

# Documentation Roadmap

The documentation set should evolve alongside implementation.

## Current documents to strengthen

- `architecture_overview.md`
- `language_overview.md`
- `parser_design.md`
- `sema_design.md`
- `vir_design.md`
- `llvm_bridge.md`
- `runtime_model.md`
- `stdlib_design.md`
- `diagnostics.md`
- `driver_design.md`

## Future documents to add

- `vm_architecture.md`
- `classfile_format.md`
- `bytecode_design.md`
- `verification_rules.md`
- `object_model.md`
- `gc_or_memory_strategy.md`
- `module_binary_format.md`

---

# What “Done” Means at Different Levels

## Frontend “done enough”
- grammar implemented
- AST stable
- sema meaningful
- diagnostics useful

## Native pipeline “done enough”
- non-trivial compile/run works
- runtime linked
- stdlib basics work
- tests exist

## VM transition “ready”
- frontend stable
- VIR mature
- runtime boundaries explicit
- backend assumptions isolated

## VeyraVM “real”
- class emission works
- VM can load/verify/execute
- core stdlib runs
- tools understand VM artifacts

---

# Non-Goals for Early Versions

These are intentionally not the first priority:

- broad overloading
- advanced generics
- traits/impl system
- unsafe system details
- advanced macro system
- JIT
- multi-backend explosion
- premature optimizer complexity
- giant stdlib before language core is stable

---

# Repository Development Priority Order

1. keep build healthy
2. keep grammar and parser honest
3. stabilize AST and sema
4. make VIR meaningful
5. prove runtime contracts
6. prove stdlib basics
7. prove end-to-end compilation
8. evolve tooling
9. prepare for VeyraVM migration
10. implement VM/classfile future

---

# Summary

Veyra currently aims to become a serious compiler-oriented language system with:

- deterministic frontend
- strong AST/sema core
- VIR typed IR
- runtime subsystem
- standard library
- native backend validation
- merged practical tools

But the deeper strategic destination is:

- **VeyraVM**
- **class emitter / class-file generation**
- a **Java-like managed architecture**
- while keeping the **frontend and language core intact**

That means the project is not just building a compiler.

It is building a language core first, so that its execution architecture can grow from native-first validation into a VM-first long-term system.