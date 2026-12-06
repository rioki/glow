// OpenGL Object Wrapper
// Copyright 2016-2026 Sean Farrell <sean.farrell@rioki.org>
//
// Permission is hereby granted, free of charge, to any person obtaining a copy
// of this software and associated documentation files (the "Software"), to deal
// in the Software without restriction, including without limitation the rights
// to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
// copies of the Software, and to permit persons to whom the Software is
// furnished to do so, subject to the following conditions:
//
// The above copyright notice and this permission notice shall be included in
// all copies or substantial portions of the Software.
//
// THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
// IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
// FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
// AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
// LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
// OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN
// THE SOFTWARE.

#include <glow/Context.h>

#include <cmath>
#include <numbers>
#include <glm/gtc/matrix_transform.hpp>

#include "glow_gtest.h"
#include "Window.h"

namespace glow::test::pbr
{
    // Geometry

    std::shared_ptr<VertexBuffer> create_fullscreen_triangle(Context& context)
    {
        return context.upload_vertex_buffer({
            .attributes = {
                {"atr_Position", {std::vector<glm::vec2>{
                    {-1, -1},
                    { 3, -1},
                    {-1,  3}
                }}}
            },
            .indexes = {std::vector<glm::uvec3>{
                {0, 1, 2}
            }}
        });
    }

    std::shared_ptr<VertexBuffer> create_ground(Context& context)
    {
        // A 10x10 plane with the material repeated every four world units.
        return context.upload_vertex_buffer({
            .attributes = {
                {"atr_Position", {std::vector<glm::vec3>{
                    {-5, 0,  5},
                    { 5, 0,  5},
                    { 5, 0, -5},
                    {-5, 0, -5}
                }}},
                {"atr_Normal",   {std::vector<glm::vec3>(4, {0, 1, 0})}},
                {"atr_Tangent",  {std::vector<glm::vec4>(4, {1, 0, 0, 1})}},
                {"atr_TexCoord", {std::vector<glm::vec2>{
                    {0,    1},
                    {2.5,  1},
                    {2.5, -1.5},
                    {0,   -1.5}
                }}}
            },
            .indexes = {std::vector<glm::uvec3>{
                {0, 1, 2},
                {2, 3, 0}
            }}
        });
    }

    std::shared_ptr<VertexBuffer> create_sphere(Context& context)
    {
        constexpr auto slices = 128u;
        constexpr auto stacks = 64u;
        constexpr auto pi     = std::numbers::pi_v<float>;

        auto positions = std::vector<glm::vec3>();
        auto tangents  = std::vector<glm::vec4>();
        auto uvs       = std::vector<glm::vec2>();
        auto triangles = std::vector<glm::uvec3>();
        positions.reserve((stacks + 1) * (slices + 1));
        tangents.reserve((stacks + 1) * (slices + 1));
        uvs.reserve((stacks + 1) * (slices + 1));
        triangles.reserve(2 * slices * (stacks - 1));

        for (auto y = 0u; y <= stacks; ++y)
        {
            const auto theta = pi * y / stacks;
            for (auto x = 0u; x <= slices; ++x)
            {
                const auto phi = 2 * pi * x / slices;
                positions.emplace_back(std::sin(theta) * std::cos(phi), std::cos(theta), std::sin(theta) * std::sin(phi));
                tangents.emplace_back(-std::sin(phi), 0, std::cos(phi), -1);
                uvs.emplace_back(float(x) / slices, float(y) / stacks);

                if (y < stacks && x < slices)
                {
                    const auto a = y * (slices + 1) + x;
                    const auto b = a + slices + 1;
                    // Skip degenerate triangles at the poles.
                    if (y > 0)
                    {
                        triangles.emplace_back(a, a + 1, b);
                    }
                    if (y + 1 < stacks)
                    {
                        triangles.emplace_back(a + 1, b + 1, b);
                    }
                }
            }
        }

        return context.upload_vertex_buffer({
            .attributes = {
                {"atr_Position", {positions}},
                {"atr_Normal",   {positions}},
                {"atr_Tangent",  {tangents}},
                {"atr_TexCoord", {uvs}}
            },
            .indexes = {triangles}
        });
    }

