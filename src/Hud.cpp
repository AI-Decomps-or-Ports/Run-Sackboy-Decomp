#include "Hud.h"

#include <math.h>

#include "Crc.h"
#include "PrimitiveBuffer.h"
#include "Texture.h"

#define PI 3.14159f

/** Which atlas a picture is in. */
struct HudFileData {
    int image;           /* 0x0: Hud::Image, never read */
    u32 nameCrc;         /* 0x4 */
    struct Place {
        int atlas;       /* 0x8, or -1 */
        int index;       /* 0xc: in the atlas */
    } place;
};

/* All pictures by their name in the atlas files. AddAtlas fills in the place. */
#define PICTURE(image, name) {image, StringCrc32(name), {-1, -1}}
HudFileData g_hudFileData[Hud::IMAGE_COUNT + 1] = {
    PICTURE(0, ""),
    PICTURE(1, "tick"),
    PICTURE(2, "button_pause"),
    PICTURE(3, "score_main_hud"),
    PICTURE(4, "stretch_box"),
    PICTURE(5, "stretch_box01"),
    PICTURE(6, "stretch_box02"),
    PICTURE(7, "stretch_box03"),
    PICTURE(8, "stretch_box_selector"),
    PICTURE(9, "stretch_box_score"),
    PICTURE(10, "stretch_box_shop"),
    PICTURE(11, "stretch_box_shop_selected"),
    PICTURE(12, "stretch_box_inventory"),
    PICTURE(13, "stretch_box04"),
    PICTURE(14, "stretch_box05"),
    PICTURE(15, "box_gold_purchased"),
    PICTURE(16, "box_blue_purchased"),
    PICTURE(17, "yeah_inner"),
    PICTURE(18, "yeah_outer"),
    PICTURE(19, "box_circle_glow"),
    PICTURE(20, "tether_glow"),
    PICTURE(21, "collectable_bg"),
    PICTURE(22, "line_inventory"),
    PICTURE(23, "line_monitor"),
    PICTURE(24, "dottedline_inventory"),
    PICTURE(25, "dottedline_monitor"),
    PICTURE(26, "dottedline_progress02"),
    PICTURE(27, "dottedline01_psn"),
    PICTURE(28, "dottedline02_psn"),
    PICTURE(29, "star_unfilled"),
    PICTURE(30, "progress_sparkle_frame01"),
    PICTURE(31, "progress_sparkle_frame02"),
    PICTURE(32, "box_line_part01"),
    PICTURE(33, "box_line_part02"),
    PICTURE(34, "box_line_part03"),
    PICTURE(35, "line_dotted_nag01"),
    PICTURE(36, "line_dotted_nag02"),
    PICTURE(37, "logo"),
    PICTURE(38, "logo_firesprite"),
    PICTURE(39, "hud_bubble"),
    PICTURE(40, "hud_timer_outer"),
    PICTURE(41, "hud_timer_inner"),
    PICTURE(42, "timer_continue"),
    PICTURE(43, "hud_odometer"),
    PICTURE(44, "anim_main_frame01"),
    PICTURE(45, "anim_main_frame02"),
    PICTURE(46, "anim_main_frame03"),
    PICTURE(47, "anim_saveme_frame01"),
    PICTURE(48, "anim_saveme_frame02"),
    PICTURE(49, "anim_saveme_frame03"),
    PICTURE(50, "button_cross"),
    PICTURE(51, "button_cross_selected"),
    PICTURE(52, "button_cross02"),
    PICTURE(53, "icon_close"),
    PICTURE(54, "button_tick"),
    PICTURE(55, "button_tick_selected"),
    PICTURE(56, "button_facebook"),
    PICTURE(57, "psn_logo"),
    PICTURE(58, "button_locked_shoppit"),
    PICTURE(59, "button_info"),
    PICTURE(60, "button_info_selected"),
    PICTURE(61, "button_back"),
    PICTURE(62, "button_back_selected"),
    PICTURE(63, "pricetag"),
    PICTURE(64, "pricetag_selected"),
    PICTURE(65, "bubble_results"),
    PICTURE(66, "multiplier_results"),
    PICTURE(67, "results_divider"),
    PICTURE(68, "score_rosette"),
    PICTURE(69, "score_rosette01"),
    PICTURE(70, "frame_next_score"),
    PICTURE(71, "frame_next_score_st"),
    PICTURE(72, "image_next_score"),
    PICTURE(73, "image_next_score_st"),
    PICTURE(74, "token_aviator"),
    PICTURE(75, "token_wolf"),
    PICTURE(76, "icon_in_a_run"),
    PICTURE(77, "number_00"),
    PICTURE(78, "number_01"),
    PICTURE(79, "number_02"),
    PICTURE(80, "number_03"),
    PICTURE(81, "number_04"),
    PICTURE(82, "number_05"),
    PICTURE(83, "number_06"),
    PICTURE(84, "number_07"),
    PICTURE(85, "number_08"),
    PICTURE(86, "number_09"),
    PICTURE(87, "number000_space"),
    PICTURE(88, "number000_dot"),
    PICTURE(89, "number000"),
    PICTURE(90, "number10"),
    PICTURE(91, "number30"),
    PICTURE(92, "number50"),
    PICTURE(93, "number100"),
    PICTURE(94, "number250"),
    PICTURE(95, "number500"),
    PICTURE(96, "label_offer01"),
    PICTURE(97, "label_offer02"),
    PICTURE(98, "line_crossout"),
    PICTURE(99, "icon_home"),
    PICTURE(100, "icon_missions"),
    PICTURE(101, "icon_settings"),
    PICTURE(102, "icon_stickers"),
    PICTURE(103, "award_special"),
    PICTURE(104, "icon_skip_mission1"),
    PICTURE(105, "icon_skip_mission2"),
    PICTURE(106, "icon_skip_mission3"),
    PICTURE(107, "icon_missions_white"),
    PICTURE(108, "tab01"),
    PICTURE(109, "tab01_selected"),
    PICTURE(110, "mystuff_hearts"),
    PICTURE(111, "mystuff_multiplier"),
    PICTURE(112, "line"),
    PICTURE(113, "dottedline"),
    PICTURE(114, "icon_costumes"),
    PICTURE(115, "icon_bubbles"),
    PICTURE(116, "icon_hearts"),
    PICTURE(117, "icon_hearts_desaturated"),
    PICTURE(118, "icon_upgrades"),
    PICTURE(119, "icon_bg02"),
    PICTURE(120, "pricetag_line"),
    PICTURE(121, "unlock"),
    PICTURE(122, "arrow_costume"),
    PICTURE(123, "arrow_small"),
    PICTURE(124, "icon_multiplier_costume"),
    PICTURE(125, "glider_hud_00"),
    PICTURE(126, "glider_hud_01"),
    PICTURE(127, "glider_hud_02"),
    PICTURE(128, "glider_hud_03"),
    PICTURE(129, "glider_hud_04"),
    PICTURE(130, "glider_hud_05"),
    PICTURE(131, "magnet_hud_00"),
    PICTURE(132, "magnet_hud_01"),
    PICTURE(133, "magnet_hud_02"),
    PICTURE(134, "magnet_hud_03"),
    PICTURE(135, "magnet_hud_04"),
    PICTURE(136, "magnet_hud_05"),
    PICTURE(137, "jetpack_hud_00"),
    PICTURE(138, "jetpack_hud_01"),
    PICTURE(139, "jetpack_hud_02"),
    PICTURE(140, "jetpack_hud_03"),
    PICTURE(141, "jetpack_hud_04"),
    PICTURE(142, "jetpack_hud_05"),
    PICTURE(143, "icon_quit"),
    PICTURE(144, "icon_run"),
    PICTURE(145, "icon_shop"),
    PICTURE(146, "button_x5"),
    PICTURE(147, "button_head_start"),
    PICTURE(148, "button_head_start_mega"),
    PICTURE(149, "button_blue_bubbles"),
    PICTURE(150, "button_more_stickers"),
    PICTURE(151, "button_missile_jammer"),
    PICTURE(152, "button_free_continue"),
    PICTURE(153, "shieldometer_01"),
    PICTURE(154, "shieldometer_01_off"),
    PICTURE(155, "shieldometer_timer"),
    PICTURE(156, "shieldometer_glow"),
    PICTURE(157, "shieldometer_frame01"),
    PICTURE(158, "shieldometer_frame02"),
    PICTURE(159, "shieldometer_frame03"),
    PICTURE(160, "shieldometer_frame04"),
    PICTURE(161, "shieldometer_frame05"),
    PICTURE(162, "shieldometer_frame06"),
    PICTURE(163, "icon_bubble_shop00"),
    PICTURE(164, "icon_bubble_shop01"),
    PICTURE(165, "icon_bubble_shop02"),
    PICTURE(166, "icon_bubble_shop03"),
    PICTURE(167, "icon_bubble_shop04"),
    PICTURE(168, "icon_bubble_shop05"),
    PICTURE(169, "icon_bubble_double_shop"),
    PICTURE(170, "icon_heart_shop00"),
    PICTURE(171, "icon_heart_shop01"),
    PICTURE(172, "icon_heart_shop02"),
    PICTURE(173, "icon_heart_shop03"),
    PICTURE(174, "icon_heart_shop04"),
    PICTURE(175, "icon_heart_shop05"),
    PICTURE(176, "costume_00"),
    PICTURE(177, "costume_01"),
    PICTURE(178, "costume_02"),
    PICTURE(179, "costume_03"),
    PICTURE(180, "costume_04"),
    PICTURE(181, "costume_05"),
    PICTURE(182, "costume_06"),
    PICTURE(183, "costume_07"),
    PICTURE(184, "costume_08"),
    PICTURE(185, "costume_09"),
    PICTURE(186, "costume_10"),
    PICTURE(187, "costume_11"),
    PICTURE(188, "costume_12"),
    PICTURE(189, "arrow_down"),
    PICTURE(190, "new"),
    PICTURE(191, "icon_prize"),
    PICTURE(192, "icon_new"),
    PICTURE(193, "glow_pink"),
    PICTURE(194, "button_mega_lucky_chest"),
    PICTURE(195, "button_chest"),
    PICTURE(196, "icon_chest_number"),
    PICTURE(197, "glow"),
    PICTURE(198, "golden_head_inset"),
    PICTURE(199, "golden_head_inset_small"),
    PICTURE(200, "golden_head_large"),
    PICTURE(201, "title_bubble01"),
    PICTURE(202, "glow_level_up"),
    PICTURE(203, "multiplier_star02"),
    PICTURE(204, "pickup_timer"),
    PICTURE(205, "pickup_timer_segment"),
    PICTURE(206, "run_again_frame00"),
    PICTURE(207, "run_again_frame04"),
    PICTURE(208, "box_dotted_corner"),
    PICTURE(209, "box_dotted_edge_long"),
    PICTURE(210, "box_dotted_edge_short"),
    PICTURE(211, "glow_tap"),
    PICTURE(212, "hand"),
    PICTURE(213, "ace_medal"),
    PICTURE(214, "upgrade_glider_01"),
    PICTURE(215, "upgrade_glider_02"),
    PICTURE(216, "upgrade_glider_03"),
    PICTURE(217, "upgrade_glider_04"),
    PICTURE(218, "upgrade_glider_05"),
    PICTURE(219, "upgrade_glider_06"),
    PICTURE(220, "upgrade_jetpack_01"),
    PICTURE(221, "upgrade_jetpack_02"),
    PICTURE(222, "upgrade_jetpack_03"),
    PICTURE(223, "upgrade_jetpack_04"),
    PICTURE(224, "upgrade_jetpack_05"),
    PICTURE(225, "upgrade_jetpack_06"),
    PICTURE(226, "upgrade_magnet_01"),
    PICTURE(227, "upgrade_magnet_02"),
    PICTURE(228, "upgrade_magnet_03"),
    PICTURE(229, "upgrade_magnet_04"),
    PICTURE(230, "upgrade_magnet_05"),
    PICTURE(231, "upgrade_magnet_06"),
    PICTURE(232, "upgrades_level_00"),
    PICTURE(233, "upgrades_level_01"),
    PICTURE(234, "upgrades_level_02"),
    PICTURE(235, "upgrades_level_03"),
    PICTURE(236, "upgrades_level_04"),
    PICTURE(237, "upgrades_level_05"),
    PICTURE(238, "cardboard02"),
    PICTURE(239, "circle_dotted"),
    PICTURE(240, "doodle_bird"),
    PICTURE(241, "doodle_circles"),
    PICTURE(242, "doodle_cloud"),
    PICTURE(243, "doodle_moon"),
    PICTURE(244, "graphpaper"),
    PICTURE(245, "scribble"),
    PICTURE(246, "scribble_circle"),
    PICTURE(247, "splat01"),
    PICTURE(248, "splat02"),
    PICTURE(249, "paper_crumpled"),
    PICTURE(250, "paper_crumpled02"),
    PICTURE(251, "paper_shadow"),
    PICTURE(252, "paper_shadow_down"),
    PICTURE(253, "collect_freebie"),
    PICTURE(254, "sack_powers"),
    PICTURE(255, "icon_bumper_pack"),
    PICTURE(256, "icon_stickers_purchase"),
    PICTURE(257, "button_free_continue"),
    PICTURE(258, "icon_free_purchase"),
    PICTURE(259, "icon_bubble_double_shop"),
    PICTURE(260, "icon_mega_pack"),
    PICTURE(261, "icon_stickers_double"),
    PICTURE(262, "logo_lbp_01"),
    PICTURE(263, "logo_lbp_02"),
    PICTURE(264, "logo_lbp2_01"),
    PICTURE(265, "logo_lbp2_02"),
    PICTURE(266, "logo_lbp3_01"),
    PICTURE(267, "logo_lbp3_02"),
    PICTURE(268, "logo_lbpvita_01"),
    PICTURE(269, "logo_lbpvita_02"),
    PICTURE(270, "sticker_science1"),
    PICTURE(271, "sticker_science2"),
    PICTURE(272, "sticker_science3"),
    PICTURE(273, "sticker_science4"),
    PICTURE(274, "sticker_animal1"),
    PICTURE(275, "sticker_animal2"),
    PICTURE(276, "sticker_animal3"),
    PICTURE(277, "sticker_animal4"),
    PICTURE(278, "sticker_body1"),
    PICTURE(279, "sticker_body2"),
    PICTURE(280, "sticker_body3"),
    PICTURE(281, "sticker_body4"),
    PICTURE(282, "sticker_food1"),
    PICTURE(283, "sticker_food2"),
    PICTURE(284, "sticker_food3"),
    PICTURE(285, "sticker_food4"),
    PICTURE(286, "sticker_weather1"),
    PICTURE(287, "sticker_weather2"),
    PICTURE(288, "sticker_weather3"),
    PICTURE(289, "sticker_weather4"),
    PICTURE(290, "sticker_music1"),
    PICTURE(291, "sticker_music2"),
    PICTURE(292, "sticker_music3"),
    PICTURE(293, "sticker_music4"),
    PICTURE(294, "sticker_char1"),
    PICTURE(295, "sticker_char2"),
    PICTURE(296, "sticker_char3"),
    PICTURE(297, "sticker_char4"),
    PICTURE(298, "sticker_flower1"),
    PICTURE(299, "sticker_flower2"),
    PICTURE(300, "sticker_flower3"),
    PICTURE(301, "sticker_flower4"),
    PICTURE(302, "sticker_circus1"),
    PICTURE(303, "sticker_circus2"),
    PICTURE(304, "sticker_circus3"),
    PICTURE(305, "sticker_circus4"),
    PICTURE(306, "sticker_england1"),
    PICTURE(307, "sticker_england2"),
    PICTURE(308, "sticker_england3"),
    PICTURE(309, "sticker_england4"),
    PICTURE(310, "sticker_entertainment1"),
    PICTURE(311, "sticker_entertainment2"),
    PICTURE(312, "sticker_entertainment3"),
    PICTURE(313, "sticker_entertainment4"),
    PICTURE(314, "sticker_letters1"),
    PICTURE(315, "sticker_letters2"),
    PICTURE(316, "sticker_letters3"),
    PICTURE(317, "sticker_letters4"),
    PICTURE(318, "sticker_mexico1"),
    PICTURE(319, "sticker_mexico2"),
    PICTURE(320, "sticker_mexico3"),
    PICTURE(321, "sticker_mexico4"),
    PICTURE(322, "sticker_skyline1"),
    PICTURE(323, "sticker_skyline2"),
    PICTURE(324, "sticker_skyline3"),
    PICTURE(325, "sticker_skyline4"),
    PICTURE(326, "sticker_splat1"),
    PICTURE(327, "sticker_splat2"),
    PICTURE(328, "sticker_splat3"),
    PICTURE(329, "sticker_splat4"),
    PICTURE(330, "sticker_spooky1"),
    PICTURE(331, "sticker_spooky2"),
    PICTURE(332, "sticker_spooky3"),
    PICTURE(333, "sticker_spooky4"),
    PICTURE(334, "clothing1"),
    PICTURE(335, "clothing2"),
    PICTURE(336, "clothing3"),
    PICTURE(337, "clothing4"),
    PICTURE(338, "sticker_lbp4_1"),
    PICTURE(339, "sticker_lbp4_2"),
    PICTURE(340, "sticker_lbp4_3"),
    PICTURE(341, "sticker_lbp4_4"),
    PICTURE(342, "sticker_1950s1"),
    PICTURE(343, "sticker_1950s2"),
    PICTURE(344, "sticker_1950s3"),
    PICTURE(345, "sticker_1950s4"),
    PICTURE(346, "sticker_evolution1"),
    PICTURE(347, "sticker_evolution2"),
    PICTURE(348, "sticker_evolution3"),
    PICTURE(349, "sticker_evolution4"),
    PICTURE(350, "playstation_prize_01"),
    PICTURE(351, "playstation_prize_02"),
    PICTURE(352, "playstation_prize_03"),
    PICTURE(353, "playstation_prize_04"),
    PICTURE(354, "bubble_rays"),
    PICTURE(355, "arrow_guide_down"),
    PICTURE(356, "vita_saving_icon"),
    PICTURE(357, "button_settings_white"),
    PICTURE(358, "cross"),
    PICTURE(359, "icon_analytics_lrg"),
    PICTURE(360, "icon_analytics"),
    PICTURE(361, "icon_credits"),
    PICTURE(362, "icon_game_info"),
    PICTURE(363, "icon_music"),
    PICTURE(364, "icon_redeem_purchases"),
    PICTURE(365, "icon_sfx"),
    PICTURE(366, "icon_tutorial"),
    PICTURE(367, "icon_reartouch"),
    PICTURE(368, "icon_quality"),
    PICTURE(369, "icon_shoe"),
    PICTURE(370, "settings_icon_bg"),
    PICTURE(371, "tutorial_bg"),
    PICTURE(372, "title_prizes"),
    PICTURE(373, "icon_bubbles"),
    PICTURE(374, "lucky_chest"),
    PICTURE(375, "lucky_chest_lrg"),
    PICTURE(376, "sparkle01"),
    PICTURE(377, "button_lucky_chest"),
    PICTURE(378, "daily_sackboy"),
    PICTURE(379, "daily_aviator"),
    PICTURE(380, "button_square_anim_frame01"),
    PICTURE(381, "button_square_anim_frame02"),
    PICTURE(382, "button_lrg_anim_frame01"),
    PICTURE(383, "button_lrg_anim_frame02"),
    PICTURE(384, "luckychest_open"),
    PICTURE(385, "mega_luckychest_open"),
    PICTURE(386, "sticker_you_can_win"),
    PICTURE(387, "line_dotted03"),
    PICTURE(388, "line_dotted_04"),
    PICTURE(389, "alarm_clock"),
    PICTURE(390, "ad_colony_heart"),
    PICTURE(391, "ad_colony_tv"),
    PICTURE(392, "button_lbp3"),
    PICTURE(393, "character_sackboy"),
    PICTURE(394, "character_neggy"),
    PICTURE(395, "character_swoop"),
    PICTURE(396, "character_toggle"),
    PICTURE(397, "character_oddsock"),
    PICTURE(398, "character_jalapeno"),
    PICTURE(399, "character_avalon"),
    PICTURE(400, "character_king"),
    PICTURE(401, "character_friends"),
    PICTURE(402, "loading_arrows"),
    PICTURE(403, "psn_logo"),
    PICTURE(404, "fade01"),
    PICTURE(405, "tokens_costumes"),
    PICTURE(406, ""),
    PICTURE(407, ""),
};
#undef PICTURE
Texture* g_pHudAtlas[16];

