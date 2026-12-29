// SPDX-License-Identifier: GPL-3.0-or-later
// What the game does once per frame instead of by the time that passed, above 60 fps (the rate itself: arm_frame_rate in xc2_boot.cpp; hair and
// cloth: xc2_jiggle.h).
//   main+0x7ceb88   the light follows the time of day by a tenth (s4) of the way per frame; x0 = the renderer, +0x1d48 the frame's length x 30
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
inline void install(uint64_t main_base) { nxrt::hook_add_inline(main_base + 0x7ceb88, on_time_of_day); }
}  // namespace xc2::frame_rate
