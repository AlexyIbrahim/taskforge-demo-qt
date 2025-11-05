# TaskForge Qt C++ - Makefile
# Cross-platform Qt6-based desktop script manager

.PHONY: help build clean install release-gh release-glab setup-frameworks test run debug health build-packages upload-release upload-release-glab increment-version switch-gitlab-ssh-key switch-default-ssh-key build-cross-platform build-docker push-tag-gh push-tag-glab

# Version management
CURRENT_VERSION := $(shell grep 'APP_VERSION "' src/core/app/version.h | sed 's/.*"\(.*\)".*/\1/')
CURRENT_PATCH := $(shell grep APP_VERSION_PATCH src/core/app/version.h | cut -d' ' -f3)
NEXT_PATCH := $(shell expr $(CURRENT_PATCH) + 1)
NEXT_VERSION := 0.0.$(NEXT_PATCH)

# OS Detection for cross-platform compatibility
ifeq ($(OS),Windows_NT)
    DETECTED_OS := Windows
    CMAKE_CMD = cmake
    MAKE_CMD = cmake --build .
    GREEN := 
    YELLOW := 
    RED := 
    NC := 
    BOLD := 
else
    UNAME_S := $(shell uname -s)
    ifeq ($(UNAME_S),Linux)
        DETECTED_OS := Linux
        CMAKE_CMD = cmake
        MAKE_CMD = cmake --build . -j$(shell nproc)
    endif
    ifeq ($(UNAME_S),Darwin)
        DETECTED_OS := macOS
        CMAKE_CMD = cmake
        MAKE_CMD = cmake --build . -j$(shell sysctl -n hw.ncpu)
    endif
    GREEN := \033[0;32m
    YELLOW := \033[1;33m
    RED := \033[0;31m
    NC := \033[0m
    BOLD := \033[1m
endif

build-cross-platform: ## Build packages for all platforms using CI/CD
	@echo "$(YELLOW)🌍 Triggering cross-platform build via CI/CD...$(NC)"
	@echo "$(BOLD)📋 This will build for macOS, Windows, and Linux$(NC)"
	@echo ""
	@echo "$(YELLOW)Choose CI/CD platform:$(NC)"
	@echo "1) GitHub Actions"
	@echo "2) GitLab CI/CD"
	@echo "3) Docker (local)"
	@read -p "Enter choice (1-3): " choice; \
	case $$choice in \
		1) \
			read -p "Enter version to build (default: $(CURRENT_VERSION)): " version; \
			version=$${version:-$(CURRENT_VERSION)}; \
			echo "Building version: $$version"; \
			gh workflow run build-release.yml -f version="$$version" -f release_type="draft"; \
			echo "$(GREEN)✅ GitHub Actions build triggered!$(NC)"; \
			echo "$(YELLOW)📱 Check GitHub Actions tab for progress$(NC)"; \
			;; \
		2) \
			echo "$(YELLOW)Choose GitLab deployment:$(NC)"; \
			echo "a) Deploy to master (continuous deployment)"; \
			echo "b) Create tagged release"; \
			read -p "Enter choice (a/b): " gl_choice; \
			case $$gl_choice in \
				a) \
					echo "$(YELLOW)🚀 Deploying to master...$(NC)"; \
					git push origin master; \
					echo "$(GREEN)✅ GitLab CI/CD master deployment triggered!$(NC)"; \
					echo "$(YELLOW)📱 Check GitLab CI/CD tab for progress$(NC)"; \
					;; \
				b) \
					read -p "Enter version to build (default: $(CURRENT_VERSION)): " version; \
					version=$${version:-$(CURRENT_VERSION)}; \
					echo "Building version: $$version"; \
					git tag v$$version; \
					git push origin v$$version; \
					echo "$(GREEN)✅ GitLab CI/CD release triggered!$(NC)"; \
					echo "$(YELLOW)📱 Check GitLab CI/CD tab for progress$(NC)"; \
					;; \
				*) \
					echo "$(RED)❌ Invalid choice$(NC)"; \
					exit 1; \
					;; \
			esac; \
			;; \
		3) \
			echo "$(YELLOW)🐳 Building with Docker...$(NC)"; \
			make build-docker; \
			;; \
		*) \
			echo "$(RED)❌ Invalid choice$(NC)"; \
			exit 1; \
			;; \
	esac

