cmake_minimum_required(VERSION 3.16)

project(TaskForge VERSION 0.0.78 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

# define build type for the application
if(CMAKE_BUILD_TYPE STREQUAL "Debug")
    add_compile_definitions(BUILD_TYPE="Debug")
elseif(CMAKE_BUILD_TYPE STREQUAL "Release")
    add_compile_definitions(BUILD_TYPE="Release")
elseif(CMAKE_BUILD_TYPE STREQUAL "RelWithDebInfo")
    add_compile_definitions(BUILD_TYPE="RelWithDebInfo")
elseif(CMAKE_BUILD_TYPE STREQUAL "MinSizeRel")
    add_compile_definitions(BUILD_TYPE="MinSizeRel")
else()
    add_compile_definitions(BUILD_TYPE="Unknown")
endif()

# Set output directories to avoid conflicts with QML module directories
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)

find_package(Qt6 6.2 REQUIRED COMPONENTS Core Gui Qml Sql Network Widgets Concurrent QuickControls2)

# PTY-based terminal widget (no external dependencies needed!)
# Terminal features are built-in using native PTY on Unix/Linux/macOS
message(STATUS "✅ PTY-based terminal widget enabled")
message(STATUS "   - Interactive terminal support (vim, nano, bash, python)")
message(STATUS "   - No external dependencies required")
message(STATUS "   - Fully bundleable for distribution")

# Windows-specific libraries for ConPTY
if(WIN32)
    message(STATUS "✅ Windows ConPTY support enabled")
    message(STATUS "   - Requires Windows 10 build 1809 or later")
    message(STATUS "   - Falls back to pipes on older Windows")
endif()

# Use same Qt configuration as Proxify to avoid AGL framework issues

qt_add_executable(TaskForge main.cpp
    src/core/utils.h src/core/utils.cpp

    src/core/database/storage_service.h src/core/database/storage_service.cpp
    src/core/config/settings_service.h src/core/config/settings_service.cpp
    src/core/app/app.h src/core/app/app.cpp
    src/core/app/main_helper.h src/core/app/main_helper.cpp
    src/core/ui/theme_manager.h src/core/ui/theme_manager.cpp
    src/core/ui/system_tray_manager.h src/core/ui/system_tray_manager.cpp
    src/core/system/memory_monitor.h src/core/system/memory_monitor.cpp
    src/core/navigation/base_navigation.h src/core/navigation/base_navigation.cpp
    src/project_specific/navigation/taskforge_navigation.h src/project_specific/navigation/taskforge_navigation.cpp
    src/playground.h src/playground.cpp
    src/core/utils/logger.h
    src/core/utils/tfutils.h src/core/utils/tfutils.cpp
    src/core/database/base_model.h
    src/models/script_model.h src/models/script_model.cpp
    src/models/script_parameter.h src/models/script_parameter.cpp
    src/script_view_data_model.h src/script_view_data_model.cpp
    src/constants.h src/constants.cpp
    src/config/config.ini
    src/core/config/config.h src/core/config/config.cpp
    src/core/utils/global.h
    src/helpers/process/base/process_manager.h src/helpers/process/base/process_manager.cpp
    src/helpers/process/legacy/shell_process.h src/helpers/process/legacy/shell_process.cpp
    src/helpers/process/legacy/ansible_process.h src/helpers/process/legacy/ansible_process.cpp
    src/helpers/process/executors/process_executor.h src/helpers/process/executors/process_executor.cpp
    src/helpers/process/executors/shell/shell_script_executor.h src/helpers/process/executors/shell/shell_script_executor.cpp
    src/helpers/process/executors/python/python_script_executor.h src/helpers/process/executors/python/python_script_executor.cpp
    src/helpers/process/executors/ansible/ansible_script_executor.h src/helpers/process/executors/ansible/ansible_script_executor.cpp
    src/helpers/process/executors/direct/direct_command_executor.h src/helpers/process/executors/direct/direct_command_executor.cpp
    src/helpers/process/executors/nodejs/nodejs_script_executor.h src/helpers/process/executors/nodejs/nodejs_script_executor.cpp
    src/helpers/process/executors/process_executor_factory.h src/helpers/process/executors/process_executor_factory.cpp
    src/helpers/ansi_parser.h src/helpers/ansi_parser.cpp
    src/helpers/terminal_widget.h src/helpers/terminal_widget.cpp
    src/core/detection/script_language_detector.h src/core/detection/script_language_detector.cpp
    src/core/detection/interpreter_manager.h src/core/detection/interpreter_manager.cpp
    src/core/storage/script_storage_manager.h src/core/storage/script_storage_manager.cpp
    src/core/execution/launch_command_parser.h src/core/execution/launch_command_parser.cpp
    src/core/execution/parameter_extractor.h src/core/execution/parameter_extractor.cpp
    src/core/execution/command_validator.h src/core/execution/command_validator.cpp
    src/core/execution/script_orchestrator.h src/core/execution/script_orchestrator.cpp
    src/core/events/event_trigger.h src/core/events/event_trigger.cpp
    src/core/events/event_manager.h src/core/events/event_manager.cpp
    src/core/events/listeners/time_listener.h src/core/events/listeners/time_listener.cpp
    src/core/events/listeners/network_listener.h src/core/events/listeners/network_listener.cpp
    src/core/events/listeners/system_listener.h src/core/events/listeners/system_listener.cpp
    src/core/system/autostart_manager.h src/core/system/autostart_manager.cpp
    src/models/section_model.h src/models/section_model.cpp
    src/core/sections/section_service.h src/core/sections/section_service.cpp
    src/core/utils/exception.h
    src/core/app/version.h
    src/core/updates/update_manager.h src/core/updates/update_manager.cpp
)


