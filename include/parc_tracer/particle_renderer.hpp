#pragma once

#include <cstddef>
#include <cstdint>

namespace parc_tracer {

struct Vec2 {
    float x = 0.0f;
    float y = 0.0f;
};

struct Vec3 {
    float x = 0.0f;
    float y = 0.0f;
    float z = 0.0f;
};

struct Color {
    float r = 1.0f;
    float g = 1.0f;
    float b = 1.0f;
    float a = 1.0f;
};

struct Aabb {
    Vec3 min{};
    Vec3 max{};

    bool is_valid() const noexcept;
    bool intersects(const Aabb& other) const noexcept;
    bool intersects_sphere(Vec3 center, float radius) const noexcept;
};

struct Particle {
    Vec3 position{};
    Vec3 previous_position{};
    Color color{};
    float size = 1.0f;
    float rotation_radians = 0.0f;
    float age_seconds = 0.0f;
    float lifetime_seconds = 1.0f;
    std::uint32_t first_frame = 0;
};

struct Camera {
    Vec3 right{1.0f, 0.0f, 0.0f};
    Vec3 up{0.0f, 1.0f, 0.0f};
    Vec3 forward{0.0f, 0.0f, 1.0f};
    Vec3 velocity{};
};

enum class RenderMode {
    Billboard,
    StretchedBillboard,
};

struct RendererSettings {
    bool enabled = true;
    bool visible = true;
    RenderMode render_mode = RenderMode::Billboard;
    std::uint32_t material_id = 0;
    std::int32_t sorting_layer = 0;
    std::int32_t sorting_order = 0;
    float max_particle_size = 100.0f;
    float motion_stretch = 0.0f;
    float camera_velocity_stretch = 0.0f;
    float max_stretch_ratio = 4.0f;
    std::uint32_t uv_columns = 1;
    std::uint32_t uv_rows = 1;
    float animation_cycles = 1.0f;
    bool has_bounds = false;
    Aabb bounds{};
};

struct Vertex {
    Vec3 position{};
    Vec2 uv{};
    Color color{};
};

struct RenderResult {
    std::size_t vertex_count = 0;
    std::size_t rendered_particles = 0;
    std::size_t culled_particles = 0;
    std::size_t invalid_particles = 0;
    bool renderer_visible = false;
    bool truncated = false;
    std::uint32_t material_id = 0;
    std::int32_t sorting_layer = 0;
    std::int32_t sorting_order = 0;
    Aabb bounds{};
};

class ParticleRenderer {
public:
    explicit ParticleRenderer(RendererSettings settings = {}) noexcept;

    const RendererSettings& settings() const noexcept;
    void set_settings(RendererSettings settings) noexcept;

    // Writes complete quads only. The caller owns and reuses the output buffer.
    // A null view_bounds disables per-particle view culling.
    RenderResult render(const Particle* particles,
                        std::size_t particle_count,
                        const Camera& camera,
                        const Aabb* view_bounds,
                        Vertex* output,
                        std::size_t output_capacity) const noexcept;

private:
    RendererSettings settings_;
};

}  // namespace parc_tracer
