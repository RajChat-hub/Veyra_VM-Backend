# Veyra

**Veyra(TM) Programming Language**  
A commercial-grade programming language project by **Rajdeep Chatterjee** under the **SalesAutoMate(TM)** brand.

---

## Overview

**Veyra** is a full language-toolchain project designed and developed under the **SalesAutoMate(TM)** brand as an original programming language ecosystem.  
Its current implementation direction is a structured, industrial-style compiler stack with clear subsystem separation for:

- lexical analysis
- parsing
- AST construction
- semantic analysis
- intermediate representation
- runtime integration
- standard library development
- tooling
- backend integration

Veyra is intended to be a serious language engineering project rather than a toy parser or experimental syntax demo. The project layout, subsystem boundaries, and naming strategy are built to support long-term growth into a complete language platform.

**Author / Vendor:**  
**Rajdeep Chatterjee**  
**SalesAutoMate(TM)**

---

## Project identity

Veyra is not positioned as a scripting shell, transpiler, or loose grammar experiment.  
It is being built as a language platform with a disciplined architecture and a vendor-owned identity.

Core identity goals of Veyra include:

- original branded language under **SalesAutoMate(TM)**
- clean frontend pipeline
- deterministic grammar and parser design
- sema-friendly AST model
- explicit type-oriented language design
- strong project layout for future scaling
- custom runtime and standard library ownership
- long-term evolution into a larger execution ecosystem

---

## Current architecture direction

At the current stage, Veyra is structured around a classic compiled-language pipeline:

1. **Lex**  
   Tokenization and literal parsing.

2. **AST**  
   Strong typed tree nodes for declarations, statements, expressions, modules, attributes, and types.

3. **Parse**  
   Recursive-descent / precedence-based parsing according to the Veyra grammar.

4. **Sema**  
   Symbol resolution, type checking, constraints, builtins, and diagnostics.

5. **VIR**  
   A Veyra-owned intermediate representation designed to sit between frontend semantics and backend execution/code generation.

6. **Frontend / Driver**  
   Invocation handling, actions, compilation setup, job orchestration, and tool behavior.

7. **Runtime**  
   ABI, heap, panic, reflection, runtime startup/shutdown, allocation, strings, IO, math, and time services.

8. **Stdlib**  
   Core `.vey` language library files, system modules, and collections.

9. **Backend bridge**  
   LLVM and Clang interop layers for the current compiler-oriented architecture.

---

## Important future direction

A major long-term design decision for Veyra is this:

> **After some later milestones, the backend direction of Veyra is planned to shift from the current native-compiler-oriented path into a VM-style architecture.**

That means the long-term architecture is intended to evolve toward:

- a dedicated **VeyraVM**
- a **class emitter**
- a **class file generator**
- a portable execution model
- a backend architecture conceptually closer to **Java-style VM/class-file systems**

### Important clarification

This does **not** mean the frontend work is temporary or disposable.

The plan is that the **frontend remains intact end-to-end**, including:

- lexer
- parser
- AST
- semantic analysis
- diagnostics
- language structure
- standard library language surface
- toolchain command model

In other words:

- the **frontend investment stays**
- the **language design stays**
- the **tooling philosophy stays**
- the **backend strategy evolves**

So the current compiler-stack architecture is a valid and useful foundation, but the eventual execution model is expected to move toward a **VeyraVM + class-based emitted format**.

This is a strategic evolution, not a restart.

---

## Language goals

Veyra is being designed with the following broad goals:

- readable, disciplined syntax
- explicit language structure
- deterministic parsing
- strong AST mapping
- semantically clean declarations and expressions
- backend-friendly IR lowering
- runtime ownership under the Veyra platform
- future VM portability
- long-term commercial identity under **SalesAutoMate(TM)**

The current grammar direction emphasizes:

- brace-based blocks
- semicolon termination
- explicit declarations
- function-driven module code
- structured control flow
- typed declarations
- compiler-friendly semantics

