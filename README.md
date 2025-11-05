# TaskForge

A powerful cross-platform desktop script manager built with Qt6 and C++17. TaskForge helps you organize, manage, and execute scripts efficiently with a modern GUI.

## Features

- **Multi-Language Support**: Execute Shell, Python, Ansible, Node.js, and JavaScript scripts
- **Three-Way Script Creation**:
  - Direct command execution
  - Import existing script files
  - Create scripts in the built-in editor
- **Parameter System**: Extract and inject parameters with `${placeholder}` syntax
- **Event Triggering**: Auto-run scripts on startup, intervals, network events, and system events
- **ANSI Color Support**: Full ANSI escape sequence rendering in output
- **Theme System**: Light and dark mode with system detection
- **Async Execution**: Non-blocking script execution with live output streaming
- **Script Queuing**: Queue multiple executions, run different scripts concurrently

## Requirements

- Qt6 (6.2 or higher)
- CMake (3.16 or higher)
- C++17 compatible compiler
- macOS 10.15+, Windows 10+, or Linux

## Installation

### macOS

```bash
brew install qt6 cmake
```

### Linux (Ubuntu/Debian)

```bash
sudo apt-get update
sudo apt-get install -y qt6-base-dev qt6-declarative-dev cmake build-essential
```

### Windows

Download and install:
- [Qt6](https://www.qt.io/download)
- [CMake](https://cmake.org/download/)

## Building

```bash
# Clone the repository
git clone <repository-url>
cd taskforge

# Build the application
make build

# Run the application
make run
```

## Development

```bash
# Clean build artifacts
make clean

# Build in debug mode
make debug

# Run tests
make test

# Check project health
make health
```

## Creating a Release

```bash
# Build packages and push to GitLab
make release

# Or manually:
# 1. Build packages for current platform
make build-packages

# 2. Create tag and push to GitLab
make push-tag
```

The release process will:
1. Build platform-specific packages (DMG/PKG for macOS, MSI/EXE for Windows)
2. Create a Git tag for the current version
3. Push the tag to GitLab (triggers CI/CD pipeline)
4. Increment the version number automatically

## Architecture

TaskForge uses a clean architecture with:
- **QML UI Layer**: Modern, themed interface
- **C++ Core Layer**: Business logic and services
- **Process Execution Layer**: Multi-language script execution
- **Event-Triggering Layer**: Automated script execution
- **Data Layer**: SQLite database with ORM

## Version

Current version: **0.0.71**

## License

Copyright © 2024 RedDeer Technologies
