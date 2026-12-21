#include "parc_tracer/particle_renderer.hpp"

#include <array>
#include <iostream>

int main() {
    using namespace parc_tracer;

    RendererSettings settings;
    settings.max_particle_size = 24.0f;
    settings.render_mode = RenderMode::StretchedBillboard;
    settings.motion_stretch = 0.08f;
    settings.max_stretch_ratio = 2.5f;
    settings.uv_columns = 4;
    settings.uv_rows = 4;
    settings.material_id = 1;

    ParticleRenderer renderer(settings);
    std::array<Particle, 2> particles{};
    particles[0].position = {-1.0f, 0.0f, 0.0f};
    particles[0].previous_position = {-1.0f, -0.5f, 0.0f};
    particles[0].size = 8.0f;
    particles[0].age_seconds = 0.4f;
    particles[0].lifetime_seconds = 1.0f;
    particles[1].position = {1.0f, 0.25f, 0.0f};
    particles[1].previous_position = {1.0f, 0.0f, 0.0f};
    particles[1].size = 12.0f;
    particles[1].age_seconds = 0.7f;
    particles[1].lifetime_seconds = 1.0f;

    std::array<Vertex, particles.size() * 4> vertices{};
    const RenderResult batch = renderer.render(
        particles.data(), particles.size(), Camera{}, nullptr, vertices.data(),
        vertices.size());
    std::cout << "Generated " << batch.vertex_count << " vertices for "
              << batch.rendered_particles << " particles (material "
              << batch.material_id << ").\n";
}