build-docker: ## Build packages using Docker (local)
	@echo "$(YELLOW)🐳 Building cross-platform packages with Docker...$(NC)"
	@echo "$(BOLD)📋 This will build Windows and Linux packages locally$(NC)"
	@echo ""
	@echo "$(YELLOW)Building Linux AppImage...$(NC)"
	@docker run --rm -v $(PWD):/workspace ubuntu:22.04 bash -c " \
		apt-get update && apt-get install -y qt6-base-dev qt6-declarative-dev qt6-tools-dev cmake build-essential && \
		cd /workspace && mkdir -p build && cd build && \
		cmake .. -DCMAKE_BUILD_TYPE=Release && \
		cmake --build . -j\$$(nproc) && \
		chmod +x scripts/*.sh && \
		./scripts/create_appimage.sh $(CURRENT_VERSION) && \
		./scripts/create_deb.sh $(CURRENT_VERSION)"
	@echo "$(GREEN)✅ Linux packages created!$(NC)"
	@echo "$(YELLOW)📁 Check build/ directory for AppImage and DEB files$(NC)"

# Default target
help: ## Show this help message
ifeq ($(OS),Windows_NT)
	@echo "TaskForge Qt C++ - Available Commands"
	@echo "Detected OS: Windows"
	@echo ""
	@echo "Development:"
	@echo "  build             Build the application"
	@echo "  run               Run the application"
	@echo "  debug             Build and run in debug mode"
	@echo "  clean             Clean build artifacts"
	@echo "  install           Install dependencies (Qt6)"
	@echo ""
	@echo "Release:"
	@echo "  release-gh        Create GitHub release (build locally + push)"
	@echo "  release-glab      Create GitLab release (Linux build on CI)"
	@echo "  push-tag-gh       Create tag, push to GitHub, and increment version"
	@echo "  push-tag-glab     Create tag, push to public GitLab, and trigger CI/CD"
	@echo "  build-packages    Build packages for current platform"
	@echo "  upload-release    Prepare release files (GitLab CI/CD handles upload)"
	@echo "  increment-version Increment version number"
	@echo "  switch-gitlab-ssh-key Switch to default SSH key for GitLab"
	@echo "  setup-frameworks  Download Sparkle/WinSparkle frameworks"
	@echo ""
	@echo "Utilities:"
	@echo "  test              Run tests"
	@echo "  health            Check project health"
else
	@echo "$(BOLD)TaskForge Qt C++ - Available Commands$(NC)"
	@echo "🖥️  Detected OS: $(shell uname -s)"
	@echo ""
	@echo "$(BOLD)Development:$(NC)"
	@echo "  $(GREEN)build$(NC)             Build the application"
	@echo "  $(GREEN)run$(NC)               Run the application"
	@echo "  $(GREEN)debug$(NC)             Build and run in debug mode"
	@echo "  $(GREEN)clean$(NC)             Clean build artifacts"
	@echo "  $(GREEN)install$(NC)            Install dependencies (Qt6)"
	@echo ""
	@echo "$(BOLD)Release:$(NC)"
	@echo "  $(GREEN)release-gh$(NC)        Create GitHub release (build locally + push)"
	@echo "  $(GREEN)release-glab$(NC)      Create GitLab release (Linux build on CI)"
	@echo "  $(GREEN)push-tag-gh$(NC)       Create tag, push to GitHub, and increment version"
	@echo "  $(GREEN)push-tag-glab$(NC)     Create tag, push to public GitLab, and trigger CI/CD"
	@echo "  $(GREEN)build-packages$(NC)     Build packages for current platform"
	@echo "  $(GREEN)upload-release$(NC)     Prepare release files (GitLab CI/CD handles upload)"
	@echo "  $(GREEN)increment-version$(NC)   Increment version number"
	@echo "  $(GREEN)switch-gitlab-ssh-key$(NC) Switch to default SSH key for GitLab"
	@echo "  $(GREEN)setup-frameworks$(NC)   Download Sparkle/WinSparkle frameworks"
	@echo ""
	@echo "$(BOLD)Utilities:$(NC)"
	@echo "  $(GREEN)test$(NC)              Run tests"
	@echo "  $(GREEN)health$(NC)            Check project health"
endif

## Development Commands

build: ## Build the application
ifeq ($(OS),Windows_NT)
	@echo "Building TaskForge..."
	@if not exist "build" mkdir build
	@cd build && $(CMAKE_CMD) .. -DCMAKE_BUILD_TYPE=Release
	@cd build && $(MAKE_CMD)
	@echo "Build completed successfully!"
