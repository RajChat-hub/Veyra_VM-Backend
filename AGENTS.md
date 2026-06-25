# AGENTS.md

Project: Veyra VM Backend

This is a large C++ compiler/runtime/VM project.

Architecture:
- include/veyra: public compiler headers
- lib: compiler implementation
  - Lex: tokenizer
  - Parse: parser
  - AST: syntax tree
  - Sema: semantic analysis and type checking
  - VIR: Veyra intermediate representation
  - VVM: Veyra VM bytecode/module backend
  - Backend/Driver/Frontend: compiler orchestration
- runtime: native runtime support library
- vm: standalone VVM loader/interpreter/verifier
- tools: command line tools such as veyrc, veyra-run, veyra-verify, veyra-pack, veyra-objdump
- stdlib: .vey standard library modules
- docs: design documents
- validation-test and test: correctness tests

Rules:
- Do not rewrite the architecture.
- Do not rename public headers or major directories.
- Do not delete large code blocks.
- Do not edit build/ generated files.
- Prefer small build-focused patches.
- Work one target/error group at a time.
- Preserve existing CMake structure.
- Use C++20 if the project is configured for C++20.
- Before editing, inspect docs/ and headers for intended design.
- After editing, run the relevant CMake/Ninja build command.
- Always summarize changed files and why they were changed.

Main goal:
Complete a vertical compiler/VM path:
.vey source -> lexer -> parser -> AST -> sema -> VIR -> VVM module -> VM loader/verifier -> interpreter/runtime execution.
