#include "parc_tracer/particle_renderer.hpp"

#include <algorithm>
#include <cmath>

namespace parc_tracer {
namespace {

constexpr float kEpsilon = 1.0e-6f;

Vec3 add(Vec3 a, Vec3 b) noexcept {
    return {a.x + b.x, a.y + b.y, a.z + b.z};
}

Vec3 subtract(Vec3 a, Vec3 b) noexcept {
    return {a.x - b.x, a.y - b.y, a.z - b.z};
}

Vec3 scale(Vec3 value, float amount) noexcept {
    return {value.x * amount, value.y * amount, value.z * amount};
}

float dot(Vec3 a, Vec3 b) noexcept {
    return a.x * b.x + a.y * b.y + a.z * b.z;
}

double square(double value) noexcept {
    return value * value;
}

double length_squared(Vec3 value) noexcept {
    return square(value.x) + square(value.y) + square(value.z);
}

// Subtract in double too, since two finite float coordinates can be far apart.
double distance_squared(const Aabb& box, Vec3 point) noexcept {
    const auto gap = [](double x, double low, double high) {
        return x - std::clamp(x, low, high);
    };
    return square(gap(point.x, box.min.x, box.max.x)) +
           square(gap(point.y, box.min.y, box.max.y)) +
           square(gap(point.z, box.min.z, box.max.z));
}

bool finite(Vec3 value) noexcept {
    return std::isfinite(value.x) && std::isfinite(value.y) &&
           std::isfinite(value.z);
}

bool finite(Color value) noexcept {
    return std::isfinite(value.r) && std::isfinite(value.g) &&
           std::isfinite(value.b) && std::isfinite(value.a);
}

bool finite(const Particle& particle) noexcept {
    return finite(particle.position) && finite(particle.previous_position) &&
           finite(particle.color) && std::isfinite(particle.size) &&
           std::isfinite(particle.rotation_radians) &&
           std::isfinite(particle.age_seconds) &&
           std::isfinite(particle.lifetime_seconds);
}

Vec3 normalized_or(Vec3 value, Vec3 fallback) noexcept {
    const double magnitude_squared = length_squared(value);
    if (!std::isfinite(magnitude_squared) || magnitude_squared <= square(kEpsilon)) {
        return fallback;
    }
    return scale(value, static_cast<float>(1.0 / std::sqrt(magnitude_squared)));
}

float finite_nonnegative(float value) noexcept {
    return std::isfinite(value) ? std::max(0.0f, value) : 0.0f;
}

float finite_positive(float value) noexcept {
    return std::isfinite(value) && value > 0.0f ? value : 0.0f;
}

struct Axes {
    Vec3 right;
    Vec3 up;
};

Axes make_axes(const Particle& particle,
               const Camera& camera,
               const RendererSettings& settings) noexcept {
    const Vec3 right = normalized_or(camera.right, {1.0f, 0.0f, 0.0f});
    const Vec3 up = normalized_or(camera.up, {0.0f, 1.0f, 0.0f});
    const float angle = std::isfinite(particle.rotation_radians)
                            ? particle.rotation_radians
                            : 0.0f;
    const float cosine = std::cos(angle);
    const float sine = std::sin(angle);

    if (settings.render_mode != RenderMode::StretchedBillboard) {
        return {
            add(scale(right, cosine), scale(up, sine)),
            add(scale(up, cosine), scale(right, -sine)),
        };
    }

    Vec3 motion = subtract(particle.position, particle.previous_position);
    Vec3 camera_motion = scale(camera.velocity, -1.0f);
    if (!finite(motion)) {
        motion = {};
    }
    if (!finite(camera_motion)) {
        camera_motion = {};
    }
    const Vec3 weighted_motion =
        scale(motion, finite_nonnegative(settings.motion_stretch));
    const Vec3 weighted_camera =
        scale(camera_motion, finite_nonnegative(settings.camera_velocity_stretch));
    const Vec3 screen_motion = add(weighted_motion, weighted_camera);
    const float horizontal = dot(screen_motion, right);
    const float vertical = dot(screen_motion, up);
    const double projected_squared = square(horizontal) + square(vertical);

    if (!std::isfinite(projected_squared) || projected_squared <= square(kEpsilon)) {
        return {
            add(scale(right, cosine), scale(up, -sine)),
            add(scale(right, sine), scale(up, cosine)),
        };
    }

    const Vec3 long_axis =
        normalized_or(add(scale(right, horizontal), scale(up, vertical)), up);
    const Vec3 side_axis =
        normalized_or(add(scale(right, vertical), scale(up, -horizontal)), right);
    return {side_axis, long_axis};
}

std::uint64_t frame_for(const Particle& particle,
                        const RendererSettings& settings,
                        std::uint64_t frame_count) noexcept {
    if (frame_count <= 1) {
        return 0;
    }

    double progress = 0.0;
    if (particle.lifetime_seconds > 0.0f) {
        progress = std::clamp(static_cast<double>(particle.age_seconds) /
                                  static_cast<double>(particle.lifetime_seconds),
                              0.0, 1.0);
    }
    const double cycles = static_cast<double>(
        finite_nonnegative(settings.animation_cycles));
    const double frame_advance =
        std::fmod(std::floor(progress * cycles * static_cast<double>(frame_count)),
                  static_cast<double>(frame_count));
    const auto offset = static_cast<std::uint64_t>(frame_advance);
    return (static_cast<std::uint64_t>(particle.first_frame) + offset) % frame_count;
}

void write_quad(const Particle& particle,
                const Camera& camera,
                const RendererSettings& settings,
                float size,
                float stretch_ratio,
                std::uint64_t frame,
                Vertex* output) noexcept {
    const Axes axes = make_axes(particle, camera, settings);
    const float half_width = size * 0.5f;
    const float half_length = half_width * stretch_ratio;
    const Vec3 side = scale(axes.right, half_width);
    const Vec3 long_axis = scale(axes.up, half_length);

    const Vec3 bottom_left = add(subtract(particle.position, side), scale(long_axis, -1.0f));
    const Vec3 bottom_right = add(add(particle.position, side), scale(long_axis, -1.0f));
    const Vec3 top_right = add(add(particle.position, side), long_axis);
    const Vec3 top_left = add(subtract(particle.position, side), long_axis);

    const std::uint32_t columns = std::max<std::uint32_t>(1, settings.uv_columns);
    const std::uint32_t rows = std::max<std::uint32_t>(1, settings.uv_rows);
    const std::uint64_t column = frame % columns;
    const std::uint64_t row = frame / columns;
    const float u0 = static_cast<float>(column) / static_cast<float>(columns);
    const float u1 = static_cast<float>(column + 1) / static_cast<float>(columns);
    const float v0 = 1.0f - static_cast<float>(row + 1) / static_cast<float>(rows);
    const float v1 = 1.0f - static_cast<float>(row) / static_cast<float>(rows);

    output[0] = {bottom_left, {u0, v0}, particle.color};
    output[1] = {bottom_right, {u1, v0}, particle.color};
    output[2] = {top_right, {u1, v1}, particle.color};
    output[3] = {top_left, {u0, v1}, particle.color};
}

}  // namespace

bool Aabb::is_valid() const noexcept {
    return finite(min) && finite(max) && min.x <= max.x && min.y <= max.y &&
           min.z <= max.z;
}

bool Aabb::intersects(const Aabb& other) const noexcept {
    return is_valid() && other.is_valid() && min.x <= other.max.x &&
           max.x >= other.min.x && min.y <= other.max.y && max.y >= other.min.y &&
           min.z <= other.max.z && max.z >= other.min.z;
}

bool Aabb::intersects_sphere(Vec3 center, float radius) const noexcept {
    if (!is_valid() || !finite(center) || !std::isfinite(radius) || radius < 0.0f) {
        return false;
    }
    return distance_squared(*this, center) <= square(radius);
}

ParticleRenderer::ParticleRenderer(RendererSettings settings) noexcept
    : settings_(settings) {}

const RendererSettings& ParticleRenderer::settings() const noexcept {
    return settings_;
}

void ParticleRenderer::set_settings(RendererSettings settings) noexcept {
    settings_ = settings;
}

RenderResult ParticleRenderer::render(const Particle* particles,
                                      std::size_t particle_count,
                                      const Camera& camera,
                                      const Aabb* view_bounds,
                                      Vertex* output,
                                      std::size_t output_capacity) const noexcept {
    RenderResult result;
    result.material_id = settings_.material_id;
    result.sorting_layer = settings_.sorting_layer;
    result.sorting_order = settings_.sorting_order;
    result.bounds = settings_.bounds;

    if (!settings_.enabled || !settings_.visible ||
        (particle_count != 0 && particles == nullptr) ||
        finite_positive(settings_.max_particle_size) == 0.0f) {
        return result;
    }

    if (settings_.has_bounds && view_bounds != nullptr &&
        !settings_.bounds.intersects(*view_bounds)) {
        return result;
    }
    result.renderer_visible = true;

    const float size_limit = finite_positive(settings_.max_particle_size);
    const float maximum_stretch =
        std::max(1.0f, finite_positive(settings_.max_stretch_ratio));
    const std::uint32_t columns = std::max<std::uint32_t>(1, settings_.uv_columns);
    const std::uint32_t rows = std::max<std::uint32_t>(1, settings_.uv_rows);
    const std::uint64_t frame_count =
        static_cast<std::uint64_t>(columns) * static_cast<std::uint64_t>(rows);

    for (std::size_t index = 0; index < particle_count; ++index) {
        const Particle& particle = particles[index];
        if (!finite(particle) || particle.size <= 0.0f) {
            ++result.invalid_particles;
            continue;
        }

        const float size = std::min(particle.size, size_limit);
        float stretch_ratio = 1.0f;
        if (settings_.render_mode == RenderMode::StretchedBillboard) {
            Vec3 motion = subtract(particle.position, particle.previous_position);
            Vec3 camera_motion = camera.velocity;
            if (!finite(motion)) {
                motion = {};
            }
            if (!finite(camera_motion)) {
                camera_motion = {};
            }
            const double weighted_speed =
                std::sqrt(length_squared(motion)) *
                    finite_nonnegative(settings_.motion_stretch) +
                std::sqrt(length_squared(camera_motion)) *
                    finite_nonnegative(settings_.camera_velocity_stretch);
            stretch_ratio = static_cast<float>(
                std::min(1.0 + weighted_speed, static_cast<double>(maximum_stretch)));
        }

        // Compare squared distances directly. Rounding the half-diagonal to
        // float first can exclude a corner exactly on the inclusive boundary.
        if (view_bounds != nullptr &&
            (!view_bounds->is_valid() ||
             distance_squared(*view_bounds, particle.position) >
                 0.5 * square(static_cast<double>(size) * stretch_ratio))) {
            ++result.culled_particles;
            continue;
        }
        if (output == nullptr || output_capacity - result.vertex_count < 4) {
            result.truncated = true;
            break;
        }

        write_quad(particle, camera, settings_, size, stretch_ratio,
                   frame_for(particle, settings_, frame_count),
                   output + result.vertex_count);
        result.vertex_count += 4;
        ++result.rendered_particles;
    }
    return result;
}

}  // namespace parc_tracer
