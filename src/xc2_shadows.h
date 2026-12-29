// SPDX-License-Identifier: GPL-3.0-or-later
// The sun's shadow maps (nxrt/monolith/shadows.h). Three maps of 2048 for each of nine frames, about 0.4 GB: 1.5x adds 0.55. 2x would add 1.3 and is not offered.
#pragma once
#include "nxrt/monolith/shadows.h"

namespace xc2::shadows {
inline constexpr nxrt::monolith::shadows::Place kPlaces[] = {
    {0x84fc7c, 2, 3, true},   // the memory of a map
    {0x846078, 8, 0, false}, {0x846158, 8, 0, false}, {0x846244, 8, 0, false},   // the size a scene asks for
};
inline void install(uint64_t main_base) { nxrt::monolith::shadows::install(main_base, "xc2", kPlaces, 2048, 1.5); }
inline constexpr nxrt::play::GameChoice kRow = nxrt::monolith::shadows::row(
    "xc2", 2,
    "太阳阴影的精细程度是游戏原本的几倍，边缘更清晰、更稳定。1.5 倍约多用 0.55 GB 内存和显存。下次启动游戏时生效。",
    "How many times finer than in the original the sun's shadows are, with sharper and steadier edges. 1.5x takes about 0.55 GB more memory, also on the graphics card. Applies the next time the game starts.");
}  // namespace xc2::shadows
