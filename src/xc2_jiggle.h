// SPDX-License-Identifier: GPL-3.0-or-later
// Hair, cloth and jiggle bones above 60 fps ([xc2] fps = 90 or 120), and when they run away.
//
// The solver moves the particles of a system in the model's space. Three of its numbers are per frame, not per second, and the
// Switch 2 Edition's frame is 1/60 s:
//   main+0x941300   the integrator: a particle keeps 1 - damping of its speed each step. At 120 fps more is lost per second: no bounce.
//   main+0x93e734   how far the model moved since the last frame, limited to manager+0x1a0 (0.1), pushes the particles back. The top
//   main+0x93e8f0   speed that limit stands for doubles with the rate (the second place: the same comparison after a slow square root).
//   main+0x93e894   The pull towards the pose shrinks with the square of the step and the push does not, so hair and cloth trail further
//                   behind, or lie flat. Here both the position and the turn of the push are complete.
// With r = step * 60 (at most 1): speed kept = (1 - damping)^r, limit * r, push * r. At 60 fps and below nothing changes.
//
// The guard: a system whose bone jumps can grow every step until its numbers overflow, and the game stops with a failed assertion. A
// system with a particle over 100 units from its pose, or not finite, is put on its pose, at rest.
//
// Both after AksharDP/xc2-recomp (MIT; commits 0df0233 and e2e4772), which has them for the Switch 1 version and its 30 fps.
// [xc2] jiggle_rate = false and [xc2] jiggle_guard = false turn them off.
#pragma once
#include <atomic>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstring>

#include "nxrt/abi.h"
#include "nxrt/config.h"
#include "nxrt/hooks.h"
#include "nxrt/log.h"

namespace xc2::jiggle {

struct Particle {               // 0xb0 bytes
    float position[4], unused10[4], previous[4], unused30[8], result[4], force[4], target[4], unused80[12];
};
static_assert(sizeof(Particle) == 0xb0 && offsetof(Particle, previous) == 0x20 && offsetof(Particle, result) == 0x50 &&
              offsetof(Particle, force) == 0x60 && offsetof(Particle, target) == 0x70);

struct Shape {                  // what a particle is made of, 0x28 bytes
    float unused0[6], damping, unused1c[2];
    uint16_t flags, unused26;   // bit 0: held on its pose
};
static_assert(sizeof(Shape) == 0x28 && offsetof(Shape, damping) == 0x18 && offsetof(Shape, flags) == 0x24);

struct System {
    const Shape* const* shapes;
    uint64_t unused8;
    Particle *begin, *end;
};

constexpr float kRunaway = 100.0f;

// The step in frames of 1/60 s, at most 1: also 1 for a step that makes no sense, and within 1% of 60 fps.
inline float share(float step) {
    const float r = step * 60.0f;
    return r > 0.0f && r < 0.99f ? r : 1.0f;
}

inline bool finite3(const float* v) { return std::isfinite(v[0]) && std::isfinite(v[1]) && std::isfinite(v[2]); }

inline bool ran_away(const Particle& p) {
    const float x = p.position[0] - p.target[0], y = p.position[1] - p.target[1], z = p.position[2] - p.target[2];
    return !(x * x + y * y + z * z <= kRunaway * kRunaway) || !finite3(p.previous);
}

// Puts a system that ran away on its pose. False: nothing to do.
inline bool guard(System& s) {
    bool found = false;
    for (const Particle* p = s.begin; p < s.end && !found; ++p) found = ran_away(*p);
    if (!found) return false;
    for (Particle* p = s.begin; p < s.end; ++p) {
        if (!finite3(p->target)) continue;      // nothing to put it on
        std::memcpy(p->position, p->target, 12);
        std::memcpy(p->previous, p->target, 12);
        std::memcpy(p->result, p->target, 12);
        std::memset(p->force, 0, 12);
    }
    return true;
}

// main+0x941300 with the speed kept for a step of `r` frames.
inline void integrate(System& s, float last_step, float step, float r) {
    const float ratio = step / last_step, square = step * step;
    const Shape* shape = *s.shapes;
    float damping = 0, keep = 1;
    for (Particle* p = s.begin; p < s.end; ++p, ++shape) {
        if (shape->flags & 1) {
            std::memcpy(p->result, p->target, 12);
            continue;
        }
        if (shape->damping != damping) {        // mostly the same all along a system
            damping = shape->damping;
            keep = 1.0f - damping;
            if (r < 1.0f && keep > 0.0f) keep = std::pow(keep, r);
        }
        for (int i = 0; i < 3; ++i)
            p->result[i] = p->force[i] * square + (p->position[i] + (p->position[i] - p->previous[i]) * keep * ratio);
    }
}

inline bool g_rate = true, g_guard = true;

// Entry of main+0x941300: x0 = the system, s0 = the last step, s1 = this one.
inline int on_integrate(::Ctx* c, uint64_t, void*) {
    System& s = *reinterpret_cast<System*>(c->x[0]);
    if (g_guard && guard(s)) {
        static std::atomic<int> times{0};
        const int n = times.fetch_add(1, std::memory_order_relaxed) + 1;
        if (n <= 5) NXLOG_I("xc2", "hair and cloth: a system ran away and is back on its pose (%d so far)", n);
    }
    const float r = g_rate ? share(c->v[1].f[0]) : 1.0f;
    if (r >= 1.0f) return 0;
    integrate(s, c->v[0].f[0], c->v[1].f[0], r);
    return 1;
}

// The step inside main+0x93e4a0. Its one caller (main+0x16768c) keeps the frame's data in x20 and the object in x19, saved on entry, and
// passes the solver [x20 + 4] * [x19 + 0x24].
inline float push_share(const ::Ctx* c) {
    uint64_t saved[2];
    std::memcpy(saved, reinterpret_cast<const void*>(c->x[31] + 0x70), 16);
    float step, speed;
    std::memcpy(&step, reinterpret_cast<const void*>(saved[0] + 4), 4);
    std::memcpy(&speed, reinterpret_cast<const void*>(saved[1] + 0x24), 4);
    return share(step * speed);
}

inline void scale_push(float* move, float* turn, float r) {
    for (int i = 0; i < 3; ++i) move[i] *= r;
    for (int i = 0; i < 3; ++i) turn[i] *= r;
    const float rest = 1.0f - (turn[0] * turn[0] + turn[1] * turn[1] + turn[2] * turn[2]);
    turn[3] = std::copysign(std::sqrt(rest > 0.0f ? rest : 0.0f), turn[3]);
}

inline void on_limit(::Ctx* c, uint64_t, void*) { c->v[1].f[0] *= push_share(c); }
inline void on_push(::Ctx* c, uint64_t, void*) {
    const float r = push_share(c);
    if (r < 1.0f) scale_push(reinterpret_cast<float*>(c->x[31] + 0x20), reinterpret_cast<float*>(c->x[31] + 0x30), r);
}

inline void install(uint64_t main_base) {
    g_rate = nxrt::config_get_bool("xc2", "jiggle_rate", true);
    g_guard = nxrt::config_get_bool("xc2", "jiggle_guard", true);
    if (g_rate || g_guard) nxrt::hook_add_entry(main_base + 0x941300, on_integrate);
    if (g_rate) {
        nxrt::hook_add_inline(main_base + 0x93e734, on_limit);
        nxrt::hook_add_inline(main_base + 0x93e8f0, on_limit);
        nxrt::hook_add_inline(main_base + 0x93e894, on_push);
    }
}

}  // namespace xc2::jiggle