int FindAtlas(Texture* atlas) {
    for (int i = 0; i < 16; i++) {
        if (g_pHudAtlas[i] == atlas)
            return i;
    }
    return -1;
}

bool Hud::AddAtlas(Texture* atlas) {
    if (FindAtlas(atlas) >= 0)
        return true;
    for (int slot = 0; slot < 16; slot++) {
        if (g_pHudAtlas[slot] == NULL) {
            g_pHudAtlas[slot] = atlas;
            int count = atlas->subImageCount;
            for (int i = 0; i < count; i++) {
                u32 nameCrc = atlas->subImages[i].nameCrc;
                for (int image = 0; image < IMAGE_COUNT; image++) {
                    if (g_hudFileData[image].nameCrc == nameCrc) {
                        HudFileData::Place place = {slot, i};
                        g_hudFileData[image].place = place;
                    }
                }
            }
            return true;
        }
    }
    return false;
}

/** ORIGINAL BEHAVIOR: the pictures of the atlas keep its number, so from then on they draw nothing, or a wrong picture. */
bool Hud::DeleteAtlas(Texture* atlas) {
    int slot = FindAtlas(atlas);
    if (slot == -1)
        return false;
    g_pHudAtlas[slot] = NULL;
    return true;
}

Texture* Hud::GetTexture(Image image) {
    int atlas = g_hudFileData[image].place.atlas;
    if (atlas == -1)
        return NULL;
    return g_pHudAtlas[atlas];
}

