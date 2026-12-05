cmake_minimum_required(VERSION 4.2)
project(glow VERSION 0.3.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(glm CONFIG REQUIRED)

# glow library
set(GLOW_HEADERS
    glow/defines.h
    glow/FrameBuffer.h
    glow/fwd.h
    glow/glow.h
    glow/Shader.h
    glow/Texture.h
    glow/util.h
    glow/VertexBuffer.h
    glow/glad.h
    glow/khrplatform.h
    glow/opengl.h
)

set(GLOW_SOURCES
    glow/FrameBuffer.cpp
    glow/Shader.cpp
    glow/Texture.cpp
    glow/util.cpp
    glow/VertexBuffer.cpp
    glow/glad.cpp
)

add_library(glow ${GLOW_SOURCES})
add_library(glow::glow ALIAS glow)
target_compile_features(glow PUBLIC cxx_std_23)
target_include_directories(glow PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}>
    $<INSTALL_INTERFACE:include>
)
target_compile_definitions(glow PRIVATE GLOW_BUILD)
target_link_libraries(glow PUBLIC glm::glm)
set_target_properties(glow PROPERTIES PUBLIC_HEADER "${GLOW_HEADERS}")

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
