// SPDX-License-Identifier: GPL-3.0-or-later
// What the game does once per frame instead of by the time that passed, above 60 fps (the rate itself: arm_frame_rate in xc2_boot.cpp; hair and
// cloth: xc2_jiggle.h).
//   main+0x7ceb88   the light follows the time of day by a tenth (s4) of the way per frame; x0 = the renderer, +0x1d48 the frame's length x 30
//
// At any rate, 60 too:
//   main+0x7e030c, 0x7e0338   the light changes to a new place's over some seconds: s0 = 1 / what is left, the part to go in this frame. What is
//                   left counts time (renderer+0x1d44) and the part counts frames, so shadows sweep across the ground after a cut and then creep.
#pragma once
#include <cstdint>
#include <cstring>

#include "nxrt/abi.h"
#include "nxrt/hooks.h"
#include "nxrt/monolith/frame_rate.h"

namespace xc2::frame_rate {
inline void on_time_of_day(::Ctx* c, uint64_t, void*) {
    float step;
    std::memcpy(&step, reinterpret_cast<const uint8_t*>(static_cast<uintptr_t>(c->x[0])) + 0x1d48, sizeof step);
    c->v[4].f[0] = nxrt::monolith::frame_rate::ease(c->v[4].f[0], step * 2);
}
inline void on_light(::Ctx* c, uint64_t, void*) {        // x19 = the scene's lights, +0x30 the renderer
    uint64_t renderer;
    float step;
    std::memcpy(&renderer, reinterpret_cast<const uint8_t*>(static_cast<uintptr_t>(c->x[19])) + 0x30, sizeof renderer);
    std::memcpy(&step, reinterpret_cast<const uint8_t*>(static_cast<uintptr_t>(renderer)) + 0x1d44, sizeof step);
    c->v[0].f[0] = nxrt::monolith::frame_rate::part_of_rest(c->v[0].f[0], step);
}
inline void install(uint64_t main_base) {
    nxrt::hook_add_inline(main_base + 0x7ceb88, on_time_of_day);
    for (const uint32_t at : {0x7e030cu, 0x7e0338u}) nxrt::hook_add_inline(main_base + at, on_light);
}
}  // namespace xc2::frame_rate