int Hud::GetTextureImageIndex(Image image) {
    if (g_hudFileData[image].place.atlas == -1)
        return 0;
    return g_hudFileData[image].place.index;
}

int Hud::GetImageWidth(Image image) {
    int atlas = g_hudFileData[image].place.atlas;
    if (atlas == -1)
        return 1;
    return g_pHudAtlas[atlas]->subImages[g_hudFileData[image].place.index].width;
}

int Hud::GetImageHeight(Image image) {
    int atlas = g_hudFileData[image].place.atlas;
    if (atlas == -1)
        return 1;
    return g_pHudAtlas[atlas]->subImages[g_hudFileData[image].place.index].height;
}

/** Draws a picture in the given size. inset: how many of its own pixels to leave out at each edge. */
void Hud::AddStretchSprite(Image image, PrimitiveBuffer* buffer, float x, float y, float width, float height,
                           u32 colour, float inset) {
    Texture* texture = GetTexture(image);
    if (texture) {
        const SubImage* subImage = texture->GetSubImage(GetTextureImageIndex(image));
        if (subImage) {
            float texelU = subImage->recipTextureWidth;
            float texelV = subImage->recipTextureHeight;
            float left = subImage->x + inset;
            float top = subImage->y + inset;
            float right = left + (subImage->width - (inset + inset));
            float bottom = top + (subImage->height - (inset + inset));
            float u0 = texelU * left;
            float v0 = texelV * top;
            float u1 = texelU * right;
            float v1 = texelV * bottom;
            buffer->SetTexture(texture);
            buffer->AddQuad(FVec2(x, y), FVec2(x + width, y), FVec2(x + width, y + height), FVec2(x, y + height),
                            FVec2(u0, v0),
                            FVec2(u1, v0), FVec2(u1, v1), FVec2(u0, v1), colour, colour, colour, colour);
        }
    }
}

