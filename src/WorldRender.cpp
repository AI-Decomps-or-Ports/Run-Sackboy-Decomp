#include <GLES2/gl2.h>
#include <GLES2/gl2ext.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

#include "AppMain.h"
#include "Game.h"
#include "Hud.h"
#include "Leaderboard.h"
#include "Player.h"
#include "Prefab.h"
#include "PrimitiveBuffer.h"
#include "World.h"

namespace AppMain { void FormatKNumberString(int number, char* out); }

float g_clipFactorX = 1.25f;
float g_clipFactorY = 0.8f;
/** The part of the level that is on the screen. */
FVec2 g_clipMin;
FVec2 g_clipMax;

/** Draws the props that can be seen through, on top of the rest of the level. */
void World::RenderAlpha(float deltaTime) {
    glDepthMask(GL_FALSE);
    glEnable(GL_DEPTH_TEST);
    if (game->creditsActive && creditsLoaded)
        RenderCredits(deltaTime);
    if (unknown2574 < 1.0f) {
        if (slots[0].x < g_clipMax.x)
            slots[0].prefab->RenderBlend(g_clipMin, g_clipMax);
        if (slots[1].x < g_clipMax.x)
            slots[1].prefab->RenderBlend(g_clipMin, g_clipMax);
        if (slots[2].x < g_clipMax.x)
            slots[2].prefab->RenderBlend(g_clipMin, g_clipMax);
        if (slots[3].x < g_clipMax.x)
            slots[3].prefab->RenderBlend(g_clipMin, g_clipMax);
    } else {
        AppMain::SetModelMatrix(Matrix44::Translation(FVec3(1.0f, 0.0f, -1.0f)), 1.0f);
        unknownModel25e4->RenderBlended(PROGRAM_OF_MESH);
        RenderResults(deltaTime);
    }
    glDisable(GL_BLEND);
    glDepthMask(GL_TRUE);
    glEnable(GL_DEPTH_TEST);
}

inline void LimitSize(float& size, float& height) {
    if (size > 1.0f) {
        size = 1.0f;
        height = 1.0f;
    }
}

/** What the player gets for collecting many bubbles in a row, first over Sackboy, then flying to the shield. */
void World::RenderBubbleSequence() {
    BubbleSequence& sequence = bubbleSequence;
    if (sequence.active && AppMain::GetGameRunning() == true) {
        float size = sequence.blend;
        float height = size;
        if (!sequence.growing) {
            if (size < 0.0f) {
                sequence.blend = 0.0f;
                size = 0.0f;
            }
            height = 1.0f;
        }
        LimitSize(size, height);
        float y = player->data.position.y;
        float x = player->data.position.x;
        float moveX = AppMain::GetLogicalWidth() / 400.0f;
        float moveY = AppMain::GetLogicalHeight() / 100.0f;
        if (!sequence.growing && game->shieldBubbles < game->shieldBubblesNeeded && player->data.shieldTime == 0.0f &&
            !player->data.unknownE0a && player->data.deathTicks <= 0) {
            y -= moveY * sequence.shrinkTime;
            x -= moveX * sequence.shrinkTime;
        }
        AppMain::Project(FVec3(x, y + 1.0f + height * 1.3f, 0.0f), sequence.position);
        PrimitiveBuffer* buffer = AppMain::GetPrimitiveBuffer();
        buffer->SetBlendMode(PrimitiveBuffer::BLEND_ALPHA);
        Hud::AddScaledSprite((Hud::Image)354, buffer, sequence.position.x, sequence.position.y, size * 1.3f,
                             size * 1.3f, true, 0xeeffffff);
        // The number, with its shadow.
        sequence.position.x -= 5.0f;
        int alpha = (int)(size * 127.0f);
        if (alpha > 127)
            alpha = 127;
        if (alpha < 0)
            alpha = 0;
        buffer->PrintRotate(AppMain::GetTrueTypeFont((AppMain::FontStyle)1), sequence.position, 140, size,
                            sequence.side * (45.0f - sequence.time * 50.0f), alpha << 24,
                            TEXT_ALIGN_CENTRE | TEXT_ALIGN_MIDDLE, "%d", sequence.bubbles);
        sequence.position.x += 5.0f;
        alpha = (int)(size * 255.0f);
        if (alpha > 255)
            alpha = 255;
        if (alpha < 0)
            alpha = 0;
        buffer->PrintRotate(AppMain::GetTrueTypeFont((AppMain::FontStyle)1), sequence.position, 140, size,
                            sequence.side * (45.0f - sequence.time * 50.0f), alpha << 24 | 0xb7e200,
                            TEXT_ALIGN_CENTRE | TEXT_ALIGN_MIDDLE, "%d", sequence.bubbles);
    }
    if (sequence.iconActive && !player->data.unknownE0a && player->data.deathTicks <= 0 && !game->paused) {
        PrimitiveBuffer* buffer = AppMain::GetPrimitiveBuffer();
        buffer->SetBlendMode(PrimitiveBuffer::BLEND_ALPHA);
        float y = AppMain::GetLogicalHeight() - 60.0f;
        float grow = sequence.bubbles / 100.0f;
        if (grow > 0.6f)
            grow = 0.6f;
        float scale = grow + 1.0f;
        Hud::AddScaledSprite((Hud::Image)156, buffer, 60.0f, y, scale, scale, true, (int)(sequence.iconBlend * 255.0f) << 24 | 0xb7e200);
    }
}

