cmake_minimum_required(VERSION 3.21)

project(MediaStudio
    VERSION 1.0.0
    DESCRIPTION "Cross-Platform Media Organizer"
    LANGUAGES CXX
)

# C++17 required
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Qt6 auto tools
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTORCC ON)

# Unity build for faster compilation
set(CMAKE_UNITY_BUILD ON)

# Find Qt6 packages
find_package(Qt6 REQUIRED COMPONENTS
    Core
    Widgets
    Sql
    Multimedia
    MultimediaWidgets
    Concurrent
)

# Source files - Core
set(CORE_SOURCES
    src/core/Database.cpp
    src/core/MediaScanner.cpp
    src/core/MetadataService.cpp
    src/core/ThumbnailGenerator.cpp
    src/core/Settings.cpp
    src/core/DuplicateFinder.cpp
)

set(CORE_HEADERS
    src/core/Database.h
    src/core/MediaScanner.h
    src/core/MetadataService.h
    src/core/ThumbnailGenerator.h
    src/core/Settings.h
    src/core/DuplicateFinder.h
)

# Source files - Models
set(MODEL_SOURCES
    src/models/MediaItem.cpp
    src/models/Tag.cpp
    src/models/MediaItemModel.cpp
    src/models/TagModel.cpp
    src/models/Collection.cpp
    src/models/CollectionModel.cpp
)

set(MODEL_HEADERS
    src/models/MediaItem.h
    src/models/Tag.h
    src/models/MediaItemModel.h
    src/models/TagModel.h
    src/models/Collection.h
    src/models/CollectionModel.h
)

# Source files - UI
set(UI_SOURCES
    src/ui/MainWindow.cpp
    src/ui/MediaGrid.cpp
    src/ui/MediaList.cpp
    src/ui/PreviewPanel.cpp
    src/ui/EditorPanel.cpp
    src/ui/LibraryPanel.cpp
    src/ui/SearchPanel.cpp
    src/ui/ThumbnailDelegate.cpp
    src/ui/StarRatingWidget.cpp
    src/ui/CollectionPanel.cpp
    src/ui/SlideshowWindow.cpp
    src/ui/DuplicatesDialog.cpp
)

set(UI_HEADERS
    src/ui/MainWindow.h
    src/ui/MediaGrid.h
    src/ui/MediaList.h
    src/ui/PreviewPanel.h
    src/ui/EditorPanel.h
    src/ui/LibraryPanel.h
    src/ui/SearchPanel.h
    src/ui/ThumbnailDelegate.h
    src/ui/StarRatingWidget.h
    src/ui/CollectionPanel.h
    src/ui/SlideshowWindow.h
    src/ui/DuplicatesDialog.h
)

# Source files - Utils
set(UTIL_SOURCES
    src/utils/FileUtils.cpp
    src/utils/ImageUtils.cpp
)

set(UTIL_HEADERS
    src/utils/FileUtils.h
    src/utils/ImageUtils.h
)

# Resources
set(RESOURCES
    resources/MediaStudio.qrc
)

# Main executable
qt_add_executable(MediaStudio
    src/main.cpp
    ${CORE_SOURCES}
    ${CORE_HEADERS}
    ${MODEL_SOURCES}
    ${MODEL_HEADERS}
    ${UI_SOURCES}
    ${UI_HEADERS}
    ${UTIL_SOURCES}
    ${UTIL_HEADERS}
    ${RESOURCES}
)

# Link Qt6 libraries
target_link_libraries(MediaStudio PRIVATE
    Qt6::Core
    Qt6::Widgets
    Qt6::Sql
    Qt6::Multimedia
    Qt6::MultimediaWidgets
    Qt6::Concurrent
)

# Include directories
target_include_directories(MediaStudio PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core
    ${CMAKE_CURRENT_SOURCE_DIR}/src/models
    ${CMAKE_CURRENT_SOURCE_DIR}/src/ui
    ${CMAKE_CURRENT_SOURCE_DIR}/src/utils
)

# Windows-specific settings
if(WIN32)
    set_target_properties(MediaStudio PROPERTIES
        WIN32_EXECUTABLE TRUE
    )
endif()

# macOS-specific settings
if(APPLE)
    set_target_properties(MediaStudio PROPERTIES
        MACOSX_BUNDLE TRUE
        MACOSX_BUNDLE_BUNDLE_NAME "MediaStudio"
        MACOSX_BUNDLE_BUNDLE_VERSION ${PROJECT_VERSION}
        MACOSX_BUNDLE_SHORT_VERSION_STRING ${PROJECT_VERSION}
    )
endif()

# Install rules
include(GNUInstallDirs)
install(TARGETS MediaStudio
    BUNDLE DESTINATION .
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)

# Testing
option(BUILD_TESTING "Build tests" OFF)
if(BUILD_TESTING)
    enable_testing()
    add_subdirectory(tests)
endif()

# Qt deployment (for packaging)
qt_generate_deploy_app_script(
    TARGET MediaStudio
    OUTPUT_SCRIPT deploy_script
    NO_UNSUPPORTED_PLATFORM_ERROR
)
install(SCRIPT ${deploy_script})