    // Shaders and material inputs

    struct Material
    {
        std::shared_ptr<Texture> albedo;
        std::shared_ptr<Texture> normal;
        std::shared_ptr<Texture> surface;
        bool                     use_arm;
        float                    clearcoat;
    };

    std::shared_ptr<Shader> load_program(Context& context, const std::string& fragment, const std::string& vertex = "fullscreen.vert")
    {
        const auto root = std::filesystem::path(TEST_ROOT) / "input/shaders/pbr";
        return context.compile({
            {Shader::Type::VERTEX, load_glsl(root / vertex)},
            {Shader::Type::FRAGMENT, load_glsl(root / fragment)}
        });
    }

    std::shared_ptr<Texture> upload_image(Context& context, const Image& image, bool srgb = false)
    {
        const auto size   = image.get_size();
        const auto hdr    = image.get_format() == Image::Format::RGB96_FLOAT;
        // UVs account for Image's top-down rows; upload without a flipped copy.
        return context.upload_texture({
            .format = hdr ? Texture::Format::RGB32F : srgb ? Texture::Format::SRGB8_ALPHA8 : Texture::Format::RGBA8,
            .size   = {size, 1},
            .filter = Texture::Filter::LINEAR_MIPMAP,
            .wrap   = Texture::Wrap::REPEAT,
            .pixels = image.get_data()
        });
    }

    Material load_material(Context& context, const std::string& name, bool use_arm, float clearcoat)
    {
        const auto root = std::filesystem::path(TEST_ROOT) / "input";
        return {
            .albedo    = upload_image(context, Image(root / (name + "_diff_1k.jpg")), true),
            .normal    = upload_image(context, Image(root / (name + "_nor_gl_1k.jpg"))),
            .surface   = upload_image(context, Image(root / (name + (use_arm ? "_arm_1k.jpg" : "_rough_1k.jpg")))),
            .use_arm   = use_arm,
            .clearcoat = clearcoat
        };
    }

    // Environment lighting precomputation

    struct Lighting
    {
        std::shared_ptr<Texture> environment;
        std::shared_ptr<Texture> irradiance;
        std::shared_ptr<Texture> reflection;
        std::shared_ptr<Texture> brdf;
    };

    std::shared_ptr<FrameBuffer> create_cube_target(Context& context, unsigned size, bool mipmaps)
    {
        return context.create_frame_buffer({
            .colors = {{0, {
                .texture = Texture::Specs{
                    .type   = Texture::Type::CUBE_MAP,
                    .format = Texture::Format::RGB32F,
                    .size   = {size, size, 1},
                    .filter = mipmaps ? Texture::Filter::LINEAR_MIPMAP : Texture::Filter::LINEAR
                },
                .layer = Texture::CubeFace::XPOS
            }}}
        });
    }

    void bake_cube(Context& context, const std::shared_ptr<FrameBuffer>& target, const std::shared_ptr<Shader>& shader, const std::shared_ptr<VertexBuffer>& triangle, const std::string& sampler, const std::shared_ptr<Texture>& source, unsigned levels = 1)
    {
        const auto cube = target->get_color_texture();
        context.start_pass({
            .id     = "Bake Cubemap",
            .target = target,
            .shader = shader,
            .state = {
                .depth = {.test = false, .write = false},
                .blend = {.enabled = false}
            }
        });
        for (auto level = 0u; level < levels; ++level)
        {
            const auto size = glm::max(glm::uvec2(cube->get_size()) >> level, glm::uvec2(1));
            context.set_viewport({.size = size});
            for (auto face = 0; face < 6; ++face)
            {
                target->attach(0, cube, level, static_cast<Texture::CubeFace>(face));
                context.draw({
                    .mesh = triangle,
                    .uniforms = {
                        {"uni_Face", face},
                        {"uni_Roughness", levels > 1 ? float(level) / (levels - 1) : 0.0f}
                    },
                    .textures = {{sampler, source}}
                });
            }
        }
        context.end_pass();
    }