/** centre: the position is that of the middle. Otherwise it is where the top left corner would be without scaling, and
 *  the picture shrinks or grows around its middle. */
void Hud::AddScaledSprite(Image image, PrimitiveBuffer* buffer, float x, float y, float scaleX, float scaleY,
                          bool centre, u32 colour) {
    Texture* texture = GetTexture(image);
    if (texture) {
        const SubImage* subImage = texture->GetSubImage(GetTextureImageIndex(image));
        if (subImage) {
            float texelU = subImage->recipTextureWidth;
            float texelV = subImage->recipTextureHeight;
            float left = subImage->x;
            float top = subImage->y;
            float width = subImage->width;
            float height = subImage->height;
            float u0 = texelU * left;
            float v0 = texelV * top;
            float u1 = texelU * (left + width);
            float v1 = texelV * (top + height);
            float scaledWidth = width * scaleX;
            float scaledHeight = height * scaleY;
            float drawX, drawY;
            if (centre == true) {
                drawX = x - scaleX * 0.5f * width;
                drawY = y - scaleY * 0.5f * height;
            } else {
                drawX = x + (1.0f - scaleX) * 0.5f * width;
                drawY = y + (1.0f - scaleY) * 0.5f * height;
            }
            buffer->SetTexture(texture);
            buffer->AddQuad(FVec2(drawX, drawY), FVec2(drawX + scaledWidth, drawY),
                            FVec2(drawX + scaledWidth, drawY + scaledHeight), FVec2(drawX, drawY + scaledHeight),
                            FVec2(u0, v0),
                            FVec2(u1, v0), FVec2(u1, v1), FVec2(u0, v1), colour, colour, colour, colour);
        }
    }
}

void Hud::AddStretchSprite(Texture* texture, PrimitiveBuffer* buffer, float x, float y, float width, float height,
                           u32 colour, float inset) {
    float insetU = 1.0f / texture->GetWidth() * inset;
    float insetV = 1.0f / texture->GetHeight() * inset;
    buffer->SetTexture(texture);
    buffer->AddQuad(FVec2(x, y), FVec2(x + width, y), FVec2(x + width, y + height), FVec2(x, y + height),
                    FVec2(insetU, insetV),
                    FVec2(1.0f - insetU, insetV), FVec2(1.0f - insetU, 1.0f - insetV), FVec2(insetU, 1.0f - insetV),
                    colour, colour, colour, colour);
}

