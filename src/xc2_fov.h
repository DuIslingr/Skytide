// SPDX-License-Identifier: GPL-3.0-or-later
// Field of view (nxrt/monolith/fov.h): where the player's camera hands on its angle: every frame, and when it is set behind the player.
#pragma once
#include "nxrt/monolith/fov.h"

namespace xc2::fov {
inline constexpr uint32_t kPlaces[] = {0x1c066c, 0x1bf210};
inline void install(uint64_t main_base) { nxrt::monolith::fov::install(main_base, "xc2", kPlaces); }
inline constexpr nxrt::play::GameChoice kRow = nxrt::monolith::fov::row("xc2");
}  // namespace xc2::fov
