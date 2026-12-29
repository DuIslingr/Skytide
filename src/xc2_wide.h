// SPDX-License-Identifier: GPL-3.0-or-later
// A wider picture (nxrt/monolith/wide.h): where the cameras, the UI's pieces and its masks are worked out.
// The place where this game draws the picture in a save is not known, so that picture is narrower than the scene.
#pragma once
#include "nxrt/monolith/wide.h"

namespace xc2::wide {
inline constexpr nxrt::monolith::wide::Row kRows[] = {
    {0x9142d8, 22, 19}, {0x9171c0, 21, 19}, {0x918cf8, 8, 20}, {0x9190e0, 8, 0}, {0x91927c, 8, 19}, {0x919528, 8, 20}, {0x919710, 8, 0},
    {0x919878, 8, 20}, {0x919b3c, 0},
};
inline constexpr uint16_t kMatrices[] = {0x480, 0x4c0};

inline float screen_width(const ::Ctx*) {   // this game counts in its 1280 x 720
    return 1280.0f;
}
inline constexpr nxrt::monolith::wide::Places kPlaces = {
    .camera = 0x7b8fec, .camera_reg = 0, .culling = 0xbbb30c,
    .ui_cameras = 0x924cb8, .matrices = kMatrices, .matrix_count = 2, .tilted_camera = 0,
    .rows = kRows, .row_count = sizeof kRows / sizeof kRows[0], .picture_file = 0xf0,
    .clip = 0x9212c4, .clip_piece = 19, .clip_at = 0x438, .screen_width = screen_width,
    .mask = 0x921450, .mask_at = 0x30, .save_picture = 0};
inline void install(uint64_t main_base) { nxrt::monolith::wide::install(main_base, "xc2", kPlaces); }
inline constexpr nxrt::play::GameChoice kRow = nxrt::monolith::wide::row("xc2");
}  // namespace xc2::wide