void Hud::AddScaledSprite(Texture* texture, PrimitiveBuffer* buffer, float x, float y, float scaleX, float scaleY,
                          bool centre, u32 colour) {
    float width = texture->GetWidth();
    float height = texture->GetHeight();
    float scaledWidth = width * scaleX;
    float scaledHeight = height * scaleY;
    float drawX, drawY;
    if (centre == true) {
        drawX = x - scaleX * 0.5f * width;
        drawY = y - scaleY * 0.5f * height;
    } else {
        drawX = x + (1.0f - scaleX) * 0.5f * width;
        drawY = y + (1.0f - scaleY) * 0.5f * height;
    }
    buffer->SetTexture(texture);
    buffer->AddQuad(FVec2(drawX, drawY), FVec2(drawX + scaledWidth, drawY),
                    FVec2(drawX + scaledWidth, drawY + scaledHeight), FVec2(drawX, drawY + scaledHeight),
                    FVec2(0.0f, 0.0f),
                    FVec2(1.0f, 0.0f), FVec2(1.0f, 1.0f), FVec2(0.0f, 1.0f), colour, colour, colour, colour);
}

/** Draws a slice of a picture, like a clock hand's path. from and to: 0 is up, 1 is once around clockwise. */
void Hud::AddScaledPieChart(Image image, PrimitiveBuffer* buffer, float x, float y, float scaleX, float scaleY,
                            float from, float to, bool centre, u32 colour) {
    Texture* texture = GetTexture(image);
    if (texture) {
        const SubImage* subImage = texture->GetSubImage(GetTextureImageIndex(image));
        if (subImage) {
            float texelU = subImage->recipTextureWidth;
            float texelV = subImage->recipTextureHeight;
            float left = subImage->x;
            float top = subImage->y;
            float width = subImage->width;
            float height = subImage->height;
            float u0 = texelU * left;
            float v0 = texelV * top;
            float u1 = texelU * (left + width);
            float v1 = texelV * (top + height);
            float scaledWidth = width * scaleX;
            float scaledHeight = height * scaleY;
            float drawX, drawY;
            if (centre == true) {
                drawX = x - scaleX * 0.5f * width;
                drawY = y - scaleY * 0.5f * height;
            } else {
                drawX = x + (1.0f - scaleX) * 0.5f * width;
                drawY = y + (1.0f - scaleY) * 0.5f * height;
            }
            buffer->SetTexture(texture);
            if (to < from)
                to += 1.0f;
            float middleU = (u0 + u1) * 0.5f;
            float middleV = (v0 + v1) * 0.5f;
            float radiusU = u1 - middleU;
            float radiusV = v1 - middleV;
            float radiusX = scaledWidth * 0.5f;
            float radiusY = scaledHeight * 0.5f;
            float middleX = radiusX + drawX;
            float middleY = radiusY + drawY;
            float lastSine = sinf(from * 2.0f * PI);
            float lastCosine = cosf(from * 2.0f * PI);
            float turn = from + 0.05f;
            while (turn < to) {
                float sine = sinf(turn * 2.0f * PI);
                float cosine = cosf(turn * 2.0f * PI);
                buffer->AddTriangle(FVec2(middleX, middleY),
                                    FVec2(middleX + radiusX * lastSine, middleY - radiusY * lastCosine),
                                    FVec2(middleX + radiusX * sine, middleY - radiusY * cosine), FVec2(middleU, middleV),
                                    FVec2(middleU + radiusU * lastSine, middleV - radiusV * lastCosine),
                                    FVec2(middleU + radiusU * sine, middleV - radiusV * cosine), colour, colour, colour);
                lastSine = sine;
                lastCosine = cosine;
                turn += 0.05f;
            }
            if (turn > to)
                turn = to;
            float sine = sinf(turn * 2.0f * PI);
            float cosine = cosf(turn * 2.0f * PI);
            buffer->AddTriangle(FVec2(middleX, middleY),
                                FVec2(middleX + radiusX * lastSine, middleY - radiusY * lastCosine),
                                FVec2(middleX + radiusX * sine, middleY - radiusY * cosine), FVec2(middleU, middleV),
                                FVec2(middleU + radiusU * lastSine, middleV - radiusV * lastCosine),
                                FVec2(middleU + radiusU * sine, middleV - radiusV * cosine), colour, colour, colour);
        }
    }
}

/** Like AddScaledSprite, for a part of the picture. */
void Hud::AddPartialSprite(Image image, PrimitiveBuffer* buffer, float x, float y, float width, float height,
                           float partX, float partY, float scaleX, float scaleY, bool centre, u32 colour) {
    Texture* texture = GetTexture(image);
    if (texture) {
        const SubImage* subImage = texture->GetSubImage(GetTextureImageIndex(image));
        if (subImage) {
            float texelU = subImage->recipTextureWidth;
            float texelV = subImage->recipTextureHeight;
            float left = subImage->x + partX;
            float top = subImage->y + partY;
            float u0 = texelU * left;
            float v0 = texelV * top;
            float u1 = texelU * (left + width);
            float v1 = texelV * (top + height);
            float scaledWidth = width * scaleX;
            float scaledHeight = height * scaleY;
            float drawX, drawY;
            if (centre == true) {
                drawX = x - scaleX * 0.5f * width;
                drawY = y - scaleY * 0.5f * height;
            } else {
                drawX = x + (1.0f - scaleX) * 0.5f * width;
                drawY = y + (1.0f - scaleY) * 0.5f * height;
            }
            buffer->SetTexture(texture);
            buffer->AddQuad(FVec2(drawX, drawY), FVec2(drawX + scaledWidth, drawY),
                            FVec2(drawX + scaledWidth, drawY + scaledHeight), FVec2(drawX, drawY + scaledHeight),
                            FVec2(u0, v0),
                            FVec2(u1, v0), FVec2(u1, v1), FVec2(u0, v1), colour, colour, colour, colour);
        }
    }
}