set_source_files_properties(ui/Constants.qml
    PROPERTIES
        QT_QML_SINGLETON_TYPE true
    )


qt_add_resources(TaskForge resources
    PREFIX "/"
    FILES
        res/qml.qrc
)

qt_add_qml_module(TaskForge
    URI TaskForge
    VERSION 1.0
    QML_FILES
        ui/Main.qml
        ui/Constants.qml
        ui/App.qml
        ui/ScriptsView.qml
        ui/ScriptView.qml
        ui/SettingsView.qml
        ui/ScriptListView.qml
        ui/ScriptOutputView.qml
        ui/Playground.qml
        # Theme System
        ui/Theme.qml
        ui/ThemeLight.qml
        ui/ThemeDark.qml
        ui/ThemeManager.qml
        # Components
        ui/components/TitleValueFieldView.qml
        ui/components/ModernScriptCard.qml
        ui/components/ModernHeader.qml
        ui/components/ModernStatusBar.qml
        ui/components/WindowShortcuts.qml
        ui/components/AIButton.qml
        ui/components/AICheckBox.qml
        ui/components/AIEventTriggerCard.qml
        ui/components/AICloseButton.qml
        ui/components/AIComboBox.qml
        ui/components/SectionComboBox.qml
        ui/components/SectionsSettingsPanel.qml
        ui/components/AILabel.qml
        ui/components/AITextField.qml
        ui/components/AITextArea.qml
        ui/components/AISegmentedControl.qml
        ui/components/AIParameterCard.qml
        ui/components/ScriptParameterDialog.qml
        ui/components/ScriptParameterPopup.qml
        ui/components/SlidingParameterPanel.qml
        ui/components/ScriptOutputWindow.qml
        ui/components/OutputWindowManager.qml
        ui/components/ThemeSwitcher.qml
        ui/components/SmartScriptFilePicker.qml
        ui/components/UpdateSettingsPanel.qml
        # Add Script Views
        ui/add_script/AddScriptView.qml
        ui/add_script/ScriptReviewForm.qml
        ui/add_script/ManualScriptEditor.qml
        # Helpers
        ui/helpers/MyFileDialog.qml
    RESOURCES
        ui/qmldir
    SOURCES src/core/navigation/base_navigation.h src/core/navigation/base_navigation.cpp
)

# Qt for iOS sets MACOSX_BUNDLE_GUI_IDENTIFIER automatically since Qt 6.1.
# If you are developing for iOS or macOS you should consider setting an
# explicit, fixed bundle identifier manually though.
set_target_properties(TaskForge PROPERTIES
#    MACOSX_BUNDLE_GUI_IDENTIFIER com.example.appTaskForge
    MACOSX_BUNDLE_BUNDLE_VERSION ${PROJECT_VERSION}
    MACOSX_BUNDLE_SHORT_VERSION_STRING ${PROJECT_VERSION_MAJOR}.${PROJECT_VERSION_MINOR}
    MACOSX_BUNDLE TRUE
    WIN32_EXECUTABLE TRUE
    MACOSX_BUNDLE_INFO_PLIST "${CMAKE_CURRENT_SOURCE_DIR}/res/Info.plist.in"
)

target_link_libraries(TaskForge PRIVATE
    Qt6::Core
    Qt6::Gui
    Qt6::Qml
    Qt6::Sql
    Qt6::Network
    Qt6::Widgets
    Qt6::Concurrent
    Qt6::QuickControls2
)

