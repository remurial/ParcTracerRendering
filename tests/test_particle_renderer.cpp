// Keep the test assertions active in optimized builds too.
#ifdef NDEBUG
#undef NDEBUG
#endif

#include "parc_tracer/particle_renderer.hpp"

#include <cassert>
#include <cmath>
#include <cstddef>

using parc_tracer::Aabb;
using parc_tracer::Camera;
using parc_tracer::Particle;
using parc_tracer::ParticleRenderer;
using parc_tracer::RenderMode;
using parc_tracer::RendererSettings;
using parc_tracer::Vec3;
using parc_tracer::Vertex;

namespace {

bool near(float a, float b) {
    return std::fabs(a - b) < 1.0e-4f;
}

void size_cap_and_output_capacity() {
    RendererSettings settings;
    settings.max_particle_size = 2.0f;
    ParticleRenderer renderer(settings);
    Particle particles[2];
    particles[0].size = 10.0f;
    particles[1].position.x = 2.0f;

    Vertex vertices[4];
    const auto result =
        renderer.render(particles, 2, Camera{}, nullptr, vertices, 4);

    assert(result.rendered_particles == 1);
    assert(result.vertex_count == 4);
    assert(result.truncated);
    assert(near(vertices[0].position.x, -1.0f));
    assert(near(vertices[2].position.y, 1.0f));
}

void uv_animation_selects_wrapped_frame() {
    RendererSettings settings;
    settings.uv_columns = 2;
    settings.uv_rows = 2;
    settings.animation_cycles = 1.0f;
    ParticleRenderer renderer(settings);
    Particle particle;
    particle.age_seconds = 0.75f;
    particle.lifetime_seconds = 1.0f;
    particle.first_frame = 3;
    Vertex vertices[4];

    const auto result =
        renderer.render(&particle, 1, Camera{}, nullptr, vertices, 4);

    assert(result.rendered_particles == 1);
    assert(near(vertices[0].uv.x, 0.0f));
    assert(near(vertices[0].uv.y, 0.0f));
    assert(near(vertices[2].uv.x, 0.5f));
    assert(near(vertices[2].uv.y, 0.5f));
}

void stretched_mode_uses_bounded_motion_and_view_culling() {
    RendererSettings settings;
    settings.render_mode = RenderMode::StretchedBillboard;
    settings.motion_stretch = 1.0f;
    settings.max_stretch_ratio = 3.0f;
    ParticleRenderer renderer(settings);
    Particle particle;
    particle.position = {0.0f, 0.0f, 0.0f};
    particle.previous_position = {0.0f, -10.0f, 0.0f};
    Aabb view{{-0.1f, 1.2f, -1.0f}, {0.1f, 1.4f, 1.0f}};
    Vertex vertices[4];

    const auto result =
        renderer.render(&particle, 1, Camera{}, &view, vertices, 4);

    assert(result.rendered_particles == 1);
    assert(near(vertices[2].position.y - vertices[1].position.y, 3.0f));

    Aabb outside{{5.0f, 5.0f, 5.0f}, {6.0f, 6.0f, 6.0f}};
    const auto culled =
        renderer.render(&particle, 1, Camera{}, &outside, vertices, 4);
    assert(culled.culled_particles == 1);
    assert(culled.vertex_count == 0);
}

void camera_velocity_contributes_to_stretch() {
    RendererSettings settings;
    settings.render_mode = RenderMode::StretchedBillboard;
    settings.camera_velocity_stretch = 1.0f;
    settings.max_stretch_ratio = 2.5f;
    ParticleRenderer renderer(settings);
    Particle particle;
    Camera camera;
    camera.velocity = {3.0f, 0.0f, 0.0f};
    Vertex vertices[4];

    const auto result =
        renderer.render(&particle, 1, camera, nullptr, vertices, 4);

    assert(result.rendered_particles == 1);
    assert(near(std::fabs(vertices[2].position.x - vertices[1].position.x),
                2.5f));
}

void view_culling_keeps_visible_quad_corners() {
    ParticleRenderer renderer;
    Particle particle;
    particle.size = 2.0f;
    Aabb view{{0.99f, 0.99f, -0.01f}, {1.01f, 1.01f, 0.01f}};
    Vertex vertices[4];

    const auto result =
        renderer.render(&particle, 1, Camera{}, &view, vertices, 4);

    assert(result.rendered_particles == 1);
    assert(result.culled_particles == 0);
}

void renderer_bounds_and_enablement_are_respected() {
    RendererSettings settings;
    settings.has_bounds = true;
    settings.bounds = {{-1.0f, -1.0f, -1.0f}, {1.0f, 1.0f, 1.0f}};
    settings.material_id = 42;
    settings.sorting_layer = 2;
    settings.sorting_order = 7;
    ParticleRenderer renderer(settings);
    Particle particle;
    Vertex vertices[4];
    Aabb outside{{2.0f, 2.0f, 2.0f}, {3.0f, 3.0f, 3.0f}};

    const auto culled =
        renderer.render(&particle, 1, Camera{}, &outside, vertices, 4);
    assert(!culled.renderer_visible);
    assert(culled.vertex_count == 0);
    assert(culled.material_id == 42);
    assert(culled.sorting_layer == 2);
    assert(culled.sorting_order == 7);

    settings.enabled = false;
    renderer.set_settings(settings);
    const auto disabled =
        renderer.render(&particle, 1, Camera{}, nullptr, vertices, 4);
    assert(!disabled.renderer_visible);
}

void invalid_particles_are_skipped() {
    ParticleRenderer renderer;
    Particle particles[2];
    particles[1].size = -1.0f;
    Vertex vertices[8];

    const auto result =
        renderer.render(particles, 2, Camera{}, nullptr, vertices, 8);

    assert(result.rendered_particles == 1);
    assert(result.invalid_particles == 1);
}

}  // namespace

int main() {
    size_cap_and_output_capacity();
    uv_animation_selects_wrapped_frame();
    stretched_mode_uses_bounded_motion_and_view_culling();
    camera_velocity_contributes_to_stretch();
    view_culling_keeps_visible_quad_corners();
    renderer_bounds_and_enablement_are_respected();
    invalid_particles_are_skipped();
}