/** ORIGINAL BEHAVIOR: unlike with the other functions, the size is not taken into account in the position. */
void Hud::AddRotatedPartialSprite(Image image, PrimitiveBuffer* buffer, float x, float y, float scale, float angle,
                                  float width, float height, float partX, float partY, u32 colour) {
    Texture* texture = GetTexture(image);
    if (texture) {
        const SubImage* subImage = texture->GetSubImage(GetTextureImageIndex(image));
        if (subImage) {
            float texelU = subImage->recipTextureWidth;
            float texelV = subImage->recipTextureHeight;
            float imageX = subImage->x + partX;
            float imageY = subImage->y + partY;
            float sine = sinf(-angle);
            float cosine = cosf(angle);
            buffer->SetTexture(texture);
            float scaledWidth = scale * width;
            float scaledHeight = scale * height;
            float right = scaledWidth * 0.5f;
            float bottom = scaledHeight * 0.5f;
            float centreX = x - width * 0.5f + right;
            float centreY = y - height * 0.5f + bottom;
            float left = -right;
            float top = -bottom;
            FVec2 p0(centreX + (left * cosine + top * sine), centreY + (right * sine + top * cosine));
            FVec2 p1(centreX + (right * cosine + top * sine), centreY + (left * sine + top * cosine));
            FVec2 p2(centreX + (right * cosine + bottom * sine), centreY + (left * sine + bottom * cosine));
            FVec2 p3(centreX + (left * cosine + bottom * sine), centreY + (right * sine + bottom * cosine));
            float u0 = texelU * imageX;
            float v0 = texelV * imageY;
            float u1 = texelU * (imageX + width);
            float v1 = texelV * (imageY + height);
            buffer->AddQuad(p0, p1, p2, p3, FVec2(u0, v0), FVec2(u1, v0), FVec2(u1, v1),
                            FVec2(u0, v1), colour, colour, colour, colour);
        }
    }
}

/** Turns the picture around its middle. The angle is in radians. */
void Hud::AddRotatedSprite(Image image, PrimitiveBuffer* buffer, float x, float y, float scale, float angle,
                           u32 colour, int flip) {
    Texture* texture = GetTexture(image);
    if (texture) {
        const SubImage* subImage = texture->GetSubImage(GetTextureImageIndex(image));
        if (subImage) {
            float texelU = subImage->recipTextureWidth;
            float texelV = subImage->recipTextureHeight;
            float imageX = subImage->x;
            float imageY = subImage->y;
            float width = subImage->width;
            float height = subImage->height;
            float sine = sinf(-angle);
            float cosine = cosf(angle);
            buffer->SetTexture(texture);
            float scaledWidth = width * scale;
            float scaledHeight = height * scale;
            float right = scaledWidth * 0.5f;
            float bottom = scaledHeight * 0.5f;
            float centreX = x + (1.0f - scale) * 0.5f * width + right;
            float centreY = y + (1.0f - scale) * 0.5f * height + bottom;
            float left = -right;
            float top = -bottom;
            FVec2 p0(centreX + (left * cosine + top * sine), centreY + (right * sine + top * cosine));
            FVec2 p1(centreX + (right * cosine + top * sine), centreY + (left * sine + top * cosine));
            FVec2 p2(centreX + (right * cosine + bottom * sine), centreY + (bottom * cosine + left * sine));
            FVec2 p3(centreX + (bottom * sine + left * cosine), centreY + (right * sine + bottom * cosine));
            float u0 = texelU * imageX;
            float v0 = texelV * imageY;
            float u1 = texelU * (imageX + width);
            float v1 = texelV * (imageY + height);
            float leftU = (flip & FLIP_HORIZONTAL) == 0 ? u0 : u1;
            float topV = (flip & FLIP_VERTICAL) == 0 ? v0 : v1;
            float rightU = (flip & FLIP_HORIZONTAL) == 0 ? u1 : u0;
            float bottomV = (flip & FLIP_VERTICAL) == 0 ? v1 : v0;
            buffer->AddQuad(p0, p1, p2, p3, FVec2(leftU, topV), FVec2(rightU, topV), FVec2(rightU, bottomV),
                            FVec2(leftU, bottomV), colour, colour, colour, colour);
        }
    }
}

void Hud::AddRotatedSprite(Texture* texture, PrimitiveBuffer* buffer, float x, float y, float scale, float angle,
                           u32 colour, int flip) {
    float width = texture->GetWidth();
    float height = texture->GetHeight();
    float sine = sinf(-angle);
    float cosine = cosf(angle);
    buffer->SetTexture(texture);
    float scaledWidth = width * scale;
    float scaledHeight = height * scale;
    float right = scaledWidth * 0.5f;
    float bottom = scaledHeight * 0.5f;
    float centreX = x + (1.0f - scale) * 0.5f * width + right;
    float centreY = y + (1.0f - scale) * 0.5f * height + bottom;
    float left = -right;
    float top = -bottom;
    FVec2 p0(centreX + (left * cosine + top * sine), centreY + (right * sine + top * cosine));
    FVec2 p1(centreX + (right * cosine + top * sine), centreY + (left * sine + top * cosine));
    FVec2 p2(centreX + (right * cosine + bottom * sine), centreY + (bottom * cosine + left * sine));
    FVec2 p3(centreX + (bottom * sine + left * cosine), centreY + (right * sine + bottom * cosine));
    float leftU = (flip & FLIP_HORIZONTAL) == 0 ? 0.0f : 1.0f;
    float topV = (flip & FLIP_VERTICAL) == 0 ? 0.0f : 1.0f;
    float rightU = (flip & FLIP_HORIZONTAL) == 0 ? 1.0f : 0.0f;
    float bottomV = (flip & FLIP_VERTICAL) == 0 ? 1.0f : 0.0f;
    buffer->AddQuad(p0, p1, p2, p3, FVec2(leftU, topV), FVec2(rightU, topV), FVec2(rightU, bottomV),
                    FVec2(leftU, bottomV), colour, colour, colour, colour);
}

void Hud::AddRotatedSpriteClip(Image image, PrimitiveBuffer* buffer, float x, float y, float scale, float angle,
                               u32 colour, int flip) {
    Texture* texture = GetTexture(image);
    if (texture) {
        const SubImage* subImage = texture->GetSubImage(GetTextureImageIndex(image));
        if (subImage) {
            float texelU = subImage->recipTextureWidth;
            float texelV = subImage->recipTextureHeight;
            float imageX = subImage->x;
            float imageY = subImage->y;
            float width = subImage->width;
            float height = subImage->height;
            float sine = sinf(-angle);
            float cosine = cosf(angle);
            buffer->SetTexture(texture);
            float scaledWidth = width * scale;
            float scaledHeight = height * scale;
            float right = scaledWidth * 0.5f;
            float bottom = scaledHeight * 0.5f;
            float centreX = x + (1.0f - scale) * 0.5f * width + right;
            float centreY = y + (1.0f - scale) * 0.5f * height + bottom;
            float left = -right;
            float top = -bottom;
            FVec2 p0(centreX + (left * cosine + top * sine), centreY + (right * sine + top * cosine));
            FVec2 p1(centreX + (right * cosine + top * sine), centreY + (left * sine + top * cosine));
            FVec2 p2(centreX + (right * cosine + bottom * sine), centreY + (bottom * cosine + left * sine));
            FVec2 p3(centreX + (bottom * sine + left * cosine), centreY + (right * sine + bottom * cosine));
            float u0 = texelU * imageX;
            float v0 = texelV * imageY;
            float u1 = texelU * (imageX + width);
            float v1 = texelV * (imageY + height);
            float leftU = (flip & FLIP_HORIZONTAL) == 0 ? u0 : u1;
            float topV = (flip & FLIP_VERTICAL) == 0 ? v0 : v1;
            float rightU = (flip & FLIP_HORIZONTAL) == 0 ? u1 : u0;
            float bottomV = (flip & FLIP_VERTICAL) == 0 ? v1 : v0;
            buffer->AddQuadClip(p0, p1, p2, p3, FVec2(leftU, topV), FVec2(rightU, topV), FVec2(rightU, bottomV),
                                FVec2(leftU, bottomV), colour);
        }
    }
}