    Lighting bake_lighting(Context& context, const Image& panorama, const std::shared_ptr<VertexBuffer>& triangle)
    {
        auto environment = create_cube_target(context, 256, true);
        auto irradiance  = create_cube_target(context, 32, false);
        auto reflection  = create_cube_target(context, 128, true);

        bake_cube(context, environment, load_program(context, "panorama.frag"), triangle, "uni_Panorama", upload_image(context, panorama));
        // Generate source mips only after all six base faces have been rendered.
        environment->get_color_texture()->generate_mipmaps();
        bake_cube(context, irradiance, load_program(context, "irradiance.frag"), triangle, "uni_Environment", environment->get_color_texture());
        bake_cube(context, reflection, load_program(context, "prefilter.frag"), triangle, "uni_Environment", environment->get_color_texture(), 8);

        auto brdf = context.create_frame_buffer({
            .colors = {{0, {Texture::Specs{
                .format = Texture::Format::RG32F,
                .size   = {128, 128, 1}
            }}}}
        });
        context.start_pass({
            .id              = "Integrate BRDF",
            .target          = brdf,
            .shader          = load_program(context, "brdf.frag"),
            .state = {
                .depth = {.test = false, .write = false},
                .blend = {.enabled = false}
            }
        });
        context.draw({.mesh = triangle});
        context.end_pass();

        return {
            .environment = environment->get_color_texture(),
            .irradiance  = irradiance->get_color_texture(),
            .reflection  = reflection->get_color_texture(),
            .brdf        = brdf->get_color_texture()
        };
    }

    // Garden scene and rendering stages

    // Fully prepared by construction. The context must outlive the scene.
    // Rendering targets the window back buffer; the test owns swaps and assertions.
    class GardenScene
    {
    public:
        GardenScene(Context& context, const Image& panorama, glm::uvec2 resolution);

        void render();
        void render_environment_preview();

        std::shared_ptr<Texture> get_hdr_texture() const;

    private:
        void render_sky();
        void render_materials();
        void draw_material(const std::shared_ptr<VertexBuffer>& mesh, const Material& material, const glm::mat4& model, bool ground);
        void tone_map();

        Context&                      context;
        const glm::vec3               camera        = {4, 2.8f, 6};
        const glm::vec3               sphere_center = {0, 1.01f, 0};
        const glm::mat4               view;
        const glm::mat4               projection;
        std::shared_ptr<VertexBuffer> triangle;
        std::shared_ptr<VertexBuffer> plane;
        std::shared_ptr<VertexBuffer> ball;
        Lighting                      lighting;
        Material                      ground_material;
        Material                      wood_material;
        std::shared_ptr<FrameBuffer>   target;
        std::shared_ptr<Shader>        sky_shader;
        std::shared_ptr<Shader>        material_shader;
        std::shared_ptr<Shader>        tonemap_shader;
        std::shared_ptr<Shader>        preview_shader;
    };

    std::shared_ptr<FrameBuffer> create_scene_target(Context& context, glm::uvec2 resolution)
    {
        return context.create_frame_buffer({
            .colors = {{0, {Texture::Specs{
                .format = Texture::Format::RGBA32F,
                .size   = {resolution, 1}
            }}}},
            .depth = {Texture::Specs{
                .format = Texture::Format::DEPTH_COMPONENT24,
                .size   = {resolution, 1}
            }}
        });
    }

    GardenScene::GardenScene(Context& context, const Image& panorama, glm::uvec2 resolution)
    : context(context),
      view(glm::lookAt(camera, glm::vec3(0, 0.8f, 0), glm::vec3(0, 1, 0))),
      projection(glm::perspective(glm::radians(48.0f), float(resolution.x) / resolution.y, 0.1f, 100.0f)),
      triangle(create_fullscreen_triangle(context)),
      plane(create_ground(context)),
      ball(create_sphere(context)),
      lighting(bake_lighting(context, panorama, triangle)),
      ground_material(load_material(context, "leaves_forest_ground", false, 0.0f)),
      wood_material(load_material(context, "lacquered_cherry_wood", true, 1.0f)),
      target(create_scene_target(context, resolution)),
      sky_shader(load_program(context, "sky.frag")),
      material_shader(load_program(context, "material.frag", "mesh.vert")),
      tonemap_shader(load_program(context, "tonemap.frag")),
      preview_shader(load_program(context, "preview.frag"))
    {
        context.set_viewport({.size = resolution});
    }