else
	@echo "$(YELLOW)🏗️  Building TaskForge...$(NC)"
	@mkdir -p build
	@cd build && $(CMAKE_CMD) .. -DCMAKE_BUILD_TYPE=Release
	@cd build && $(MAKE_CMD)
	@echo "$(GREEN)✅ Build completed successfully!$(NC)"
endif

debug: ## Build and run in debug mode
ifeq ($(OS),Windows_NT)
	@echo "Building TaskForge in debug mode..."
	@if not exist "build" mkdir build
	@cd build && $(CMAKE_CMD) .. -DCMAKE_BUILD_TYPE=Debug
	@cd build && $(MAKE_CMD)
	@echo "Starting TaskForge..."
	@cd build && ./TaskForge.exe
else
	@echo "$(YELLOW)🐛 Building TaskForge in debug mode...$(NC)"
	@mkdir -p build
	@cd build && $(CMAKE_CMD) .. -DCMAKE_BUILD_TYPE=Debug
	@cd build && $(MAKE_CMD)
	@echo "$(YELLOW)🚀 Starting TaskForge...$(NC)"
ifeq ($(UNAME_S),Darwin)
	@cd build && open bin/TaskForge.app
else
	@cd build && ./TaskForge
endif
endif

run: ## Run the application
ifeq ($(OS),Windows_NT)
	@echo "Starting TaskForge..."
	@cd build && ./TaskForge.exe
else
	@echo "$(YELLOW)🚀 Starting TaskForge...$(NC)"
ifeq ($(UNAME_S),Darwin)
	@cd build && open bin/TaskForge.app
else
	@cd build && ./TaskForge
endif
endif

clean: ## Clean build artifacts
ifeq ($(OS),Windows_NT)
	@echo "Cleaning build artifacts..."
	@if exist "build" rmdir /s /q build
	@echo "Clean completed!"
else
	@echo "$(YELLOW)🧹 Cleaning build artifacts...$(NC)"
	@rm -rf build
	@echo "$(GREEN)✅ Clean completed!$(NC)"
endif

install: ## Install dependencies (Qt6)
ifeq ($(OS),Windows_NT)
	@echo "Installing Qt6 dependencies..."
	@echo "Please install Qt6 from https://www.qt.io/download"
	@echo "Make sure CMake is installed and in PATH"
else
	@echo "$(YELLOW)📦 Installing Qt6 dependencies...$(NC)"
ifeq ($(UNAME_S),Darwin)
	@echo "Installing Qt6 via Homebrew..."
	@brew install qt6 cmake
else
	@echo "Installing Qt6 via package manager..."
	@sudo apt-get update && sudo apt-get install -y qt6-base-dev qt6-declarative-dev cmake build-essential
endif
	@echo "$(GREEN)✅ Dependencies installed!$(NC)"
endif

## Release Commands

setup-frameworks: ## Download Sparkle/WinSparkle frameworks
ifeq ($(OS),Windows_NT)
	@echo "Setting up frameworks for Windows..."
	@scripts\setup_frameworks.sh
	@echo "Frameworks setup completed!"
else
	@echo "$(YELLOW)🔧 Setting up frameworks...$(NC)"
	@chmod +x scripts/setup_frameworks.sh
	@./scripts/setup_frameworks.sh
	@echo "$(GREEN)✅ Frameworks setup completed!$(NC)"
endif

release-gh: build-packages push-tag-gh ## Create GitHub release (build locally + push to GitHub)
	@echo "$(GREEN)🎉 GitHub release v$(CURRENT_VERSION) completed successfully!$(NC)"
	@echo "$(BOLD)📋 Next version will be: $(YELLOW)$(NEXT_VERSION)$(NC)"

release-glab: switch-gitlab-ssh-key setup-frameworks build-packages upload-release-glab switch-default-ssh-key increment-version ## Create GitLab release (build macOS locally + upload to public GitLab)
	@echo "$(GREEN)🎉 GitLab release v$(CURRENT_VERSION) completed successfully!$(NC)"
	@echo "$(BOLD)📋 Next version will be: $(YELLOW)$(NEXT_VERSION)$(NC)"
	@echo "$(YELLOW)🔗 View release: https://gitlab.com/reddeer-tech/taskforge/-/releases/v$(CURRENT_VERSION)$(NC)"