---

## Repository structure

```text
Veyra/
├── README.md
├── LICENSE
├── COPYING
├── CHANGELOG.md
├── ROADMAP.md
├── SECURITY.md
├── VERSION
├── CMakeLists.txt
├── .gitignore
│
├── cmake/
│   ├── VeyraBuildTypes.cmake
│   ├── VeyraCompilerOptions.cmake
│   ├── VeyraLLVMConfig.cmake
│   ├── VeyraClangConfig.cmake
│   ├── VeyraInstall.cmake
│   └── modules/
│       ├── AddVeyraLibrary.cmake
│       ├── AddVeyraTool.cmake
│       ├── VeyraDetectPlatform.cmake
│       └── VeyraTesting.cmake
│
├── docs/
│   ├── architecture_overview.md
│   ├── language_overview.md
│   ├── parser_design.md
│   ├── sema_design.md
│   ├── vir_design.md
│   ├── llvm_bridge.md
│   ├── runtime_model.md
│   ├── stdlib_design.md
│   ├── diagnostics.md
│   ├── driver_design.md
│   └── roadmap_v1.md
│
├── include/
│   └── veyra/
│       ├── Basic/
│       ├── Lex/
│       ├── AST/
│       ├── Parse/
│       ├── Sema/
│       ├── VIR/
│       ├── Frontend/
│       ├── LLVMBridge/
│       ├── ClangInterop/
│       ├── Driver/
│       ├── Runtime/
│       └── Stdlib/
│
├── lib/
│   ├── Basic/
│   ├── Lex/
│   ├── AST/
│   ├── Parse/
│   ├── Sema/
│   ├── VIR/
│   ├── Frontend/
│   ├── LLVMBridge/
│   ├── ClangInterop/
│   ├── Driver/
│   └── Runtime/
│
├── runtime/
│   ├── crt/
│   ├── memory/
│   ├── core/
│   └── include/
│       └── veyra_runtime/
│
├── stdlib/
│   ├── core/
│   ├── sys/
│   ├── collections/
│   └── build/
│
├── tools/
│   ├── veyra/
│   ├── veyrc/
│   ├── veyra-format/
│   ├── veyra-doc/
│   └── veyra-lsp/
│
├── test/
├── unittests/
├── validation-test/
├── benchmark/
├── utils/
└── third_party/
Subsystem summary
Basic
Foundational project utilities such as:
versioning
configuration
platform helpers
diagnostics
source locations
source management
string references
memory and filesystem helpers
generic error support
Lex
The lexical stage of the Veyra frontend:
token definitions
token kinds
lexer logic
literal parsing
AST
Core tree model of the language:
declarations
expressions
statements
types
modules
attributes
visitors
AST printing
Parse
Parsing subsystem for Veyra grammar:
parser entry points
parse context
scope handling
decl parsing
stmt parsing
expr parsing
type parsing
Sema
Semantic analysis layer:
symbol tables
name lookup
type checking
builtins
constraint reasoning
semantic diagnostics
resolver logic
VIR
Veyra intermediate representation:
module
function
block
instruction
value
type
builder
printer
verifier
lowering hooks
Frontend
High-level compiler orchestration:
compiler invocation
frontend options
actions
contexts
pipeline control
LLVMBridge
Current backend-facing integration for LLVM-oriented workflows.
ClangInterop
C/Clang ecosystem interoperability support.
Driver
Compilation job model, toolchain behavior, output mapping, and top-level command driving.
Runtime
Veyra-owned runtime services including:
ABI contracts
heap management
reflection
panic model
startup/shutdown
allocation
arenas
strings
IO
math
time
Stdlib
Language-level .vey modules forming the standard library surface.
Current standard library layout
The repository includes early standard library organization such as:
stdlib/core/
Core language modules, such as:
prelude.vey
option.vey
result.vey
string.vey
array.vey
math.vey
stdlib/sys/
System-facing modules, such as:
io.vey
fs.vey
env.vey
os.vey planned / supported direction
stdlib/collections/
Collection-oriented modules, such as:
vec.vey
map.vey
set.vey
Runtime model
The runtime is not treated as an afterthought.
It is a first-class part of the language platform.
The Veyra runtime layer currently covers:
CRT entry flow
startup and shutdown sequencing
allocation system
arena management
string runtime support
panic transport and reporting
IO helpers
math helpers
time helpers
stable C ABI surface in runtime/include/veyra_runtime/
This gives generated code and future execution layers a controlled platform surface owned by the Veyra project itself.
Tooling direction
The tool layer is designed to support a real language workflow rather than a single monolithic binary.
The project has tooling space for:
compiler driver behavior
formatting behavior
documentation generation
language-service features
merged command behavior where needed
The tool strategy may be simplified over time into fewer top-level executables while retaining multiple functional modes internally.
Build system
Veyra uses CMake as its build system foundation.
The project is intended to support:
out-of-source builds
library + tool targets
runtime compilation
stdlib packaging
LLVM integration
Clang interop integration
future expansion without fragile manual source tracking
The root build strategy is designed to scale as new files are added across subsystems.
Design philosophy
Veyra is being built with a philosophy of:
strong ownership
clear subsystem boundaries
language seriousness
future scalability
implementation discipline
branded originality
This project is meant to grow as an ecosystem, not merely as a syntax demo.
That includes:
compiler infrastructure
runtime infrastructure
standard library infrastructure
tool infrastructure
future VM infrastructure
Long-term evolution path
The long-term evolution path of Veyra can be summarized like this:
Phase 1
Frontend-first compiled architecture:
grammar lock
lexer
parser
AST
sema
VIR
runtime
stdlib
tooling
LLVM-oriented backend bridge
Phase 2
Execution model transition planning:
stabilization of frontend semantics
IR strategy refinement
bytecode or VM-oriented lowering design
class emission model design
class-file container design
Phase 3
VM-era Veyra:
VeyraVM
class emitter
class file generator
portable runtime execution layer
Java-style backend philosophy, but under Veyra’s own architecture and brand identity
Key principle
The frontend stays intact.
That is one of the most important architectural decisions in this project.
Ownership and brand
Veyra(TM) is part of the broader SalesAutoMate(TM) project identity and ecosystem vision.
This project reflects:
the language engineering direction of Rajdeep Chatterjee
the branding and platform ownership of SalesAutoMate(TM)
a long-term intent to build original compiler/runtime/VM technology under that identity
Status
Current status can be described as:
strong structural project foundation in place
large subsystem layout established
runtime section established
standard library layout established
tool layout being unified
backend direction currently compiler-oriented
long-term backend direction planned toward VM/class-file architecture
This means Veyra is already beyond the stage of a loose idea and is now an organized language-system codebase.
Why this project exists
Veyra exists because building an original language platform is more valuable than merely wrapping an existing one.
This project is about creating:
a language
a runtime
a standard library
a compiler/toolchain
and eventually a VM ecosystem
all under one coherent brand and architecture.
License
See:
LICENSE
COPYING
for licensing terms and project distribution details.
Security
See SECURITY.md for the project’s security and reporting policy.
Changelog
See CHANGELOG.md for tracked changes across versions and milestones.
Roadmap
See:
ROADMAP.md
docs/roadmap_v1.md
for planned subsystem milestones and evolution goals.
Author
Rajdeep Chatterjee
SalesAutoMate(TM)
Final note
Veyra is a serious long-horizon language project.
Its current compiler-oriented structure is intentional.
Its future VM/class-file evolution is also intentional.
The frontend is the permanent spine of the language.
The backend is where strategic evolution will happen.
That is the core long-term architectural story of Veyra(TM).