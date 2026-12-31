#include <GLES2/gl2.h>
#include <GLES2/gl2ext.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

#include "AppMain.h"
#include "Game.h"
#include "Hud.h"
#include "Player.h"
#include "Prefab.h"
#include "PrimitiveBuffer.h"
#include "World.h"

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
