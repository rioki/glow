cmake_minimum_required(VERSION 4.2)
project(glow VERSION 0.3.2 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

option(BUILD_SHARED_LIBS "Build shared libraries" ON)

find_package(glm CONFIG REQUIRED)
find_package(glad CONFIG REQUIRED)

include(CTest)

# glow library
set(GLOW_HEADERS
    "${CMAKE_CURRENT_BINARY_DIR}/glow/config.h"
    glow/Context.h
    glow/FrameBuffer.h
    glow/Shader.h
    glow/Texture.h
    glow/trace.h
    glow/VertexBuffer.h
)

add_library(glow
    glow/FrameBuffer.cpp
    glow/Shader.cpp
    glow/Texture.cpp
    glow/trace.cpp
    glow/VertexBuffer.cpp
    glow/Context.cpp
)
add_library(glow::glow ALIAS glow)
get_target_property(GLOW_LIBRARY_TYPE glow TYPE)
set(GLOW_STATIC OFF)
if(GLOW_LIBRARY_TYPE STREQUAL "STATIC_LIBRARY")
    set(GLOW_STATIC ON)
endif()
configure_file(glow/config.h.in glow/config.h @ONLY)

target_compile_features(glow PUBLIC cxx_std_23)
target_include_directories(glow PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_BINARY_DIR}>
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}>
    $<INSTALL_INTERFACE:include>
)
target_compile_definitions(glow PRIVATE GLOW_BUILD)
target_link_libraries(glow PUBLIC glm::glm PRIVATE glad::glad)
set_target_properties(glow PROPERTIES PUBLIC_HEADER "${GLOW_HEADERS}")

# glow test
if(BUILD_TESTING)
    find_package(SDL3 CONFIG REQUIRED)
    find_package(GTest CONFIG REQUIRED)
    find_package(freeimage CONFIG REQUIRED)
    include(GoogleTest)

    # Compile each public header independently. Poison loader headers so these
    # checks cannot accidentally succeed through GLAD's include directory.
    set(GLOW_HEADER_CHECK_DIR "${CMAKE_CURRENT_BINARY_DIR}/header-check")
    file(MAKE_DIRECTORY "${GLOW_HEADER_CHECK_DIR}/glad")
    file(WRITE "${GLOW_HEADER_CHECK_DIR}/glad/glad.h" "#error Public headers must not include GLAD\n")
    file(WRITE "${GLOW_HEADER_CHECK_DIR}/glad/gl.h" "#error Public headers must not include GLAD\n")
    set(GLOW_HEADER_CHECK_SOURCES)
    foreach(header IN LISTS GLOW_HEADERS)
        get_filename_component(name "${header}" NAME_WE)
        set(source "${GLOW_HEADER_CHECK_DIR}/${name}.cpp")
        file(WRITE "${source}" "#include <glow/${name}.h>\n")
        list(APPEND GLOW_HEADER_CHECK_SOURCES "${source}")
    endforeach()
    add_library(glow-header-check OBJECT ${GLOW_HEADER_CHECK_SOURCES})
    target_include_directories(glow-header-check BEFORE PRIVATE "${GLOW_HEADER_CHECK_DIR}")
    target_link_libraries(glow-header-check PRIVATE glow::glow)

    add_executable(glow-test
        glow-test/Window.cpp
        glow-test/Image.cpp
        glow-test/test_context.cpp
        glow-test/test_loader.cpp
        glow-test/test_pbr.cpp
        glow-test/test_shader.cpp
        glow-test/test_texture.cpp
        glow-test/test_trace.cpp
    )
    target_link_libraries(glow-test PRIVATE
        glow
        glad::glad
        GTest::gtest_main
        SDL3::SDL3
        freeimage::FreeImage
    )
    target_compile_definitions(glow-test PRIVATE TEST_ROOT="${CMAKE_CURRENT_SOURCE_DIR}/glow-test")
    gtest_discover_tests(glow-test)
endif()

# install
install(
  TARGETS glow
  EXPORT glowTargets
  RUNTIME DESTINATION bin
  LIBRARY DESTINATION lib
  ARCHIVE DESTINATION lib
  PUBLIC_HEADER DESTINATION include/glow
)

include(CMakePackageConfigHelpers)
write_basic_package_version_file("${PROJECT_BINARY_DIR}/glowConfigVersion.cmake"
                                 COMPATIBILITY SameMajorVersion)

configure_package_config_file(${PROJECT_SOURCE_DIR}/glowConfig.cmake.in
                                glowConfig.cmake
                                INSTALL_DESTINATION share/glow)

install(FILES
        "${PROJECT_BINARY_DIR}/glowConfig.cmake"
        "${PROJECT_BINARY_DIR}/glowConfigVersion.cmake"
        DESTINATION share/glow
)

install(EXPORT glowTargets
        NAMESPACE glow::
        DESTINATION share/glow
)
