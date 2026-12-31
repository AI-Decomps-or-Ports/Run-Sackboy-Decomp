#include "Player.h"
#include "Prefab.h"
#include "World.h"

/* A prop is drawn at 1/20 of the size of its model. */
static const float PROP_SCALE = 0.05f;

extern float g_propRipple[32];

/** Whether a prop is on the screen, and not hidden for some other reason. */
inline bool Prefab::IsPropDrawn(const Prop& prop, const FVec3& position, GenericModel* model, const FVec2& clipMin,
                                const FVec2& clipMax) {
    return position.x + prop.scale * model->boundsMax.x * PROP_SCALE > clipMin.x &&
           position.x + prop.scale * model->boundsMin.x * PROP_SCALE < clipMax.x &&
           position.y + prop.scale * model->boundsMax.y * PROP_SCALE > clipMin.y &&
           position.y + prop.scale * model->boundsMin.y * PROP_SCALE < clipMax.y;
}

inline float Prop::GetDrawScale() const {
    float result = scale * swell * PROP_SCALE;
    if (rippleIndex != 255)
        result *= g_propRipple[rippleIndex] * 0.1f + 1.0f;
    return result;
}

/** Draws the see-through parts of the props. */
void Prefab::RenderBlend(const FVec2& clipMin, const FVec2& clipMax) {
    if (pending)
        return;
    World* world = AppMain::GetGame()->world;
    GenericModel* noseModel = world->missileNoseModel;
    GenericModel* beamModel = world->bounceBeamModel;
    ParamTable* table = AppMain::GetParamTable();
    float gliderTime = AppMain::GetPlayer()->data.pickupTime[0];
    static int flicker;
    if (!AppMain::GetPaused())
        flicker = (flicker + 1) & 3;
    for (u32 i = 0; i < propCount; i++) {
        Prop& prop = props[i];
        if (!prop.visible)
            continue;
        if ((prop.flags & PROP_FLAG_APPEARS) && !prop.active)
            continue;
        bool noGlider = !(prop.flags & PROP_FLAG_ONLY_GLIDING);
        if (!(noGlider || gliderTime > 0.0f))
            continue;
        if (prop.flags & PROP_FLAG_HIDDEN)
            continue;
        GenericModel* model = PropManager::g_propManager.models[prop.model];
        FVec3 position(prop.position.x + x, prop.position.y, prop.position.z);
        if (!IsPropDrawn(prop, position, model, clipMin, clipMax))
            continue;
        const Matrix44& rotation = Matrix44::RotationZ(prop.rotation);
        const Matrix44& translation = Matrix44::Translation(position);
        float drawScale = prop.GetDrawScale();
        AppMain::SetModelMatrix(rotation * translation, drawScale);
        table->Set(ParamTable::kLightCol, &diffuse);
        table->Set(ParamTable::kAmbientCol, &ambient);
        model->RenderTransparent(PROGRAM_OF_MESH);
        AppMain::SetDefaultLights();
        model->RenderAdditive(PROGRAM_OF_MESH);
        if (prop.swell > 1.0f) {
            float glow = (prop.swell - 1.0f) * 2.0f;
            FVec3 glowLight(glow, glow, glow);
            FVec3 noLight(0.0f, 0.0f, 0.0f);
            table->Set(ParamTable::kLightCol, &noLight);
            table->Set(ParamTable::kAmbientCol, &glowLight);
            beamModel->RenderBlended(PROGRAM_OF_MESH);
        }
        if (prop.noseGlows) {
            bool missile = prop.type == 106 || prop.type == PROP_JAMMED_MISSILE;
            if ((missile || prop.type == 183) && flicker < 2) {
                AppMain::SetDefaultLights();
                noseModel->RenderBlended(PROGRAM_OF_MESH);
            }
        }
    }
    AppMain::SetDefaultLights();
}

