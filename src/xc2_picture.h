// SPDX-License-Identifier: GPL-3.0-or-later
// Where this game asks how far away something is and which effects its picture has (nxrt/monolith/picture.h has the settings and what each
// kind of place does).
#pragma once
#include "nxrt/monolith/picture.h"

namespace xc2::picture {
using nxrt::monolith::picture::Kind;
inline constexpr nxrt::monolith::picture::Place kPlaces[] = {
    {0x817270, Kind::Squared1}, {0x819210, Kind::Squared1}, {0x88e8d0, Kind::Squared1}, {0x88ea2c, Kind::Squared1}, {0x88f8a8, Kind::Squared1}, {0x890b24, Kind::Squared1},   // scenery
    {0x8173bc, Kind::Sum10}, {0x8193d0, Kind::Sum10},   // scenery
    {0x81d288, Kind::Sum21},   // scenery
    {0x80eed8, Kind::Area0},   // characters, enemies and objects
    {0x80db98, Kind::Area0},   // whether the textures of something this small are loaded
    {0x848a94, Kind::BlurX8}, {0x845e08, Kind::BlurX8},   // motion blur: the update, then the flag for the shaders
    {0x848aa8, Kind::FieldX9}, {0x848ab0, Kind::FieldX9},   // depth of field: the scene, then a menu
    {0x82eabc, Kind::OutlineS0},   // outlines
};
inline void install(uint64_t main_base) { nxrt::monolith::picture::install(main_base, "xc2", kPlaces); }
}  // namespace xc2::picture
