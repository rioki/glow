# Changelog

All notable changes to this project will be documented in this file.

The format is based on [Keep a Changelog](https://keepachangelog.com/en/1.0.0/),
and this project adheres to [Semantic Versioning](https://semver.org/spec/v2.0.0.html).

## [Unreleased]

## [0.3.2] - 2026-12-08

### Added

- Added standalone public-header compilation checks and loader initialization tests.

### Changed

- Decoupled public headers from GLAD and OpenGL headers, replacing exposed OpenGL
  types with standard C++ types and `GLADloadproc` with `glow::FunctionResolver`.
- Glow enums no longer use OpenGL constant values. Code relying on their numeric
  values must be updated.
- Made GLAD a private dependency; shared-library consumers no longer need to
  find GLAD through the installed CMake package.
- Clarified that Glow initializes its own OpenGL loader; applications making
  direct OpenGL calls must initialize their own loader separately.

### Fixed

- Fixed installed headers for static library linkage by generating `glow/config.h`
  with the library's `GLOW_STATIC` setting.
- Fixed vcpkg tool fetching and builds on Linux ARM64 CI runners.

### Removed

- Removed the public `glow/opengl.h` header. Applications making direct OpenGL
  calls must include their own loader's headers.

## [0.3.1] - 2026-12-06

### Added

- Added static library builds with `BUILD_SHARED_LIBS=OFF`, including automatic
  propagation of `GLOW_STATIC` to CMake consumers. Shared builds remain the default.

### Changed

- Replaced vendored GLAD with vcpkg's `glad[gl-api-46]` dependency.
- Marked macOS as unsupported in the vcpkg manifest because Glow requires OpenGL 4.6.

### Fixed

- Initialized the test executable's own GLAD function table for direct OpenGL
  calls when using static GLAD alongside the shared Glow library on Windows.
- Fixed vcpkg binary caching in Linux CI builds.

## [0.3.0] - 2026-12-06

This release modernizes Glow around OpenGL 4.6 and introduces a
pass-based rendering API. All resource wrappers have been reworked.
This release contains breaking API changes.

### Added

- Added Context for resource management and pass-based rendering.
- Added declarative render state configuration, including depth testing,
  blending, rasterization, stencil testing and color write masks.
- Added per-draw render state overrides and automatic texture unit assignment.
- Added viewport, scissor and framebuffer sRGB configuration.
- Added support for all six GLSL shader stages.
- Added GLSL source loading with recursive file includes and source location
  tracking.
- Added double-precision and non-square matrix shader uniforms.
- Added integer and matrix vertex attributes, including normalized integer
  conversion.
- Added multiple index sets, additional primitive topologies and support
  for 8-, 16- and 32-bit indices.
- Added cubemap textures, explicit mipmap uploads and anisotropic filtering.
- Added sized texture formats, including integer, floating-point, sRGB
  and depth/stencil formats.
- Added multiple framebuffer attachments and rendering to individual
  cubemap faces, mip levels and 3D texture slices.
- Added centralized diagnostics for OpenGL debug messages and shader
  compilation and linking.
- Added optional OpenGL object labels and render pass debug groups.
- Added automated unit tests and image-based rendering regression tests.
- Added a physically based rendering example demonstrating image-based
  lighting and multi-pass rendering.

### Changed

- Raised the minimum requirements to C++23 and OpenGL 4.6.
- Replaced GLEW with an integrated GLAD loader.
- Reworked resource wrappers to use OpenGL direct state access (DSA).
- Reworked resource creation around declarative specifications.
- Reworked shader compilation to accept independent GLSL stage sources.
- Shader uniforms can now be updated without binding the shader.
- Reworked texture allocation to use immutable storage.
- Modernized the CMake build and vcpkg dependency management.
- Renamed the CMake package to `glow` and the exported target to `glow::glow`.
- Reworked the API documentation and README.

### Fixed

- Fixed compilation issues on non-Windows platforms.

### Removed

- Removed Pipeline and Parameters in favor of the Context rendering API.
- Removed the combined GLSL source format with implicit shader stage defines.
- Removed legacy texture allocation and modification interfaces.
- Removed legacy OpenGL error utilities in favor of centralized diagnostics.
- Removed the umbrella header `glow/glow.h`.
- Removed dedicated Visual Studio project and solution files in favor of CMake.

## [0.2.1] - 2022-10-06

### Fixed

- fixed multi-pass shading for multiple consecutive passes
- fixed compile warnings

## [0.2.0] - 2022-08-08

### Added

- added CMake support
- made Win32 bits not interfere with Linux and Mac builds
- added Pipeline, that models a render pipeline / process
- added Parameters that encapsulate a set of uniform variables
- added support for 2 component and BGR(A) textures
- added support for all OpenGL texture component types

### Changed

- updated VisualStudio projects to VS2022
- changed consumption of GLEW to vcpkg
- move form C-assert to custom sanity check code with debugger tracing in Visual Studio

## [0.1.0] - 2018-03-18

### Added

- added init function that also setups GLEW
- added the Texture wrapper
- added the Shader wrapper
- added the VertexBuffer wrapper
- added the FrameBuffer wrapper
- added GL error utilities clear_errors, get_error

[Unreleased]: https://github.com/rioki/glow/compare/v0.3.2...master
[0.3.2]: https://github.com/rioki/glow/compare/v0.3.1...v0.3.2
[0.3.1]: https://github.com/rioki/glow/compare/v0.3.0...v0.3.1
[0.3.0]: https://github.com/rioki/glow/compare/v0.2.1...v0.3.0
[0.2.1]: https://github.com/rioki/glow/compare/v0.2.0...v0.2.1
[0.2.0]: https://github.com/rioki/glow/compare/v0.1.0...v0.2.0
[0.1.0]: https://github.com/rioki/glow/commits/v0.1.0