/** Draws everything that throws a shadow. */
void World::RenderShadowBuffer() {
    float focusX = AppMain::GetGame()->camera.currentFocus.x;
    float focusY = AppMain::GetGame()->camera.currentFocus.y;
    float distance = AppMain::GetGame()->camera.currentPosition.z;
    float aspect = (float)Resource::GetScreenWidth() / (float)Resource::GetScreenHeight();
    float halfWidth = distance * g_clipFactorX * (aspect / 1.775f);
    float halfHeight = distance * g_clipFactorY;
    g_clipMin = FVec2(focusX - halfWidth - 1.0f, focusY - halfHeight);
    g_clipMax = FVec2(focusX + halfWidth + 5.0f, focusY + halfHeight);
    if (AppMain::GetGame()->gameStart)
        g_clipMin.x -= 20.0f;
    Matrix44 matrix;
    if (unknown2574 < 1.0f) {
        if (slots[0].x < g_clipMax.x)
            slots[0].prefab->Render(g_clipMin, g_clipMax);
        if (slots[1].x < g_clipMax.x)
            slots[1].prefab->Render(g_clipMin, g_clipMax);
        if (slots[2].x < g_clipMax.x)
            slots[2].prefab->Render(g_clipMin, g_clipMax);
        if (slots[3].x < g_clipMax.x)
            slots[3].prefab->Render(g_clipMin, g_clipMax);
    } else {
        matrix = Matrix44::Translation(FVec3(1.0f, 0.0f, -1.0f));
        AppMain::SetModelMatrix(matrix, 1.0f);
        unknownModel25e4->RenderSolid(PROGRAM_OF_MESH);
    }
    if (!(unknown2574 >= 1.0f)) {
        matrix = Matrix44::Translation(FVec3(3.0f, boardY, 1.85f));
        AppMain::SetModelMatrix(matrix, 0.01935f);
        if (!game->paused && boardState && !player->data.unknownE0a)
            boardAnim.Render(facebookBoardModel, boardData, 255, 0xffffffff);
    }
    RenderConfetti();
    if (!player->data.unknownE0a || unknown2574 >= 1.0f)
        player->RenderShadow();
}