# GitHub release (commented out - using GitLab now)
# github-release: switch-ssh-key switch-github-user setup-frameworks build-packages upload-release-github increment-version ## Create complete release for GitHub
#	@echo "$(GREEN)🎉 Release v$(CURRENT_VERSION) completed successfully!$(NC)"
#	@echo "$(BOLD)📋 Next version will be: $(YELLOW)$(NEXT_VERSION)$(NC)"

build-packages: ## Build packages for all platforms
ifeq ($(OS),Windows_NT)
	@echo "$(YELLOW)🏗️  Building packages for Windows...$(NC)"
	@mkdir -p installers
	@cd build && cmake --build . --config Release
	@chmod +x scripts/*.sh
	@./scripts/create_zip.sh $(CURRENT_VERSION)
	@./scripts/create_msi.sh $(CURRENT_VERSION)
	@./scripts/create_exe.sh $(CURRENT_VERSION)
	@echo "$(GREEN)✅ Windows packages created$(NC)"
else
	@echo "$(YELLOW)🏗️  Building packages for macOS...$(NC)"
	@mkdir -p installers
	@cd build && cmake .. -DCMAKE_BUILD_TYPE=Release
	@cd build && cmake --build . -j$(shell sysctl -n hw.ncpu)
	@chmod +x scripts/*.sh
	@./scripts/create_dmg.sh $(CURRENT_VERSION)
	@./scripts/create_pkg.sh $(CURRENT_VERSION)
	@echo "$(GREEN)✅ macOS packages created$(NC)"
endif

upload-release-glab: ## Upload macOS packages to GitLab release
	@echo "$(YELLOW)📤 Uploading macOS release to public GitLab...$(NC)"
	@cd ../taskforge-release-glab; \
	echo "$(YELLOW)🏷️  Creating tag v$(CURRENT_VERSION)...$(NC)"; \
	git tag v$(CURRENT_VERSION) 2>/dev/null || echo "$(YELLOW)⚠️  Tag already exists$(NC)"; \
	git push origin master || git push origin main; \
	git push origin v$(CURRENT_VERSION) 2>/dev/null || echo "$(YELLOW)⚠️  Tag already pushed$(NC)"; \
	cd ../qt; \
	echo "$(YELLOW)🔧 Generating appcast files...$(NC)"; \
	chmod +x scripts/generate_appcast.sh; \
	scripts/generate_appcast.sh $(CURRENT_VERSION); \
	echo "$(YELLOW)📦 Creating GitLab release...$(NC)"; \
	glab release create v$(CURRENT_VERSION) \
		--repo reddeer-tech/taskforge \
		--name "TaskForge v$(CURRENT_VERSION)" \
		--notes "TaskForge v$(CURRENT_VERSION) - Cross-platform script manager\n\n## macOS Downloads\n- DMG installer (recommended)\n- PKG installer\n\n## Auto-Update Support\nThis release includes signed appcast feeds for automatic updates.\n\nLinux packages will be built automatically by CI/CD." \
		build/TaskForge-$(CURRENT_VERSION)-macos.dmg \
		build/TaskForge-$(CURRENT_VERSION)-macos.pkg \
		build/appcast-macos.xml \
		build/release-notes-$(CURRENT_VERSION).html || echo "$(YELLOW)⚠️  Release may already exist$(NC)"
	@echo "$(GREEN)✅ Release uploaded to GitLab!$(NC)"

upload-release: ## Upload release files to GitHub/GitLab (CI/CD will handle release creation)
	@echo "$(YELLOW)📤 Note: Files will be uploaded automatically by CI/CD when tag is pushed$(NC)"
	@echo "$(YELLOW)📋 Use 'make push-tag-gh' for GitHub or 'make push-tag-glab' for GitLab$(NC)"
	@echo "$(GREEN)✅ Release files are ready for CI/CD upload$(NC)"

# GitHub release upload (commented out - using GitLab now)
# upload-release-github: ## Upload release to GitHub
# ifeq ($(OS),Windows_NT)
# 	@echo "$(YELLOW)📤 Uploading Windows release to GitHub...$(NC)"
# 	@cd build/Release && 7z a ../../installers/TaskForge-$(CURRENT_VERSION)-windows.zip TaskForge.exe
# 	@cd build && ./scripts/create_msi.sh $(CURRENT_VERSION)
# 	@gh release create v$(CURRENT_VERSION) \
# 		--title "TaskForge v$(CURRENT_VERSION)" \
# 		--notes "Release v$(CURRENT_VERSION) - Cross-platform script manager" \
# 		installers/TaskForge-$(CURRENT_VERSION)-windows.zip \
# 		TaskForge-$(CURRENT_VERSION)-windows.msi
# else
# 	@echo "$(YELLOW)📤 Uploading macOS release to GitHub...$(NC)"
# 	@gh release create v$(CURRENT_VERSION) \
# 		--title "TaskForge v$(CURRENT_VERSION)" \
# 		--notes "Release v$(CURRENT_VERSION) - Cross-platform script manager" \
# 		build/TaskForge-$(CURRENT_VERSION)-macos.dmg \
# 		build/TaskForge-$(CURRENT_VERSION)-macos.pkg
# endif
# 	@echo "$(GREEN)✅ Release uploaded to GitHub!$(NC)"

push-tag-gh: switch-gitlab-ssh-key ## Create tag from current version, push to GitHub, and increment version
	@echo "$(YELLOW)🚀 Creating GitHub release v$(CURRENT_VERSION)...$(NC)"
	@echo "$(BOLD)📋 This will:$(NC)"
	@echo "  1. Create tag v$(CURRENT_VERSION)"
	@echo "  2. Push tag to GitHub (triggers CI/CD pipeline)"
	@echo "  3. Increment version to $(NEXT_VERSION)"
	@echo ""
	@read -p "Continue? (y/N): " confirm; \
	if [ "$$confirm" = "y" ] || [ "$$confirm" = "Y" ]; then \
		echo "$(YELLOW)🏷️  Creating tag v$(CURRENT_VERSION)...$(NC)"; \
		git tag v$(CURRENT_VERSION); \
		echo "$(YELLOW)📤 Pushing to GitHub...$(NC)"; \
		if git remote | grep -q "^github$$"; then \
			GITHUB_REMOTE=github; \
		else \
			GITHUB_REMOTE=origin; \
		fi; \
		git push $$GITHUB_REMOTE master || git push $$GITHUB_REMOTE main; \
		git push $$GITHUB_REMOTE v$(CURRENT_VERSION); \
		echo "$(GREEN)✅ Release v$(CURRENT_VERSION) pushed to GitHub!$(NC)"; \
		echo "$(YELLOW)📈 Incrementing version to $(NEXT_VERSION)...$(NC)"; \
		sed -i '' 's/#define APP_VERSION_PATCH $(CURRENT_PATCH)/#define APP_VERSION_PATCH $(NEXT_PATCH)/' src/core/app/version.h; \
		sed -i '' 's/#define APP_VERSION "$(CURRENT_VERSION)"/#define APP_VERSION "$(NEXT_VERSION)"/' src/core/app/version.h; \
		sed -i '' 's/project(TaskForge VERSION $(CURRENT_VERSION)/project(TaskForge VERSION $(NEXT_VERSION)/' CMakeLists.txt; \
		git add src/core/app/version.h CMakeLists.txt; \
		git commit -m "Bump version to $(NEXT_VERSION)"; \
		git push $$GITHUB_REMOTE master || git push $$GITHUB_REMOTE main; \
		echo "$(GREEN)✅ Version incremented to $(NEXT_VERSION)$(NC)"; \
		echo ""; \
		echo "$(BOLD)🎉 Release v$(CURRENT_VERSION) completed!$(NC)"; \
		echo "$(YELLOW)📋 Next version will be: $(NEXT_VERSION)$(NC)"; \
		echo "$(YELLOW)📱 Check GitHub Actions for build progress$(NC)"; \
	else \
		echo "$(RED)❌ Release cancelled$(NC)"; \
	fi

push-tag-glab: switch-gitlab-ssh-key ## Create tag and push to public GitLab (triggers CI/CD pipeline)
	@echo "$(YELLOW)🚀 Creating GitLab public release v$(CURRENT_VERSION)...$(NC)"
	@echo "$(BOLD)📋 This will:$(NC)"
	@echo "  1. Create tag v$(CURRENT_VERSION) in public GitLab repo"
	@echo "  2. Push tag to public GitLab (triggers CI/CD to build from private repo)"
	@echo "  3. CI/CD will clone from private repo and create release"
	@echo ""
	@echo "$(YELLOW)🏷️  Switching to taskforge-release-glab directory...$(NC)"
	@cd ../taskforge-release-glab; \
	echo "$(YELLOW)🏷️  Creating tag v$(CURRENT_VERSION)...$(NC)"; \
	git tag v$(CURRENT_VERSION) 2>/dev/null || echo "$(YELLOW)⚠️  Tag already exists$(NC)"; \
	echo "$(YELLOW)📤 Pushing to public GitLab...$(NC)"; \
	git push origin master || git push origin main; \
	git push origin v$(CURRENT_VERSION); \
	echo "$(GREEN)✅ Tag v$(CURRENT_VERSION) pushed to public GitLab!$(NC)"; \
	echo "$(YELLOW)📱 Check GitLab CI/CD pipeline at: https://gitlab.com/reddeer-tech/taskforge/-/pipelines$(NC)"; \
	echo "$(YELLOW)📦 Pipeline will build from private repo and create release$(NC)"; \
	cd ../qt; \
	echo ""; \
	echo "$(BOLD)🎉 GitLab release v$(CURRENT_VERSION) triggered!$(NC)"

increment-version: ## Increment version number
	@echo "$(YELLOW)📈 Incrementing version from $(CURRENT_VERSION) to $(NEXT_VERSION)...$(NC)"
	@sed -i '' 's/#define APP_VERSION_PATCH $(CURRENT_PATCH)/#define APP_VERSION_PATCH $(NEXT_PATCH)/' src/core/app/version.h
	@sed -i '' 's/#define APP_VERSION "$(CURRENT_VERSION)"/#define APP_VERSION "$(NEXT_VERSION)"/' src/core/app/version.h
	@sed -i '' 's/project(TaskForge VERSION $(CURRENT_VERSION)/project(TaskForge VERSION $(NEXT_VERSION)/' CMakeLists.txt
	@git add src/core/app/version.h CMakeLists.txt
	@git commit -m "Bump version to $(NEXT_VERSION)"
	@git push origin master || git push origin main
	@echo "$(GREEN)✅ Version incremented to $(NEXT_VERSION) and pushed to private repo$(NC)"

switch-gitlab-ssh-key: ## Switch to reddeer SSH key for public GitLab
ifeq ($(OS),Windows_NT)
	@echo "Switching to reddeer SSH key for GitLab..."
	@skm use reddeer
	@echo "✅ SSH key switched to reddeer (GitLab)"
else
	@echo "$(YELLOW)🔑 Switching to reddeer SSH key for public GitLab...$(NC)"
	@skm use reddeer
	@echo "$(GREEN)✅ SSH key switched to reddeer (public GitLab)$(NC)"
endif

switch-default-ssh-key: ## Switch back to default SSH key for private GitLab
ifeq ($(OS),Windows_NT)
	@echo "Switching back to default SSH key..."
	@skm use default
	@echo "✅ SSH key switched to default"
else
	@echo "$(YELLOW)🔑 Switching back to default SSH key for private GitLab...$(NC)"
	@skm use default
	@echo "$(GREEN)✅ SSH key switched to default (private GitLab)$(NC)"
endif

# GitHub SSH key (commented out - using GitLab now)
# switch-ssh-key: ## Switch to reddeer SSH key
# ifeq ($(OS),Windows_NT)
# 	@echo "Switching to reddeer SSH key..."
# 	@skm use reddeer
# 	@echo "✅ SSH key switched to reddeer"
# else
# 	@echo "$(YELLOW)🔑 Switching to reddeer SSH key...$(NC)"
# 	@skm use reddeer
# 	@echo "$(GREEN)✅ SSH key switched to reddeer$(NC)"
# endif

# GitHub user switch (commented out - using GitLab now)
# switch-github-user: ## Switch to reddeer-tech GitHub user
# ifeq ($(OS),Windows_NT)
# 	@echo "Switching to reddeer-tech GitHub user..."
# 	@unset GITHUB_TOKEN && gh auth switch --user reddeer-tech
# 	@echo "✅ GitHub user switched to reddeer-tech"
# else
# 	@echo "$(YELLOW)👤 Switching to reddeer-tech GitHub user...$(NC)"
# 	@unset GITHUB_TOKEN && gh auth switch --user reddeer-tech
# 	@echo "$(GREEN)✅ GitHub user switched to reddeer-tech$(NC)"
# endif

## Testing Commands

test: ## Run tests
ifeq ($(OS),Windows_NT)
	@echo "Running tests..."
	@cd build && ctest
else
	@echo "$(YELLOW)🧪 Running tests...$(NC)"
	@cd build && ctest
endif

## Utility Commands

health: ## Check project health
ifeq ($(OS),Windows_NT)
	@echo "TaskForge Health Check"
	@echo ""
	@echo "Project Information:"
	@echo "  Name: TaskForge"
	@echo "  Version: 0.0.1"
	@echo "  Framework: Qt6"
	@echo ""
	@echo "Build Status:"
	@if exist "build\TaskForge.exe" (echo "  ✅ Build exists") else (echo "  ❌ Build missing")
	@echo ""
	@echo "Dependencies:"
	@cmake --version >nul 2>&1 && echo "  ✅ CMake installed" || echo "  ❌ CMake missing"
	@echo ""
	@echo "Git Status:"
	@git status --porcelain | findstr /v "^$" >nul && echo "  ⚠️  Uncommitted changes" || echo "  ✅ Clean working directory"
else
	@echo "$(BOLD)🏥 TaskForge Health Check$(NC)"
	@echo ""
	@echo "$(YELLOW)📋 Project Information:$(NC)"
	@echo "  Name: TaskForge"
	@echo "  Version: 0.0.1"
	@echo "  Framework: Qt6"
	@echo ""
	@echo "$(YELLOW)🏗️  Build Status:$(NC)"
	@if [ -f "build/TaskForge" ]; then \
		echo "  $(GREEN)✅ Build exists$(NC)"; \
	else \
		echo "  $(RED)❌ Build missing$(NC)"; \
	fi
	@echo ""
	@echo "$(YELLOW)📦 Dependencies:$(NC)"
	@cmake --version >/dev/null 2>&1 && echo "  $(GREEN)✅ CMake installed$(NC)" || echo "  $(RED)❌ CMake missing$(NC)"
	@qmake6 --version >/dev/null 2>&1 && echo "  $(GREEN)✅ Qt6 installed$(NC)" || echo "  $(RED)❌ Qt6 missing$(NC)"
	@echo ""
	@echo "$(YELLOW)📁 Project Structure:$(NC)"
	@ls -la src/ | head -5
	@echo ""
	@echo "$(YELLOW)🔧 Configuration Files:$(NC)"
	@ls -1 CMakeLists.txt *.md 2>/dev/null | while read file; do echo "  $(GREEN)✅ $$file$(NC)"; done || true
	@echo ""
	@echo "$(YELLOW)📊 Git Status:$(NC)"
	@if [ -n "$$(git status --porcelain)" ]; then \
		echo "  $(YELLOW)⚠️  Uncommitted changes$(NC)"; \
	else \
		echo "  $(GREEN)✅ Clean working directory$(NC)"; \
	fi
	@echo ""
	@echo "$(YELLOW)🚀 Release Status:$(NC)"
	@if git tag -l | grep -q "v0.0.1"; then \
		echo "  $(GREEN)✅ Release tag exists$(NC)"; \
	else \
		echo "  $(YELLOW)⚠️  No release tag found$(NC)"; \
	fi
endif

## Quick Development Setup

quick-start: install build run ## Quick setup and start development

reset: clean build ## Reset project (clean + build)

## Help
info: ## Show project information
	@echo "$(BOLD)📋 TaskForge Qt C++ Project Information$(NC)"
	@echo ""
	@echo "$(YELLOW)🏗️  Architecture:$(NC)"
	@echo "  • Qt6 (C++17) with QML"
	@echo "  • CMake build system"
	@echo "  • SQLite database"
	@echo "  • Cross-platform (macOS, Windows, Linux)"
	@echo ""
	@echo "$(YELLOW)🎯 Purpose:$(NC)"
	@echo "  • Desktop script manager"
	@echo "  • Multi-language script execution"
	@echo "  • Parameter injection system"
	@echo "  • ANSI color support"
	@echo "  • Auto-update system"
	@echo ""
	@echo "$(YELLOW)🔗 Features:$(NC)"
	@echo "  • Three-way script creation (Direct/Import/Manual)"
	@echo "  • Shell, Python, Ansible, Node.js support"
	@echo "  • Theme system (Light/Dark)"
	@echo "  • Cross-platform auto-updates"
	@echo "  • GitHub Actions CI/CD"