# Windows-specific libraries for ConPTY
if(WIN32)
    target_link_libraries(TaskForge PRIVATE kernel32)
endif()

# PTY-based terminal - no external libraries needed!
# Terminal support is built using native system calls

# Platform-specific updater sources
if(APPLE)
    target_sources(TaskForge PRIVATE
        src/core/updates/sparkle_updater.h
        src/core/updates/sparkle_updater.mm
    )
    set_source_files_properties(src/core/updates/sparkle_updater.mm PROPERTIES
        COMPILE_FLAGS "-x objective-c++"
    )
elseif(WIN32)
    target_sources(TaskForge PRIVATE
        src/core/updates/winsparkle_updater.h
        src/core/updates/winsparkle_updater.cpp
    )
elseif(UNIX AND NOT APPLE)
    target_sources(TaskForge PRIVATE
        src/core/updates/appimage_updater.h
        src/core/updates/appimage_updater.cpp
    )
endif()

# macOS specific settings
if(APPLE)
    set_target_properties(TaskForge PROPERTIES
        MACOSX_DEPLOYMENT_TARGET "10.15"
        MACOSX_BUNDLE_ICON_FILE app-icon.icns
    )
    
    # Create iconset directory and .icns file
    add_custom_command(TARGET TaskForge PRE_BUILD
        COMMAND ${CMAKE_COMMAND} -E make_directory ${CMAKE_CURRENT_SOURCE_DIR}/res/images/app-icon.iconset
        COMMAND ${CMAKE_COMMAND} -E copy ${CMAKE_CURRENT_SOURCE_DIR}/res/images/app-icon-16.png ${CMAKE_CURRENT_SOURCE_DIR}/res/images/app-icon.iconset/icon_16x16.png
        COMMAND ${CMAKE_COMMAND} -E copy ${CMAKE_CURRENT_SOURCE_DIR}/res/images/app-icon-32.png ${CMAKE_CURRENT_SOURCE_DIR}/res/images/app-icon.iconset/icon_16x16@2x.png
        COMMAND ${CMAKE_COMMAND} -E copy ${CMAKE_CURRENT_SOURCE_DIR}/res/images/app-icon-32.png ${CMAKE_CURRENT_SOURCE_DIR}/res/images/app-icon.iconset/icon_32x32.png
        COMMAND ${CMAKE_COMMAND} -E copy ${CMAKE_CURRENT_SOURCE_DIR}/res/images/app-icon-64.png ${CMAKE_CURRENT_SOURCE_DIR}/res/images/app-icon.iconset/icon_32x32@2x.png
        COMMAND ${CMAKE_COMMAND} -E copy ${CMAKE_CURRENT_SOURCE_DIR}/res/images/app-icon-128.png ${CMAKE_CURRENT_SOURCE_DIR}/res/images/app-icon.iconset/icon_128x128.png
        COMMAND ${CMAKE_COMMAND} -E copy ${CMAKE_CURRENT_SOURCE_DIR}/res/images/app-icon-256.png ${CMAKE_CURRENT_SOURCE_DIR}/res/images/app-icon.iconset/icon_128x128@2x.png
        COMMAND ${CMAKE_COMMAND} -E copy ${CMAKE_CURRENT_SOURCE_DIR}/res/images/app-icon-256.png ${CMAKE_CURRENT_SOURCE_DIR}/res/images/app-icon.iconset/icon_256x256.png
        COMMAND ${CMAKE_COMMAND} -E copy ${CMAKE_CURRENT_SOURCE_DIR}/res/images/app-icon-512.png ${CMAKE_CURRENT_SOURCE_DIR}/res/images/app-icon.iconset/icon_256x256@2x.png
        COMMAND ${CMAKE_COMMAND} -E copy ${CMAKE_CURRENT_SOURCE_DIR}/res/images/app-icon-512.png ${CMAKE_CURRENT_SOURCE_DIR}/res/images/app-icon.iconset/icon_512x512.png
        COMMAND ${CMAKE_COMMAND} -E copy ${CMAKE_CURRENT_SOURCE_DIR}/res/images/app-icon-512.png ${CMAKE_CURRENT_SOURCE_DIR}/res/images/app-icon.iconset/icon_512x512@2x.png
        COMMAND iconutil -c icns ${CMAKE_CURRENT_SOURCE_DIR}/res/images/app-icon.iconset -o ${CMAKE_CURRENT_SOURCE_DIR}/res/images/app-icon.icns
        COMMENT "Creating macOS app icon"
    )
    
    # Copy icon to app bundle Resources directory
    add_custom_command(TARGET TaskForge POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E make_directory $<TARGET_BUNDLE_DIR:TaskForge>/Contents/Resources
        COMMAND ${CMAKE_COMMAND} -E copy ${CMAKE_CURRENT_SOURCE_DIR}/res/images/app-icon.icns $<TARGET_BUNDLE_DIR:TaskForge>/Contents/Resources/app-icon.icns
        COMMENT "Copying app icon to bundle"
    )
    
    # Sparkle framework for auto-updates
    set(SPARKLE_FRAMEWORK "${CMAKE_CURRENT_SOURCE_DIR}/frameworks/Sparkle.framework")
    if(EXISTS "${SPARKLE_FRAMEWORK}")
        target_include_directories(TaskForge PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/frameworks/Sparkle.framework/Headers")
        target_compile_options(TaskForge PRIVATE "-F${CMAKE_CURRENT_SOURCE_DIR}/frameworks")
        target_link_libraries(TaskForge PRIVATE "-F${CMAKE_CURRENT_SOURCE_DIR}/frameworks" "-framework Sparkle")
        
        # Set rpath to look for frameworks in the app bundle
        set_target_properties(TaskForge PROPERTIES
            INSTALL_RPATH "@executable_path/../Frameworks"
            BUILD_WITH_INSTALL_RPATH TRUE
        )
        
        # Copy Sparkle framework to app bundle
        add_custom_command(TARGET TaskForge POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E make_directory $<TARGET_BUNDLE_DIR:TaskForge>/Contents/Frameworks
            COMMAND ${CMAKE_COMMAND} -E copy_directory ${SPARKLE_FRAMEWORK} $<TARGET_BUNDLE_DIR:TaskForge>/Contents/Frameworks/Sparkle.framework
            COMMENT "Copying Sparkle framework to app bundle"
        )
        
        message(STATUS "✅ Sparkle framework found and will be linked")
    else()
        message(WARNING "⚠️  Sparkle framework not found at ${SPARKLE_FRAMEWORK}. Auto-updates will be disabled.")
        message(WARNING "   Download from: https://github.com/sparkle-project/Sparkle/releases")
        message(WARNING "   Place in: ${CMAKE_CURRENT_SOURCE_DIR}/frameworks/")
    endif()
endif()

# Windows specific settings
if(WIN32)
    # Define CI_BUILD for Windows to disable WinSparkle in CI
    if(DEFINED ENV{CI})
        target_compile_definitions(TaskForge PRIVATE CI_BUILD)
        message(STATUS "🔧 CI build detected - WinSparkle disabled")
    endif()
    
    # WinSparkle for auto-updates (only if not in CI)
    set(WINSPARKLE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/frameworks/WinSparkle")
    if(EXISTS "${WINSPARKLE_DIR}" AND NOT DEFINED ENV{CI})
        target_include_directories(TaskForge PRIVATE "${WINSPARKLE_DIR}/include")
        target_link_libraries(TaskForge PRIVATE "${WINSPARKLE_DIR}/lib/WinSparkle.lib")
        
        # Copy WinSparkle DLL to output directory
        add_custom_command(TARGET TaskForge POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_if_different "${WINSPARKLE_DIR}/bin/WinSparkle.dll" $<TARGET_FILE_DIR:TaskForge>
            COMMENT "Copying WinSparkle DLL to output directory"
        )
        
        message(STATUS "✅ WinSparkle found and will be linked")
    else()
        if(DEFINED ENV{CI})
            message(STATUS "🔧 CI build - WinSparkle disabled")
        else()
            message(WARNING "⚠️  WinSparkle not found at ${WINSPARKLE_DIR}. Auto-updates will be disabled.")
            message(WARNING "   Download from: https://github.com/vslavik/winsparkle/releases")
            message(WARNING "   Extract to: ${CMAKE_CURRENT_SOURCE_DIR}/frameworks/WinSparkle/")
        endif()
    endif()
endif()

# Linux specific settings
if(UNIX AND NOT APPLE)
    message(STATUS "✅ Linux AppImage updater enabled (uses GitHub Releases API)")
endif()

include(GNUInstallDirs)
install(TARGETS TaskForge
    BUNDLE DESTINATION .
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)

set(QML_IMPORT_PATH ${PROJECT_BINARY_DIR}/ui "${QML_DIRS}" CACHE PATH
    "Path to the custom QML components defined by the project")