/** Two stars turn behind Sackboy while the camera looks at the pickup that he has collected. */
void World::RenderPickupEffect(float deltaTime) {
    static float angle;
    if (!AppMain::GetGame()->paused)
        angle += deltaTime * 2.0f;
    ParamTable* table = AppMain::GetParamTable();
    glDepthMask(GL_FALSE);
    glDisable(GL_DEPTH_TEST);
    FVec3 ambient(1.0f, 1.0f, 1.0f);
    FVec3 light(0.0f, 0.0f, 0.0f);
    table->Set(ParamTable::kLightCol, &light);
    table->Set(ParamTable::kAmbientCol, &ambient);
    FVec3 position(player->data.position.x, player->data.position.y + player->sackboy.halfHeight, 0.0f);
    {
        Matrix44 rotation = Matrix44::RotationZ(angle);
        AppMain::SetModelMatrix(rotation * Matrix44::Translation(position), pickupPauseBlend * 0.05f * 3.0f);
        pickupStarModel->RenderAll(PROGRAM_OF_MESH);
    }
    {
        Matrix44 rotation = Matrix44::RotationZ(angle * -2.0f);
        AppMain::SetModelMatrix(rotation * Matrix44::Translation(position), pickupPauseBlend * 0.05f * 2.0f);
        pickupStarModel->RenderAll(PROGRAM_OF_MESH);
    }
    AppMain::SetDefaultLights();
    glDepthMask(GL_TRUE);
    glEnable(GL_DEPTH_TEST);
}

/** Shows how to dash away from the Negativitron. */
void World::RenderNegitivitronTutorial(float deltaTime) {
    PrimitiveBuffer* buffer = AppMain::GetPrimitiveBuffer();
    buffer->SetBlendMode(PrimitiveBuffer::BLEND_ALPHA);
    float width = AppMain::GetLogicalWidth();
    float height = AppMain::GetLogicalHeight();
    float panelWidth = (float)Hud::GetImageWidth((Hud::Image)208);
    float panelHeight = (float)Hud::GetImageHeight((Hud::Image)208);
    float middleWidth = (float)Hud::GetImageWidth((Hud::Image)209);
    float middleHeight = (float)Hud::GetImageHeight((Hud::Image)210);
    float x = width - (panelWidth * 2.0f + middleWidth) * 0.5f - 51.0f;
    float y = height - (panelHeight * 2.0f + middleHeight) * 0.5f;
    NegativitronTutorial& tutorial = negativitronTutorial;
    Hud::AddScaledSprite((Hud::Image)371, buffer, x, y, 1.0f, 1.0f, true,
                         (int)(tutorial.blend * 255.0f) << 24 | 0xffffff);
    buffer->Print(AppMain::GetTrueTypeFont((AppMain::FontStyle)21), FVec2(x, y),
                  AppMain::GetTrueTypeFontSize((AppMain::FontStyle)20), 1.0f,
                  (int)(tutorial.blend * 255.0f) << 24 | 0xffffff, TEXT_ALIGN_CENTRE | TEXT_ALIGN_MIDDLE,
                  GetLoc(155, Resource::GetLocale()));
    if (tutorial.blend < 1.0f) {
        tutorial.blend += deltaTime * 2.0f;
        if (tutorial.blend > 1.0f)
            tutorial.blend = 1.0f;
    } else {
        tutorial.time += deltaTime;
    }
    tutorial.fingerPosition = FVec2(x + tutorial.swipe, y + (Hud::GetImageHeight((Hud::Image)212) * 0.5f +
                                                             Hud::GetImageHeight((Hud::Image)212) * 0.5f *
                                                                 (tutorial.fingerScale - 1.0f)));
    tutorial.touchPosition = FVec2(tutorial.fingerPosition.x + 0.0f, y + (Hud::GetImageHeight((Hud::Image)212) * 0.5f - 95.0f));
    switch (tutorial.step) {
    case 0:
        tutorial.fingerAlpha = 0;
        if (tutorial.time > 0.5f) {
            tutorial.swipe = -120.0f;
            tutorial.step = 1;
            tutorial.time = 0.0f;
        }
        break;
    case 1: {
        float blend = tutorial.time / 0.6f;
        if (blend >= 1.0f) {
            blend = 1.0f;
            tutorial.fingerDown = true;
            tutorial.touchScale = 1.0f;
            tutorial.touchAlpha = 255;
            tutorial.step = 2;
        }
        tutorial.fingerScale = 2.0f - blend;
        tutorial.fingerAlpha = (int)(blend * 255.0f);
        break;
    }
    case 2:
        tutorial.swipe += 30.0f;
        tutorial.touchScale = 1.0f;
        if (tutorial.swipe > 140.0f) {
            tutorial.swipe = 140.0f;
            tutorial.step = 3;
            tutorial.time = 0.0f;
        }
        break;
    case 3: {
        float blend = 1.0f - tutorial.time / 0.4f;
        if (blend <= 0.0f) {
            blend = 0.0f;
            tutorial.fingerDown = false;
            tutorial.step = 0;
            tutorial.time = 0.0f;
        }
        tutorial.fingerScale = 2.0f - blend;
        tutorial.touchScale = (1.0f - blend) * 0.75f * 4.0f + 1.0f;
        tutorial.fingerAlpha = (int)(blend * 255.0f / 3.0f);
        tutorial.touchAlpha = (int)(blend * 255.0f);
        break;
    }
    }
    Hud::AddScaledSprite((Hud::Image)212, buffer, tutorial.fingerPosition.x, tutorial.fingerPosition.y, tutorial.fingerScale,
                         tutorial.fingerScale, true, tutorial.fingerAlpha << 24 | 0xffffff);
    Hud::AddScaledSprite((Hud::Image)211, buffer, tutorial.touchPosition.x, tutorial.touchPosition.y, tutorial.touchScale,
                         tutorial.touchScale, true, tutorial.touchAlpha << 24 | 0xffffff);
}

