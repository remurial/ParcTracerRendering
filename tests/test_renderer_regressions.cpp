#include "parc_tracer/particle_renderer.hpp"

#include <cmath>
#include <cstdio>

using namespace parc_tracer;

namespace {

int failures = 0;

// These checks run in Release builds too.
void check(bool condition, const char* name) {
    if (!condition) {
        std::fprintf(stderr, "FAIL %s\n", name);
        ++failures;
    }
}

bool near(float a, float b) {
    return std::abs(a - b) < 1.0e-5f;
}

void inclusive_corner() {
    Particle particle;
    particle.size = 2.0f;
    Vertex vertices[4];
    ParticleRenderer renderer;
    Aabb view{{1, 1, -1}, {2, 2, 1}};
    auto batch = renderer.render(&particle, 1, Camera{}, &view, vertices, 4);
    check(batch.vertex_count == 4 && batch.culled_particles == 0 &&
              vertices[2].position.x == 1 && vertices[2].position.y == 1,
          "QA-01 corner on the inclusive boundary");

    view.min.x = 1.01f;
    batch = renderer.render(&particle, 1, Camera{}, &view, vertices, 4);
    check(batch.vertex_count == 0 && batch.culled_particles == 1,
          "QA-01 corner outside the bounding sphere");

    view.min.y = 3;
    batch = renderer.render(&particle, 1, Camera{}, &view, vertices, 4);
    check(batch.vertex_count == 0 && batch.culled_particles == 1,
          "QA-01 invalid view remains rejected");
}

void motion_axes() {
    RendererSettings settings;
    settings.render_mode = RenderMode::StretchedBillboard;
    settings.motion_stretch = 1;
    ParticleRenderer renderer(settings);
    Particle particle;
    Vertex vertices[4];
    const auto has_axis = [&](float x, float y) {
        const auto batch = renderer.render(&particle, 1, Camera{}, nullptr, vertices, 4);
        return batch.vertex_count == 4 &&
               near(vertices[2].position.x - vertices[1].position.x, x) &&
               near(vertices[2].position.y - vertices[1].position.y, y);
    };

    particle.previous_position = {-0.002f, 0, -2};
    check(has_axis(3, 0), "QA-02 horizontal control");
    particle.previous_position.x = -0.0005f;
    check(has_axis(3, 0), "QA-02 small positive projection");
    particle.previous_position.x = 0.0005f;
    check(has_axis(-3, 0), "QA-02 small negative projection");
    particle.previous_position.x = 0;
    check(has_axis(0, 3), "QA-02 zero projection fallback");

    particle.previous_position = {1e20f, 0, 0};
    settings.motion_stretch = 0;
    renderer.set_settings(settings);
    check(has_axis(0, 1), "QA-04 disabled particle contribution");
    settings.motion_stretch = 1e-20f;
    renderer.set_settings(settings);
    check(has_axis(-2, 0), "QA-04 weighted finite displacement");

    particle.previous_position = {};
    Camera camera;
    camera.velocity = {1e20f, 0, 0};
    const auto batch = renderer.render(&particle, 1, camera, nullptr, vertices, 4);
    check(batch.vertex_count == 4 &&
              near(vertices[2].position.y - vertices[1].position.y, 1),
          "QA-04 disabled camera contribution");
}

void sphere_range() {
    const Aabb box{{-1, -1, -1}, {1, 1, 1}};
    check(!box.intersects_sphere({3e20f, 0, 0}, 1e20f), "QA-03 distant sphere");
    check(box.intersects_sphere({3e20f, 0, 0}, 4e20f), "QA-03 overlapping sphere");
    check(!Aabb{}.intersects_sphere({3e-30f, 0, 0}, 1e-30f), "QA-03 tiny sphere");
}

// The host supplies the particle states. These are representative inputs
// for four effects, without a simulation, texture or graphics backend.
void effect_inputs(const char* name, RenderMode mode, float dy, float size, Color tint) {
    RendererSettings settings;
    settings.render_mode = mode;
    settings.motion_stretch = 1;
    settings.uv_columns = 4;
    ParticleRenderer renderer(settings);
    Particle particle;
    particle.position.y = dy;
    particle.size = size;
    particle.color = tint;
    particle.lifetime_seconds = 2;
    particle.age_seconds = 1;
    Vertex vertices[4];
    const auto draw = [&] {
        return renderer.render(&particle, 1, Camera{}, nullptr, vertices, 4);
    };
    const auto batch = draw();
    const float height = mode == RenderMode::Billboard ? size : size * (1 + std::abs(dy));
    const float signed_height = mode == RenderMode::Billboard || dy > 0 ? height : -height;
    check(batch.vertex_count == 4 && !batch.truncated &&
              near(vertices[2].position.y - vertices[1].position.y, signed_height) &&
              near((vertices[2].position.y + vertices[0].position.y) / 2, dy) &&
              near(vertices[0].uv.x, 0.5f), name);
    for (const auto& v : vertices) {
        check(v.color.r == tint.r && v.color.g == tint.g &&
                  v.color.b == tint.b && v.color.a == tint.a, name);
    }

    settings.enabled = false;
    renderer.set_settings(settings);
    check(draw().vertex_count == 0, "stop");
    settings.enabled = true;
    renderer.set_settings(settings);
    particle.size *= 0.5f;
    particle.color.a *= 0.5f;
    particle.age_seconds = particle.lifetime_seconds;
    check(draw().vertex_count == 4 && near(vertices[0].uv.x, 0) &&
              near(vertices[0].color.a, tint.a * 0.5f) &&
              near(vertices[2].position.y - vertices[1].position.y, signed_height / 2),
          "restart with changed size, alpha and wrapped frame");
}

}  // namespace

int main() {
    inclusive_corner();
    motion_axes();
    sphere_range();
    effect_inputs("fire", RenderMode::StretchedBillboard, 0.5f, 1, {1, 0.4f, 0, 0.9f});
    effect_inputs("smoke", RenderMode::Billboard, 0.2f, 2, {0.5f, 0.5f, 0.5f, 0.4f});
    effect_inputs("rain", RenderMode::StretchedBillboard, -2, 0.1f, {0.4f, 0.6f, 1, 0.8f});
    effect_inputs("snow", RenderMode::Billboard, -0.25f, 0.3f, {1, 1, 1, 1});
    return failures == 0 ? 0 : 1;
}
