cmake_minimum_required(VERSION 3.20)

project(zml LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTORCC ON)

find_package(Qt6 6.9 REQUIRED COMPONENTS Core Gui Network NetworkAuth Widgets)
find_package(Qt6Keychain CONFIG REQUIRED)

# Shared sources: src/<module>/*.cpp
file(GLOB ZML_SOURCES CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/src/*/*.cpp")

file(GLOB UI_FILES CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/src/*/*.ui")

file(GLOB HEADER_FILES CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/include/*/*.hpp")

list(APPEND ZML_SOURCES ${UI_FILES} ${HEADER_FILES})

# Add sources from the current platform's directory.
if(WIN32)
  file(GLOB PLATFORM_SOURCES CONFIGURE_DEPENDS
        "${CMAKE_CURRENT_SOURCE_DIR}/src/*/win/*.cpp")
elseif(CMAKE_SYSTEM_NAME STREQUAL "Linux")
  file(GLOB PLATFORM_SOURCES CONFIGURE_DEPENDS
        "${CMAKE_CURRENT_SOURCE_DIR}/src/*/linux/*.cpp")
else()
  message(FATAL_ERROR "Unsupported platform: ${CMAKE_SYSTEM_NAME}")
endif()
list(APPEND ZML_SOURCES ${PLATFORM_SOURCES})

# Keep configuration usable while the source tree is still being created.
if(ZML_SOURCES)
  qt_add_executable(zml ${ZML_SOURCES})
  # Keep automoc up to date when headers are added through the glob.
  set_property(TARGET zml APPEND PROPERTY AUTOGEN_TARGET_DEPENDS ${HEADER_FILES})
  target_include_directories(zml PRIVATE
        "${CMAKE_CURRENT_SOURCE_DIR}/include")
  target_link_libraries(zml PRIVATE
        Qt6::Core
        Qt6::Gui
        Qt6::Network
        Qt6::NetworkAuth
        Qt6::Widgets
        Qt6Keychain::Qt6Keychain)
endif()
