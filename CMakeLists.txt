cmake_minimum_required(VERSION 4.2)
project(glow VERSION 0.3.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(glm CONFIG REQUIRED)

include(CTest)

# glow library
set(GLOW_HEADERS
    glow/config.h
    glow/Context.h
    glow/FrameBuffer.h
    glow/Shader.h
    glow/Texture.h
    glow/trace.h
    glow/VertexBuffer.h
    glow/glad.h
    glow/khrplatform.h
    glow/opengl.h
)

add_library(glow SHARED
    glow/FrameBuffer.cpp
    glow/Shader.cpp
    glow/Texture.cpp
    glow/trace.cpp
    glow/VertexBuffer.cpp
    glow/glad.cpp
    glow/Context.cpp
)
add_library(glow::glow ALIAS glow)
target_compile_features(glow PUBLIC cxx_std_23)
target_include_directories(glow PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}>
    $<INSTALL_INTERFACE:include>
)
target_compile_definitions(glow
    PUBLIC  GLAD_GLAPI_EXPORT
    PRIVATE GLAD_GLAPI_EXPORT_BUILD GLOW_BUILD
)
target_link_libraries(glow PUBLIC glm::glm)
set_target_properties(glow PROPERTIES PUBLIC_HEADER "${GLOW_HEADERS}")

# glow test
if(BUILD_TESTING)
    find_package(SDL3 CONFIG REQUIRED)
    find_package(GTest CONFIG REQUIRED)
    find_package(freeimage CONFIG REQUIRED)
    include(GoogleTest)

    add_executable(glow-test
        glow-test/Window.cpp
        glow-test/Image.cpp
        glow-test/test_context.cpp
        glow-test/test_pbr.cpp
        glow-test/test_shader.cpp
        glow-test/test_texture.cpp
        glow-test/test_trace.cpp
    )
    target_link_libraries(glow-test PRIVATE
        glow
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