/** Shows who is next on the leaderboard and how much is missing, or how much is missing to the player's own best. */
void World::RenderNextLeaderboardScore(float x, float y) {
    if (game->paused || game->introScreenActive || player->data.unknownE0a)
        return;
    int score = AppMain::GetPlayerState()->runStats[STAT_SCORE];
    if (leaderboards->getLeaderboardNumEntries(0) > 0) {
        if (leaderboardPosition >= 0) {
            if ((int)leaderboards->getLeaderboardScore(0, leaderboardPosition) < score) {
                leaderboardPosition--;
                nextScoreAvatar = leaderboards->getLeaderboardAvatar(0, leaderboardPosition);
            }
            AppMain::FormatKNumberString(leaderboards->getLeaderboardScore(0, leaderboardPosition) - score, nextScoreText);
            FreeTypeFont* font = AppMain::GetTrueTypeFont((AppMain::FontStyle)10);
            AppMain::GetPrimitiveBuffer()->PrintRotate(font, FVec2(x + nextScoreSize / 2.2f, y + (nextScoreSize + 20.0f)),
                                                       AppMain::GetTrueTypeFontSize((AppMain::FontStyle)0), 1.0f, 5.0f,
                                                       0xffffffff, TEXT_ALIGN_CENTRE | TEXT_ALIGN_MIDDLE, "%s", nextScoreText);
            if (!nextScoreAvatar && leaderboards->getLeaderboardEntryType(0, leaderboardPosition) == 1)
                nextScoreAvatar = leaderboards->getLeaderboardAvatar(0, leaderboardPosition);
            else if (!leaderboards->hasAvatar(0, leaderboardPosition))
                nextScoreAvatar = 0;
            if (leaderboards->getLeaderboardEntryType(0, leaderboardPosition) == 0 &&
                (int)leaderboards->getLeaderboardAvatarID(0, leaderboardPosition) > 0 &&
                (int)leaderboards->getLeaderboardAvatarID(0, leaderboardPosition) < Hud::IMAGE_COUNT) {
                Hud::AddScaledSprite((Hud::Image)leaderboards->getLeaderboardAvatarID(0, leaderboardPosition),
                                     AppMain::GetPrimitiveBuffer(), x + 30.0f, y + 32.0f, 1.0f, 1.0f, true, 0xffffffff);
                Hud::AddScaledSprite((Hud::Image)70, AppMain::GetPrimitiveBuffer(), x + 30.0f, y + 32.0f, 1.0f, 1.0f, true,
                                     0xffffffff);
            } else if (nextScoreAvatar) {
                AppMain::GetPrimitiveBuffer()->SetTexture(nextScoreAvatar);
                AppMain::GetPrimitiveBuffer()->AddQuad(
                    FVec2(x, y), FVec2(x + nextScoreSize, y + 4.0f), FVec2(x + (nextScoreSize - 4.0f), y + nextScoreSize),
                    FVec2(x - 4.0f, y + (nextScoreSize - 4.0f)), FVec2(0.0f, 1.0f), FVec2(1.0f, 1.0f), FVec2(1.0f, 0.0f),
                    FVec2(0.0f, 0.0f), 0xffffffff, 0xffffffff, 0xffffffff, 0xffffffff);
                Hud::AddScaledSprite((Hud::Image)70, AppMain::GetPrimitiveBuffer(), x + 30.0f, y + 32.0f, 1.0f, 1.0f, true,
                                     0xffffffff);
            } else {
                Hud::AddScaledSprite((Hud::Image)72, AppMain::GetPrimitiveBuffer(), x + 30.0f, y + 32.0f, 1.0f, 1.0f, true,
                                     0xffffffff);
            }
        } else if (AppMain::GetPlayerState()->bestStats[STAT_SCORE].i > AppMain::GetPlayerState()->runStats[STAT_SCORE]) {
            AppMain::FormatKNumberString(AppMain::GetPlayerState()->bestStats[STAT_SCORE].i - score, nextScoreText);
            FreeTypeFont* font = AppMain::GetTrueTypeFont((AppMain::FontStyle)10);
            AppMain::GetPrimitiveBuffer()->PrintRotate(font, FVec2(x + nextScoreSize / 2.2f, y + (nextScoreSize + 20.0f)),
                                                       AppMain::GetTrueTypeFontSize((AppMain::FontStyle)0), 1.0f, -5.0f,
                                                       0xffffffff, TEXT_ALIGN_CENTRE | TEXT_ALIGN_MIDDLE, "%s", nextScoreText);
            Hud::AddScaledSprite((Hud::Image)72, AppMain::GetPrimitiveBuffer(), x + 30.0f, y + 35.0f, 1.1f, 1.1f, true,
                                 0xffffffff);
        }
    } else if (AppMain::GetPlayerState()->bestStats[STAT_SCORE].i > AppMain::GetPlayerState()->runStats[STAT_SCORE]) {
        AppMain::FormatKNumberString(AppMain::GetPlayerState()->bestStats[STAT_SCORE].i - score, nextScoreText);
        FreeTypeFont* font = AppMain::GetTrueTypeFont((AppMain::FontStyle)10);
        AppMain::GetPrimitiveBuffer()->PrintRotate(font, FVec2(x + nextScoreSize / 2.2f, y + (nextScoreSize + 20.0f)),
                                                   AppMain::GetTrueTypeFontSize((AppMain::FontStyle)0), 1.0f, -5.0f,
                                                   0xffffffff, TEXT_ALIGN_CENTRE | TEXT_ALIGN_MIDDLE, "%s", nextScoreText);
        Hud::AddScaledSprite((Hud::Image)72, AppMain::GetPrimitiveBuffer(), x + 30.0f, y + 35.0f, 1.1f, 1.1f, true,
                             0xffffffff);
    }
}