void Hud::AddRotatedSpriteClip(Texture* texture, PrimitiveBuffer* buffer, float x, float y, float scale, float angle,
                               u32 colour, int flip) {
    float width = texture->GetWidth();
    float height = texture->GetHeight();
    float sine = sinf(-angle);
    float cosine = cosf(angle);
    buffer->SetTexture(texture);
    float scaledWidth = width * scale;
    float scaledHeight = height * scale;
    float right = scaledWidth * 0.5f;
    float bottom = scaledHeight * 0.5f;
    float centreX = x + (1.0f - scale) * 0.5f * width + right;
    float centreY = y + (1.0f - scale) * 0.5f * height + bottom;
    float left = -right;
    float top = -bottom;
    FVec2 p0(centreX + (left * cosine + top * sine), centreY + (right * sine + top * cosine));
    FVec2 p1(centreX + (right * cosine + top * sine), centreY + (left * sine + top * cosine));
    FVec2 p2(centreX + (right * cosine + bottom * sine), centreY + (bottom * cosine + left * sine));
    FVec2 p3(centreX + (bottom * sine + left * cosine), centreY + (right * sine + bottom * cosine));
    float leftU = (flip & FLIP_HORIZONTAL) == 0 ? 0.0f : 1.0f;
    float topV = (flip & FLIP_VERTICAL) == 0 ? 0.0f : 1.0f;
    float rightU = (flip & FLIP_HORIZONTAL) == 0 ? 1.0f : 0.0f;
    float bottomV = (flip & FLIP_VERTICAL) == 0 ? 1.0f : 0.0f;
    buffer->AddQuadClip(p0, p1, p2, p3, FVec2(leftU, topV), FVec2(rightU, topV), FVec2(rightU, bottomV),
                        FVec2(leftU, bottomV), colour);
}

void Hud::AddStretchSpriteClip(Image image, PrimitiveBuffer* buffer, float x, float y, float width, float height,
                               u32 colour) {
    Texture* texture = GetTexture(image);
    if (texture) {
        const SubImage* subImage = texture->GetSubImage(GetTextureImageIndex(image));
        if (subImage) {
            float texelU = subImage->recipTextureWidth;
            float texelV = subImage->recipTextureHeight;
            float left = subImage->x;
            float top = subImage->y;
            float u0 = texelU * left;
            float v0 = texelV * top;
            float u1 = texelU * (left + subImage->width);
            float v1 = texelV * (top + subImage->height);
            buffer->SetTexture(texture);
            buffer->AddQuadClipFast(FVec2(x, y), FVec2(x + width, y + height), FVec2(u0, v0), FVec2(u1, v1), colour,
                                    colour, colour, colour);
        }
    }
}

void Hud::AddScaledSpriteClip(Image image, PrimitiveBuffer* buffer, float x, float y, float scaleX, float scaleY,
                              u32 colour) {
    Texture* texture = GetTexture(image);
    if (texture) {
        const SubImage* subImage = texture->GetSubImage(GetTextureImageIndex(image));
        if (subImage) {
            float texelU = subImage->recipTextureWidth;
            float texelV = subImage->recipTextureHeight;
            float left = subImage->x;
            float top = subImage->y;
            float width = subImage->width;
            float height = subImage->height;
            float u0 = texelU * left;
            float v0 = texelV * top;
            float u1 = texelU * (left + width);
            float v1 = texelV * (top + height);
            float scaledWidth = width * scaleX;
            float scaledHeight = height * scaleY;
            x += (1.0f - scaleX) * 0.5f * width;
            y += (1.0f - scaleY) * 0.5f * height;
            buffer->SetTexture(texture);
            buffer->AddQuadClipFast(FVec2(x, y), FVec2(x + scaledWidth, y + scaledHeight), FVec2(u0, v0),
                                    FVec2(u1, v1), colour, colour, colour, colour);
        }
    }
}

void Hud::AddStretchSpriteClip(Texture* texture, PrimitiveBuffer* buffer, float x, float y, float width, float height,
                               u32 colour) {
    buffer->SetTexture(texture);
    buffer->AddQuadClipFast(FVec2(x, y), FVec2(x + width, y + height), FVec2(0.0f, 0.0f), FVec2(1.0f, 1.0f), colour,
                            colour, colour, colour);
}

void Hud::AddScaledSpriteClip(Texture* texture, PrimitiveBuffer* buffer, float x, float y, float scaleX, float scaleY,
                              u32 colour) {
    float width = texture->GetWidth();
    float height = texture->GetHeight();
    float scaledWidth = width * scaleX;
    float scaledHeight = height * scaleY;
    x += (1.0f - scaleX) * 0.5f * width;
    y += (1.0f - scaleY) * 0.5f * height;
    buffer->SetTexture(texture);
    buffer->AddQuadClipFast(FVec2(x, y), FVec2(x + scaledWidth, y + scaledHeight), FVec2(0.0f, 0.0f),
                            FVec2(1.0f, 1.0f), colour, colour, colour, colour);
}

/** Draws a frame of any size: the corners of the picture keep their size (border), the edges and the middle stretch.
 *  ORIGINAL BEHAVIOR: if there isn't enough room for the corners they get smaller, but still show the whole corner. */
