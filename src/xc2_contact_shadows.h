// SPDX-License-Identifier: GPL-3.0-or-later
// Contact shadows: the lighting shaders scripts/contact_shadows.py made from the player's own (run/shader_cache/contact_shadows) in place of
// the game's. Off: they are not read at all.
#pragma once
#include <filesystem>

#include "nxrt/config.h"
#include "nxrt/log.h"
#include "nxrt/play_defaults.h"

namespace xc2::contact_shadows {
inline constexpr const char* kFolder = "shader_cache/contact_shadows";

// Before anything reads or prepares shaders.
inline void install() {
    if (!nxrt::config_get_bool("xc2", "contact_shadows", false) || nxrt::config_has("nvn", "shader_replacements")) return;
    std::error_code ec;
    if (std::filesystem::is_directory(kFolder, ec)) nxrt::config_set("nvn", "shader_replacements", kFolder);
    else NXLOG_W("xc2", "contact shadows: %s is missing; scripts/shaders.sh makes it", kFolder);
}

inline constexpr nxrt::play::GameChoiceOption kOptions[] = {{"0", "关闭", "Off"}, {"1", "开启", "On"}};
inline constexpr nxrt::play::GameChoice kRow = {
    .id = "xc2_contact_shadows", .section = "xc2", .key = "contact_shadows", .label_zh = "接触阴影", .label_en = "Contact shadows",
    .desc_zh = "在物体相接处加上原版阴影贴图过于粗糙而缺少的细小阳光阴影：脚下、衣物与装备之间、草丛。会占用一些显卡性能。下次启动游戏时生效，届时着色器会重新准备一次。",
    .desc_en = "Adds the small shadows of the sun where things touch, which the game's own shadows are too coarse for: under feet, between clothes "
               "and armour, in grass. Costs some graphics card time. Applies the next time you start the game, which then prepares its shaders again.",
    .options = kOptions, .option_count = 2};
}  // namespace xc2::contact_shadows
