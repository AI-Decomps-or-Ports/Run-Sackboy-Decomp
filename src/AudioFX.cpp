#include "AudioFX.h"

#include "Audio.h"
#include "CopyText.h"
#include "Resource.h"

struct AppMain {
    static bool GetSFXEnabled();
};

namespace AudioFX {
Sample g_samples[123] = {
    {0, "PoppetOpen"},
    {1, "PoppetSelect"},
    {2, "PoppetClose"},
    {3, "PoppetError"},
    {4, "collect_egg_object_01"},
    {5, "collect_egg_costume_01"},
    {6, "collect_egg_sound_01"},
    {7, "collect_egg_music_01"},
    {8, "disolve_appear_01"},
    {9, "pin_awarded_01"},
    {10, "Pickup"},
    {11, "upgrade_bought_01"},
    {12, "fanfare"},
    {13, 0},   /* the end of a group */
    {14, "WhichWinsYou"},
    {15, "costume_bought_01"},
    {16, "scoreboard_confetti_explode_01"},
    {17, "scoreboard_confetti_explode_02"},
    {18, "scoreboard_confetti_explode_03"},
    {19, "Chest_Open_Booby"},
    {20, "Chest_Open_Normal"},
    {21, "Chest_Open_Big"},
    {22, "Chest_Open_Sackpot"},
    {23, "Mega_Chest_Open_Normal_Prize"},
    {24, "Mega_Chest_Open_Big_Prize"},
    {25, "Mega_Chest_Open_Sackpot"},
    {26, "Prize_Count"},
    {27, 0},   /* the end of a group */
    {28, "Spawn"},
    {29, "resource_collect_01"},
    {30, "resource_collect_special_01"},
    {31, "Crack_Open_01"},
    {32, "Crack_Open_02"},
    {33, "Crack_Open_03"},
    {34, "Crack_Open_04"},
    {35, "resource_time_out_01"},
    {36, "resource_time_out_02"},
    {37, "collectable01"},
    {38, "collect_special_sticker"},
    {39, "PopBrain"},
    {40, "redbubbleappear"},
    {41, "Explode"},
    {42, "PickupTimeOut"},
    {43, "PickupDestroyed"},
    {44, "MissionComplete"},
    {45, "ChallengeComplete"},
    {46, "WhichWinsYou"},
    {47, "SackboyJump01"},
    {48, "SackboyJump02"},
    {49, "SackboyJump03"},
    {50, "SackboyJump04"},
    {51, "SackboyJump05"},
    {52, "FootfallGravel01"},
    {53, "FootfallGravel02"},
    {54, "FootfallGravel03"},
    {55, "FootfallGravel04"},
    {56, "FootfallGravel05"},
    {57, "sticky_01"},
    {58, "sticky_02"},
    {59, "SackboyDeathElectrocute"},
    {60, "SackboyDeathExplode"},
    {61, "SackboyDeathGeneric"},
    {62, "SackboyDeathSpike"},
    {63, "JetpackIgnition01"},
    {64, "JetpackOff01"},
    {65, "JetpackLoop01"},
    {66, "JetpackBoostLoop01"},
    {67, "BouncePad01"},
    {68, "MissileLaunch"},
    {69, "feedme"},
    {70, "random1"},
    {71, "random2"},
    {72, "random3"},
    {73, "random4"},
    {74, "dying1"},
    {75, "dying2"},
    {76, "vac"},
    {77, "drone"},
    {78, "gamestart"},
    {79, "countdown_01"},
    {80, "go_01"},
    {81, "openpoppet1"},
    {82, "closepoppet2"},
    {83, "scoreboard_pie_move_01"},
    {84, "scoreboard_confetti_explode_01"},
    {85, "scoreboard_confetti_explode_02"},
    {86, "scoreboard_confetti_explode_03"},
    {87, "crowd_cheer_loop_intro"},
    {88, "checkpoint_double_activate_01"},
    {89, "achievement_appear_01"},
    {90, "reveal_prize_01"},
    {91, "dashmove"},
    {92, "gliderloop"},
    {93, "magnetloop"},
    {94, "shieldloop"},
    {95, "trundleavalonialoop"},
    {96, "trundlecanyonsloop"},
    {97, "trundlegardensloop"},
    {98, "minegardens"},
    {99, "mineavalonia"},
    {100, "minecanyons"},
    {101, "ava1"},
    {102, "ava2"},
    {103, "ava3"},
    {104, "ava4"},
    {105, "can1"},
    {106, "can2"},
    {107, "can3"},
    {108, "can4"},
    {109, "can5"},
    {110, "gar1"},
    {111, "gar2"},
    {112, "gar3"},
    {113, "gar4"},
    {114, "gar5"},
    {115, "friendboard_beat_leader"},
    {116, "friendboard_beat"},
    {117, "daily_play_open"},
    {118, "shieldavailable"},
    {119, "mechanism_engage_01"},
    {120, 0},   /* the end of a group */
    {121, 0},   /* the end of a group */
    {0, 0},   /* the end of a group */
};

/** Loads the sounds in front of a group's end mark. */
void Load(ID group) {
    char name[128];
    for (int i = group - 1; i >= 0; i--) {
        if (!g_samples[i].name)
            break;
        CopyText(name, g_samples[i].name);
        g_samples[i].effect = Resource::LoadAudioEffect(name);
    }
}

void Release(ID group) {
    for (int i = group - 1; i >= 0; i--) {
        if (!g_samples[i].name)
            break;
        AudioManager::g_audioManager.ReleaseEffect(g_samples[i].effect);
        g_samples[i].effect = 0;
    }
}

AudioSource* Play(ID id, float pitch, float gain, bool loop, bool highPriority) {
    if (AppMain::GetSFXEnabled() == true && g_samples[id].effect)
        return AudioManager::g_audioManager.Play(g_samples[id].effect, gain, pitch, loop, 0, highPriority);
    return 0;
}
}
