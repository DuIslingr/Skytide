// SPDX-License-Identifier: GPL-3.0-or-later
// The game's graphics settings (its lib_nx file), changed while it runs: nxrt/monolith/graphics_config.h with this game's places.
// The file is read by main+0x7c9fe0; a view's copy is made by main+0x85ee20; the scene, the weather and the time of day write theirs into it in
// main+0x7ec560.
#pragma once
#include <iterator>

#include "nxrt/monolith/graphics_config.h"
#include "xc2_graphics_rows.h"

namespace xc2::graphics_config {

inline constexpr nxrt::monolith::graphics_config::Layout kLayout = {
    .section = "xc2", .rows = kRows, .places = kPlaces, .count = kCount, .groups = kGroups, .group_count = std::size(kGroups),
    .note = "# Xenoblade Chronicles 2: changes to the game's graphics settings. The settings menu writes this file (tab \"Advanced\").\n"
            "# It can also be edited here: the game takes changes over within a second or two while it runs. Only what differs from the game's own\n"
            "# value is needed. The menu writes the whole file anew, so keep notes of your own in another file.\n"
            "#     name  type = value(s)          int: 0 off, 1 on    float: a number    vec3, vec4: colours, red green blue (alpha), 1 = full\n"
            "#     ... always                     also when it is the game's own value: scenes can then not change it\n"
            "# If the game does not start any more: delete this file, or put  graphics_config = false  under [xc2] in nxrt.ini.\n",
    .manager = 0x70, .view = 0xa00, .views = 0x120,
    .read = 0x7cd96c, .read_has_manager = false, .new_view = 0x7cf08c, .new_view_reg = 19, .new_view_offset = 0x1d54,
    .prepare = 0x7d0d20, .after_scene = 0x7d0e4c, .after_scene_view = 0};

inline void install(uint64_t main_base) { nxrt::monolith::graphics_config::install(main_base, kLayout); }

}  // namespace xc2::graphics_config
