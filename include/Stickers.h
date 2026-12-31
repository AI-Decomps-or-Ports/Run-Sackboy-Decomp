#pragma once

/** A sticker for the sticker book. Four of them make a set. */
struct StickerInfo {
    int prop;                /* 0x0: type of the prop that stands for it in the levels */
    const char* picture;     /* 0x4 */
};

inline const StickerInfo* _GetStickerInfo(int sticker, int* count) {
    static StickerInfo sStickers[] = {
        {375, "Textures/Stickers/science1"}, {376, "Textures/Stickers/science2"},
        {392, "Textures/Stickers/science3"}, {395, "Textures/Stickers/science4"},
        {383, "Textures/Stickers/animal1"}, {377, "Textures/Stickers/animal2"},
        {369, "Textures/Stickers/animal3"}, {372, "Textures/Stickers/animal4"},
        {381, "Textures/Stickers/body1"}, {374, "Textures/Stickers/body2"},
        {370, "Textures/Stickers/body3"}, {379, "Textures/Stickers/body4"},
        {368, "Textures/Stickers/food1"}, {373, "Textures/Stickers/food2"},
        {380, "Textures/Stickers/food3"}, {382, "Textures/Stickers/food4"},
        {366, "Textures/Stickers/weather1"}, {367, "Textures/Stickers/weather2"},
        {393, "Textures/Stickers/weather3"}, {387, "Textures/Stickers/weather4"},
        {391, "Textures/Stickers/music1"}, {388, "Textures/Stickers/music2"},
        {389, "Textures/Stickers/music3"}, {385, "Textures/Stickers/music4"},
        {378, "Textures/Stickers/char1"}, {371, "Textures/Stickers/char2"},
        {394, "Textures/Stickers/char3"}, {397, "Textures/Stickers/char4"},
        {390, "Textures/Stickers/flower1"}, {386, "Textures/Stickers/flower2"},
        {384, "Textures/Stickers/flower3"}, {396, "Textures/Stickers/flower4"},
        {422, "Textures/Stickers/circus1"}, {423, "Textures/Stickers/circus2"},
        {424, "Textures/Stickers/circus3"}, {425, "Textures/Stickers/circus4"},
        {402, "Textures/Stickers/england1"}, {403, "Textures/Stickers/england2"},
        {404, "Textures/Stickers/england3"}, {405, "Textures/Stickers/england4"},
        {426, "Textures/Stickers/entertain1"}, {427, "Textures/Stickers/entertain2"},
        {428, "Textures/Stickers/entertain3"}, {429, "Textures/Stickers/entertain4"},
        {406, "Textures/Stickers/letters1"}, {407, "Textures/Stickers/letters2"},
        {408, "Textures/Stickers/letters3"}, {409, "Textures/Stickers/letters4"},
        {418, "Textures/Stickers/mexico1"}, {419, "Textures/Stickers/mexico2"},
        {420, "Textures/Stickers/mexico3"}, {421, "Textures/Stickers/mexico4"},
        {414, "Textures/Stickers/skyline1"}, {415, "Textures/Stickers/skyline2"},
        {416, "Textures/Stickers/skyline3"}, {417, "Textures/Stickers/skyline4"},
        {410, "Textures/Stickers/splat1"}, {411, "Textures/Stickers/splat2"},
        {412, "Textures/Stickers/splat3"}, {413, "Textures/Stickers/splat4"},
        {430, "Textures/Stickers/spooky1"}, {431, "Textures/Stickers/spooky2"},
        {432, "Textures/Stickers/spooky3"}, {433, "Textures/Stickers/spooky4"},
    };
    if (count)
        *count = sizeof(sStickers) / sizeof(sStickers[0]);
    return &sStickers[sticker];
}

/** The stickers that are harder to find. */
inline const StickerInfo* _GetSpecialStickerInfo(int sticker, int* count) {
    static StickerInfo sSpecialStickers[] = {
        {629, "Textures/Stickers/clothing1"}, {630, "Textures/Stickers/clothing2"},
        {631, "Textures/Stickers/clothing3"}, {632, "Textures/Stickers/clothing4"},
        {637, "Textures/Stickers/lbp4_1"}, {638, "Textures/Stickers/lbp4_2"},
        {639, "Textures/Stickers/lbp4_3"}, {640, "Textures/Stickers/lbp4_4"},
        {641, "Textures/Stickers/1950s1"}, {642, "Textures/Stickers/1950s2"},
        {643, "Textures/Stickers/1950s3"}, {644, "Textures/Stickers/1950s4"},
        {645, "Textures/Stickers/evolution1"}, {646, "Textures/Stickers/evolution2"},
        {647, "Textures/Stickers/evolution3"}, {648, "Textures/Stickers/evolution4"},
    };
    if (count)
        *count = sizeof(sSpecialStickers) / sizeof(sSpecialStickers[0]);
    return &sSpecialStickers[sticker];
}