void Hud::AddBorderSprite(Image image, PrimitiveBuffer* buffer, float x, float y, float width, float height,
                          float border, u32 colour) {
    Texture* texture = GetTexture(image);
    if (texture) {
        const SubImage* subImage = texture->GetSubImage(GetTextureImageIndex(image));
        if (subImage) {
            float texelU = subImage->recipTextureWidth;
            float texelV = subImage->recipTextureHeight;
            float left = subImage->x;
            float top = subImage->y;
            float imageWidth = subImage->width;
            float imageHeight = subImage->height;
            buffer->SetTexture(texture);
            float borderX = border;
            float borderY = border;
            if (width * 0.5f < borderX)
                borderX = width * 0.5f;
            if (height * 0.5f < borderY)
                borderY = height * 0.5f;
            float x1 = x + borderX;
            float x2 = x1 + (width - (borderX + borderX));
            float x3 = x + width;
            float y1 = y + borderY;
            float y2 = y1 + (height - (borderY + borderY));
            float y3 = y + height;
            float u0 = texelU * left;
            float u1 = texelU * (left + border);
            float u2 = texelU * (left + (imageWidth - border));
            float u3 = texelU * (left + imageWidth);
            float v0 = texelV * top;
            float v1 = texelV * (top + border);
            float v2 = texelV * (top + (imageHeight - border));
            float v3 = texelV * (top + imageHeight);
            buffer->AddQuad(FVec2(x1, y1), FVec2(x2, y1), FVec2(x2, y2), FVec2(x1, y2),
                            FVec2(u1, v1), FVec2(u2, v1), FVec2(u2, v2), FVec2(u1, v2),
                            colour, colour, colour, colour);
            buffer->SetTexture(texture);
            buffer->AddQuad(FVec2(x, y), FVec2(x1, y), FVec2(x1, y1), FVec2(x, y1),
                            FVec2(u0, v0), FVec2(u1, v0), FVec2(u1, v1), FVec2(u0, v1),
                            colour, colour, colour, colour);
            buffer->AddQuad(FVec2(x1, y), FVec2(x2, y), FVec2(x2, y1), FVec2(x1, y1),
                            FVec2(u1, v0), FVec2(u2, v0), FVec2(u2, v1), FVec2(u1, v1),
                            colour, colour, colour, colour);
            buffer->AddQuad(FVec2(x2, y), FVec2(x3, y), FVec2(x3, y1), FVec2(x2, y1),
                            FVec2(u2, v0), FVec2(u3, v0), FVec2(u3, v1), FVec2(u2, v1),
                            colour, colour, colour, colour);
            buffer->AddQuad(FVec2(x, y1), FVec2(x1, y1), FVec2(x1, y2), FVec2(x, y2),
                            FVec2(u0, v1), FVec2(u1, v1), FVec2(u1, v2), FVec2(u0, v2),
                            colour, colour, colour, colour);
            buffer->AddQuad(FVec2(x2, y1), FVec2(x3, y1), FVec2(x3, y2), FVec2(x2, y2),
                            FVec2(u2, v1), FVec2(u3, v1), FVec2(u3, v2), FVec2(u2, v2),
                            colour, colour, colour, colour);
            buffer->AddQuad(FVec2(x, y2), FVec2(x1, y2), FVec2(x1, y3), FVec2(x, y3),
                            FVec2(u0, v2), FVec2(u1, v2), FVec2(u1, v3), FVec2(u0, v3),
                            colour, colour, colour, colour);
            buffer->AddQuad(FVec2(x1, y2), FVec2(x2, y2), FVec2(x2, y3), FVec2(x1, y3),
                            FVec2(u1, v2), FVec2(u2, v2), FVec2(u2, v3), FVec2(u1, v3),
                            colour, colour, colour, colour);
            buffer->AddQuad(FVec2(x2, y2), FVec2(x3, y2), FVec2(x3, y3), FVec2(x2, y3),
                            FVec2(u2, v2), FVec2(u3, v2), FVec2(u3, v3), FVec2(u2, v3),
                            colour, colour, colour, colour);
        }
    }
}

void Hud::AddBorderSpriteClip(Image image, PrimitiveBuffer* buffer, float x, float y, float width, float height,
                              float border, u32 colour) {
    Texture* texture = GetTexture(image);
    if (texture) {
        const SubImage* subImage = texture->GetSubImage(GetTextureImageIndex(image));
        if (subImage) {
            float texelU = subImage->recipTextureWidth;
            float texelV = subImage->recipTextureHeight;
            float left = subImage->x;
            float top = subImage->y;
            float imageWidth = subImage->width;
            float imageHeight = subImage->height;
            buffer->SetTexture(texture);
            float borderX = border;
            float borderY = border;
            if (width * 0.5f < borderX)
                borderX = width * 0.5f;
            if (height * 0.5f < borderY)
                borderY = height * 0.5f;
            float x1 = x + borderX;
            float x2 = x1 + (width - (borderX + borderX));
            float x3 = x + width;
            float y1 = y + borderY;
            float y2 = y1 + (height - (borderY + borderY));
            float y3 = y + height;
            float u0 = texelU * left;
            float u1 = texelU * (left + border);
            float u2 = texelU * (left + (imageWidth - border));
            float u3 = texelU * (left + imageWidth);
            float v0 = texelV * top;
            float v1 = texelV * (top + border);
            float v2 = texelV * (top + (imageHeight - border));
            float v3 = texelV * (top + imageHeight);
            buffer->AddQuadClipFast(FVec2(x1, y1), FVec2(x2, y2), FVec2(u1, v1), FVec2(u2, v2),
                                    colour, colour, colour, colour);
            buffer->SetTexture(texture);
            buffer->AddQuadClipFast(FVec2(x, y), FVec2(x1, y1), FVec2(u0, v0), FVec2(u1, v1),
                                    colour, colour, colour, colour);
            buffer->AddQuadClipFast(FVec2(x1, y), FVec2(x2, y1), FVec2(u1, v0), FVec2(u2, v1),
                                    colour, colour, colour, colour);
            buffer->AddQuadClipFast(FVec2(x2, y), FVec2(x3, y1), FVec2(u2, v0), FVec2(u3, v1),
                                    colour, colour, colour, colour);
            buffer->AddQuadClipFast(FVec2(x, y1), FVec2(x1, y2), FVec2(u0, v1), FVec2(u1, v2),
                                    colour, colour, colour, colour);
            buffer->AddQuadClipFast(FVec2(x2, y1), FVec2(x3, y2), FVec2(u2, v1), FVec2(u3, v2),
                                    colour, colour, colour, colour);
            buffer->AddQuadClipFast(FVec2(x, y2), FVec2(x1, y3), FVec2(u0, v2), FVec2(u1, v3),
                                    colour, colour, colour, colour);
            buffer->AddQuadClipFast(FVec2(x1, y2), FVec2(x2, y3), FVec2(u1, v2), FVec2(u2, v3),
                                    colour, colour, colour, colour);
            buffer->AddQuadClipFast(FVec2(x2, y2), FVec2(x3, y3), FVec2(u2, v2), FVec2(u3, v3),
                                    colour, colour, colour, colour);
        }
    }
}