/** Draws the parts of the props that bend the picture behind them. */
void Prefab::RenderRefract(const FVec2& clipMin, const FVec2& clipMax) {
    if (pending)
        return;
    AppMain::SetDefaultLights();
    float gliderTime = AppMain::GetPlayer()->data.pickupTime[0];
    AppMain::SetReflectParams();
    for (u32 i = 0; i < propCount; i++) {
        Prop& prop = props[i];
        if (!prop.visible)
            continue;
        if ((prop.flags & PROP_FLAG_APPEARS) && !prop.active)
            continue;
        bool noGlider = !(prop.flags & PROP_FLAG_ONLY_GLIDING);
        if (!(noGlider || gliderTime > 0.0f))
            continue;
        if (prop.flags & PROP_FLAG_HIDDEN)
            continue;
        GenericModel* model = PropManager::g_propManager.models[prop.model];
        FVec3 position(prop.position.x + x, prop.position.y, prop.position.z);
        if (!IsPropDrawn(prop, position, model, clipMin, clipMax))
            continue;
        const Matrix44& rotation = Matrix44::RotationZ(prop.rotation);
        const Matrix44& translation = Matrix44::Translation(position);
        float drawScale = prop.GetDrawScale();
        AppMain::SetModelMatrix(rotation * translation, drawScale);
        model->RenderRefracting(PROGRAM_OF_MESH);
    }
}

/** Draws the solid parts of the props, also into the shadow map. */
void Prefab::RenderOpaque(const FVec2& clipMin, const FVec2& clipMax) {
    if (pending)
        return;
    bool shadowPass = AppMain::GetShadowPass();
    Texture* electric = GetElectricTexture();
    if (!electric)
        return;
    Texture* electricUv = GetElectricTextureUV();
    if (!electricUv)
        return;
    ParamTable* table = AppMain::GetParamTable();
    table->Set(ParamTable::kLightCol, &diffuse);
    table->Set(ParamTable::kAmbientCol, &ambient);
    table->Set(ParamTable::kTex1, electricUv);
    table->Set(ParamTable::kTex2, electric);
    float gliderTime = AppMain::GetPlayer()->data.pickupTime[0];
    u32 electricMask = shadowPass ? 0 : PROP_FLAG_ELECTRIC;
    for (u32 i = 0; i < propCount; i++) {
        Prop& prop = props[i];
        if (!prop.visible)
            continue;
        if (prop.ownLight) {
            AppMain::SetDefaultLights();
        } else if (prop.darkLight) {
            static FVec3 black(0.0f, 0.0f, 0.0f);
            static FVec3 white(1.0f, 1.0f, 1.0f);
            table->Set(ParamTable::kLightCol, &black);
            table->Set(ParamTable::kAmbientCol, &white);
        } else {
            table->Set(ParamTable::kLightCol, &diffuse);
            table->Set(ParamTable::kAmbientCol, &ambient);
        }
        if ((prop.flags & PROP_FLAG_APPEARS) && !prop.active)
            continue;
        bool noGlider = !(prop.flags & PROP_FLAG_ONLY_GLIDING);
        if (!(noGlider || gliderTime > 0.0f))
            continue;
        if (prop.flags & PROP_FLAG_HIDDEN)
            continue;
        FVec3 position = prop.position;
        position.x += x;
        if (shadowPass == true) {
            if (prop.type == 9)
                continue;
        } else if (prop.isSticker && !AppMain::GetPaused() && AppMain::GetSpecialActive(5) == true) {
            AppMain::GetParticleSystem()->Add(26, position, FVec3(0.0f, 0.0f, 0.0f), 1);
        }
        GenericModel* model = PropManager::g_propManager.models[prop.model];
        if (!IsPropDrawn(prop, position, model, clipMin, clipMax))
            continue;
        if (prop.flags & PROP_FLAG_ROPE) {
            FVec3 target = props[prop.firstChild].position;
            target.x += x;
            FVec3 up(-1.0f, 0.0f, 0.0f);
            Matrix44 matrix;
            matrix.PointYAt(position, target, up);
            AppMain::SetModelMatrix(matrix, prop.GetDrawScale());
        } else if (prop.flags & PROP_FLAG_PICKUP) {
            const Matrix44& rotation = Matrix44::Rotation(FVec3(prop.rotation, pickupSpin, 0.0f));
            const Matrix44& translation = Matrix44::Translation(position);
            float drawScale = prop.GetDrawScale();
            AppMain::SetModelMatrix(rotation * translation, drawScale);
        } else {
            const Matrix44& rotation = Matrix44::RotationZ(prop.rotation);
            const Matrix44& translation = Matrix44::Translation(position);
            float drawScale = prop.GetDrawScale();
            AppMain::SetModelMatrix(rotation * translation, drawScale);
        }
        if (prop.flags & electricMask)
            model->RenderSolid(Shaders::GENERIC_VERTEX_TEX_SIMPLE_ELECTRIC);
        else
            model->RenderSolid(PROGRAM_OF_MESH);
    }
    AppMain::SetDefaultLights();
}