    void GardenScene::render()
    {
        render_sky();
        render_materials();
        tone_map();
    }

    void GardenScene::render_sky()
    {
        context.start_pass({
            .id     = "Garden Sky",
            .target = target,
            .shader = sky_shader,
            .uniforms = {
                {"uni_InverseViewProjection", glm::inverse(projection * view)},
                {"uni_Camera", camera}
            },
            .state = {
                .depth = {.test = false, .write = false},
                .blend = {.enabled = false}
            }
        });
        context.clear({.depth = 1.0f});
        context.draw({.mesh = triangle, .textures = {{"uni_Environment", lighting.environment}}});
        context.end_pass();
    }

    void GardenScene::render_materials()
    {
        context.start_pass({
            .id     = "Garden Materials",
            .target = target,
            .shader = material_shader,
            .uniforms = {
                {"uni_Projection", projection},
                {"uni_View", view},
                {"uni_Camera", camera},
                {"uni_SphereCenter", sphere_center}
            },
            .state = {.blend = {.enabled = false}}
        });
        draw_material(plane, ground_material, glm::mat4(1), true);
        draw_material(ball, wood_material, glm::translate(glm::mat4(1), sphere_center), false);
        context.end_pass();
    }

    void GardenScene::draw_material(const std::shared_ptr<VertexBuffer>& mesh, const Material& material, const glm::mat4& model, bool ground)
    {
        context.draw({
            .mesh = mesh,
            .uniforms = {
                {"uni_Model", model},
                {"uni_UseARM", material.use_arm},
                {"uni_Ground", ground},
                {"uni_Clearcoat", material.clearcoat}
            },
            .textures = {
                {"uni_Albedo", material.albedo},
                {"uni_Normal", material.normal},
                {"uni_Surface", material.surface},
                {"uni_Irradiance", lighting.irradiance},
                {"uni_Reflection", lighting.reflection},
                {"uni_BRDF", lighting.brdf}
            }
        });
    }

    void GardenScene::tone_map()
    {
        context.start_pass({
            .id              = "Tone Map",
            .shader          = tonemap_shader,
            .uniforms        = {{"uni_Exposure", 1.0f}},
            .state = {
                .depth = {.test = false, .write = false},
                .blend = {.enabled = false}
            },
            .viewport = Context::Viewport{.size = target->get_size()}
        });
        context.draw({.mesh = triangle, .textures = {{"uni_HDR", get_hdr_texture()}}});
        context.end_pass();
    }

    void GardenScene::render_environment_preview()
    {
        context.start_pass({
            .id              = "Cubemap Preview",
            .shader          = preview_shader,
            .uniforms        = {{"uni_Exposure", 1.0f}},
            .state = {
                .depth = {.test = false, .write = false},
                .blend = {.enabled = false}
            },
            .viewport = Context::Viewport{.size = target->get_size()}
        });
        context.draw({.mesh = triangle, .textures = {{"uni_Environment", lighting.environment}}});
        context.end_pass();
    }

    std::shared_ptr<Texture> GardenScene::get_hdr_texture() const
    {
        return target->get_color_texture();
    }
}

TEST(pbr, garden_materials)
{
    using namespace glow;
    using namespace glow::test;

    const auto panorama = Image(get_test_input() / "chinese_garden_1k.exr");

    auto window  = Window({960, 720});
    auto context = Context({.resolver = reinterpret_cast<GLADloadproc>(SDL_GL_GetProcAddress)});
    const auto resolution = window.get_resolution();
    auto scene = pbr::GardenScene(context, panorama, resolution);

    scene.render();
    window.swap();

    // compare() accumulates pixel error; allow an average difference of 0.0001 per pixel.
    EXPECT_IMAGE_REF_NEAR(window.screenshot(), 0.0001f * resolution.x * resolution.y);
}
