# Parser Generator

A C++ toolchain for implementing LL(1) parser generators from context-free grammars. This project includes ANTLR-based grammar parsing, LL(1) parse table construction, and code generation capabilities.


## Project Structure

Key directories and files (build configuration artifacts excluded):

* [**`resources/Grammar.g4`**](./resources/Grammar.g4) — ANTLR grammar definition for the grammar parser. **Do not modify the grammar name.**
* [**`app/`**](./app/) — Main parser generator application.
* [**`app/antlr/`**](./app/antlr/) — Generated parser and lexer classes (produced by `make antlr`).
* [**`resources/Calculator.grammar`**](./resources/Calculator.grammar) — Example: calculator grammar definition. **Do not modify the filename.**
* [**`resources/ANTLR.grammar`**](./resources/ANTLR.grammar) — Custom grammar variant. **Do not modify the filename.**
* [**`out/`**](./out/) — Output directory for generated code. **Do not modify** [`out/Makefile`](out/Makefile).

Example directory tree:

```
├── Makefile
├── resources/
│   ├── Grammar.g4
│   ├── Calculator.grammar
│   └── ANTLR.grammar
├── app/
│   ├── antlr/
│   │   ├── GrammarLexer.cpp
│   │   └── GrammarParser.cpp
│   ├── include/
│   │   ├── CodeGenerator.h
│   │   ├── LL1TableBuilder.h
│   │   └── GrammarFileVisitor.h
│   └── src/
│       ├── main.cpp
│       ├── CodeGenerator.cpp
│       ├── LL1TableBuilder.cpp
│       └── GrammarFileVisitor.cpp
└── build/
```

## Requirements

**Required:**

* CMake 3.11 or higher
* GNU GCC 11+ or LLVM Clang 18+
* GNU Make
* [ANTLR 4.13.0+](https://github.com/antlr/antlr4)

**C++ Standard:** C++17 or newer

## Installation & Setup

### Option 1: Using `vcpkg` (Recommended)

For quick, dependency-free ANTLR setup:

```bash
# Install vcpkg (if not already installed)
git clone https://github.com/microsoft/vcpkg.git
cd vcpkg && ./bootstrap-vcpkg.sh

# Install ANTLR4 library
./vcpkg install antlr4

# Display the required CMake toolchain file path
./vcpkg integrate install
```

### Option 2: Using Python Package Manager

To avoid downloading ANTLR JAR files manually:

```bash
# Create and activate a Python virtual environment
python3 -m venv venv
source venv/bin/activate  # on macOS/Linux

# Install ANTLR4 tools
pip install antlr4-tools
```

## Build & Run

### Makefile Targets

| Command               | Description                                           |
|:----------------------|:------------------------------------------------------|
| `make build`          | Configure and build the project (Debug mode)          |
| `make antlr`          | Regenerate parser/lexer classes from ANTLR grammar    |
| `make rebuild`        | Clean, regenerate ANTLR, and rebuild                  |
| `make clean`          | Remove build artifacts and generated files             |
| `make run`            | Execute the parser generator application              |

### Basic Usage

```bash
# Build in Debug mode (default)
make build

# Clean and rebuild
make rebuild

# Run the application
make run
```

### Advanced Build Options

```bash
# Build in Release mode without sanitizers
make CMAKE_BUILD_TYPE=Release BUILD_USE_SANITIZERS=OFF build

# Build in Debug with address sanitizers (default)
make build

# Build with custom vcpkg toolchain
make CMAKE_TOOLCHAIN_FILE="/path/to/vcpkg/scripts/buildsystems/vcpkg.cmake" build
```

## Development Guide

### Code Organization

- **`app/include/`** — Header files for core components:
  - `CodeGenerator.h` — Parser code generation logic
  - `LL1TableBuilder.h` — LL(1) parse table construction
  - `GrammarFileVisitor.h` — Grammar AST traversal
  - `Utils.h` — Utility functions

- **`app/src/`** — Implementation files and entry point:
  - `main.cpp` — Application entry point
  - `CodeGenerator.cpp`, `LL1TableBuilder.cpp`, `GrammarFileVisitor.cpp` — Component implementations

- **`app/antlr/`** — Auto-generated ANTLR classes (do not edit directly)

### Workflow

1. Define or modify grammars in `resources/*.grammar`
2. Regenerate ANTLR parser/lexer if needed: `make antlr`
3. Update parser generator logic in `app/src/`
4. Build and test: `make rebuild && make run`

## Architecture Overview

The parser generator consists of three main components:

1. **Grammar Parser** (ANTLR-based)
   - Reads and parses grammar files
   - Builds an abstract syntax tree (AST)

2. **LL(1) Table Builder**
   - Analyzes grammar rules
   - Computes FIRST and FOLLOW sets
   - Constructs LL(1) parse tables
   - Detects conflicts and ambiguities

3. **Code Generator**
   - Produces parser implementation (typically C++)
   - Generates lexer/tokenizer if required
   - Outputs parse tables in target language format
