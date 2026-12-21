#include "parc_tracer/particle_renderer.hpp"

#include <cstdint>
#include <vector>

#pragma pack(push, 4)
struct CPT_Particle {
    float px, py, pz;
    float ppx, ppy, ppz;
    float r, g, b, a;
    float size;
    float rotation_radians;
    float age_seconds;
    float lifetime_seconds;
    std::uint32_t first_frame;
};

struct CPT_Vertex {
    float px, py, pz;
    float u, v;
    float r, g, b, a;
};
#pragma pack(pop)

extern "C" {

    __declspec(dllexport) int ParcTracer_GetVersion()
    {
        return 1;
    }

    __declspec(dllexport) int ParcTracer_RenderParticles(
        const CPT_Particle* particles,
        int particle_count,
        float cam_rx, float cam_ry, float cam_rz,
        float cam_ux, float cam_uy, float cam_uz,
        float cam_fx, float cam_fy, float cam_fz,
        float cam_vx, float cam_vy, float cam_vz,
        int render_mode,
        float max_particle_size,
        float motion_stretch,
        float camera_velocity_stretch,
        float max_stretch_ratio,
        CPT_Vertex* out_vertices,
        int max_vertices)
    {
        if (particle_count <= 0 || particles == nullptr ||
            out_vertices == nullptr || max_vertices < 4) {
            return 0;
        }

        parc_tracer::RendererSettings settings;
        settings.enabled = true;
        settings.visible = true;
        settings.render_mode = (render_mode == 1)
            ? parc_tracer::RenderMode::StretchedBillboard
            : parc_tracer::RenderMode::Billboard;
        settings.max_particle_size = max_particle_size;
        settings.motion_stretch = motion_stretch;
        settings.camera_velocity_stretch = camera_velocity_stretch;
        settings.max_stretch_ratio = max_stretch_ratio;
        settings.has_bounds = false;

        parc_tracer::ParticleRenderer renderer(settings);

        parc_tracer::Camera camera;
        camera.right = { cam_rx, cam_ry, cam_rz };
        camera.up = { cam_ux, cam_uy, cam_uz };
        camera.forward = { cam_fx, cam_fy, cam_fz };
        camera.velocity = { cam_vx, cam_vy, cam_vz };

        static std::vector<parc_tracer::Particle> native_particles;
        native_particles.resize(static_cast<std::size_t>(particle_count));

        for (int i = 0; i < particle_count; ++i) {
            const CPT_Particle& s = particles[i];
            parc_tracer::Particle& d = native_particles[i];
            d.position = { s.px, s.py, s.pz };
            d.previous_position = { s.ppx, s.ppy, s.ppz };
            d.color = { s.r, s.g, s.b, s.a };
            d.size = s.size;
            d.rotation_radians = s.rotation_radians;
            d.age_seconds = s.age_seconds;
            d.lifetime_seconds = s.lifetime_seconds;
            d.first_frame = s.first_frame;
        }

        static std::vector<parc_tracer::Vertex> native_out;
        native_out.resize(static_cast<std::size_t>(max_vertices));

        const auto result = renderer.render(
            native_particles.data(),
            native_particles.size(),
            camera,
            nullptr,
            native_out.data(),
            native_out.size()
        );

        const int count = static_cast<int>(result.vertex_count);
        for (int i = 0; i < count; ++i) {
            const parc_tracer::Vertex& v = native_out[i];
            out_vertices[i].px = v.position.x;
            out_vertices[i].py = v.position.y;
            out_vertices[i].pz = v.position.z;
            out_vertices[i].u = v.uv.x;
            out_vertices[i].v = v.uv.y;
            out_vertices[i].r = v.color.r;
            out_vertices[i].g = v.color.g;
            out_vertices[i].b = v.color.b;
            out_vertices[i].a = v.color.a;
        }

        return count;
    }

}