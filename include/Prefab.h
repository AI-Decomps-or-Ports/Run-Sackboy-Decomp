#pragma once
#include "Engine.h"
#include "Pak.h"
#include "types.h"

class GenericModel;
class IndexBuffer;
class Texture;
class VertexBuffer;
struct BoxIntersection;
struct Prefab;

/** The models of the props, each loaded once however many prefabs use it. */
struct PropManager {
    GenericModel* models[256];   /* 0x0 */
    u32 hashes[256];             /* 0x400: StringCrc32 of the path */
    int references[256];         /* 0x800 */

    static PropManager g_propManager;

    /** Index of a path that is in use already, or -1. */
    inline int Find(u32 hash) const {
        for (u32 i = 0; i < 256; i++)
            if (hashes[i] == hash)
                return i;
        return -1;
    }

    inline int Add(const char* path, bool async) {
        u32 hash = StringCrc32(path);
        int index = Find(hash);
        if (index != -1) {
            references[index]++;
            return index;
        }
        for (u32 i = 0; i < 256; i++) {
            if (!references[i]) {
                models[i] = Resource::LoadModel(path, false, true, AppMain::GetEnableOffscreenRender(),
                                                (AsyncFile::Priority)async);
                references[i] = 1;
                hashes[i] = hash;
                return i;
            }
        }
        return -1;
    }

    void Release(int index) {
        if (references[index] > 0 && --references[index] == 0) {
            if (models[index]) {
                delete models[index];
                models[index] = 0;
            }
            hashes[index] = 0;
        }
    }
};

/** The same for the pictures of the ground. */
struct TileManager {
    Texture* textures[256];      /* 0x0 */
    u32 hashes[256];             /* 0x400 */
    int references[256];         /* 0x800 */

    static TileManager g_tileManager;
    int Find(u32 hash) const;
    int Add(const char* path, bool async);
    void Release(int index) {
        if (references[index] > 0 && --references[index] == 0) {
            if (textures[index]) {
                delete textures[index];
                textures[index] = 0;
            }
            hashes[index] = 0;
        }
    }
};

/** Kinds of props, named after what the code does with them. The number is also that of the model: Models/Props/prop<n>. */
enum PropType {
    PROP_BUBBLE = 0,
    PROP_BIG_BUBBLE = 180,          /* what the Double Bubble upgrade turns bubbles into */
    PROP_BIG_BUBBLE_2 = 181,        /* probably another size of it */
    PROP_JETPACK_PICKUP = 5,
    PROP_SPIKES = 20,               /* 20 and 21, probably */
    PROP_SPIKES_2 = 21,
    PROP_HEART = 189,               /* a Save-Me Heart */
    PROP_GLIDER_PICKUP = 329,
    PROP_MAGNET_PICKUP = 330,
    PROP_JAMMED_MISSILE = 401,      /* probably: a missile while the jammer boost is active */
    PROP_FREEBIE = 460,             /* gives a boost for free, once */
    PROP_CREDITS_SCOREBOARD = 599,
    PROP_TUTORIAL_TRIGGER = 434,
    PROP_FIRST_COSTUME_PICKUP = 474,
    PROP_LAST_COSTUME_PICKUP = 478
};

/** Bits of Prop::flags. */
enum PropFlag {
    PROP_FLAG_BEHAVIOUR = 1 << 0,
    PROP_FLAG_ACTIVATE = 1 << 1,
    PROP_FLAG_DEADLY = 1 << 2,         /* probably */
    PROP_FLAG_UNBREAKABLE = 1 << 3,    /* probably: stays when Sackboy hits it */
    PROP_FLAG_BOUNCE_FROM_TOP = 1 << 5,  /* a bounce pad that first puts Sackboy on top of it, probably */
    PROP_FLAG_ENEMY = 1 << 6,          /* probably: counts for the missions when popped */
    PROP_FLAG_OWN_SCALE = 1 << 8,      /* not relative to the parent */
    PROP_FLAG_OWN_ROTATION = 1 << 9,
    PROP_FLAG_OWN_POSITION = 1 << 10,
    PROP_FLAG_APPEARS = 1 << 11,       /* only there while active */
    PROP_FLAG_KEEP = 1 << 13,          /* not popped when Sackboy jumps on the enemy that it is a part of */
    PROP_FLAG_DEADLY_TOUCH = 1 << 14,  /* probably */
    PROP_FLAG_LOOSENS = 1 << 12,       /* comes off its parent when switched on */
    PROP_FLAG_HIDDEN = 1 << 15,        /* never drawn */
    PROP_FLAG_ROPE = 1 << 21,          /* a piece of rope: drawn from here to its first child */
    PROP_FLAG_TUTORIAL = 1 << 27,      /* only there for the tutorial */
    PROP_FLAG_ONLY_GLIDING = 1 << 30,  /* only touched with the glider */
    PROP_FLAG_RANDOM_PHASE = 1 << 31,

    /* What may be put in its place. */
    PROP_FLAG_MAYBE_GLIDER = 1 << 16,
    PROP_FLAG_MAYBE_GOODY = 1 << 17,   /* a sticker, a heart or something free */
    PROP_FLAG_ELECTRIC = 1 << 20,      /* drawn with electricity running over it */
    PROP_FLAG_MAYBE_MAGNET = 1 << 24,
    PROP_FLAG_PICKUP = 1 << 25,        /* one of the costume pickups; they turn around */
    PROP_FLAG_MAYBE_JETPACK = 1 << 29
};

/** Ids of PrefabPropBehaviourData::kind that are known. */
enum PropBehaviour {
    BEHAVIOUR_BOUNCE_PAD = 3,
    BEHAVIOUR_JITTER = 4,              /* moves a little at random when activated */
    BEHAVIOUR_ROPE = 7                 /* probably */
};

/** How a prop moves. Read from the file. */
struct PrefabPropBehaviourData {
    u16 unknown0;
    u16 kind;                /* 0x2, PropBehaviour */
    UNKNOWN(0x4, 0x14);
    union {
        float parentDistance;     /* 0x14, for BEHAVIOUR_ROPE */
        float bounceSpeed;        /* 0x14, for BEHAVIOUR_BOUNCE_PAD */
    };
    union {
        float grandparentDistance;  /* 0x18 */
        float bounceAngle;          /* 0x18: degrees that the pad turns by */
    };
    UNKNOWN(0x1c, 0x24);
};

/** What makes a prop start. Read from the file. */
struct PrefabPropActivateData {
    u16 onKind;              /* 0x0, PropTrigger: what switches it on; 0 if nothing does */
    u16 offKind;             /* 0x2: what switches it off again */
    float onDelay;           /* 0x4, seconds */
    UNKNOWN(0x8, 0x14);
    float offDelay;          /* 0x14 */
    UNKNOWN(0x18, 0x24);
};

/** Triggers that other props cause. "Popped" also counts props that were never there. */
enum PropTrigger {
    TRIGGER_PARENT_ON = 5,
    TRIGGER_PARENT_OFF = 6,
    TRIGGER_ANY_CHILD_ON = 7,
    TRIGGER_ANY_CHILD_OFF = 8,
    TRIGGER_ALL_CHILDREN_ON = 9,
    TRIGGER_ALL_CHILDREN_OFF = 10,
    TRIGGER_PARENT_VISIBLE = 11,
    TRIGGER_PARENT_POPPED = 12,
    TRIGGER_ALL_CHILDREN_VISIBLE = 15,
    TRIGGER_ALL_CHILDREN_POPPED = 16,
    TRIGGER_ANY_CHILD_VISIBLE = 17,
    TRIGGER_ANY_CHILD_POPPED = 18
};

/** An object in a prefab: a bubble, an enemy, a spike, a trigger... */
class Prop {
public:
    // The first 40 bytes come from the file.
    short type;              /* 0x0, PropType */
    short parent;            /* 0x2, -1 if it has none */
    u32 flags;               /* 0x4, PropFlag */
    u8 behaviourIndex;       /* 0x8 */
    u8 behaviourIndex2;      /* 0x9 */
    u8 activateIndex;        /* 0xa */
    UNKNOWN(0xb, 0xc);
    u8 unknownC;             /* 0xc: 2 for a big bubble */
    UNKNOWN(0xd, 0x10);
    float baseRotation;      /* 0x10 */
    float baseScale;         /* 0x14 */
    float unknown18;         /* 0x18 */
    float baseX;             /* 0x1c */
    float baseY;             /* 0x20 */
    float baseZ;             /* 0x24 */
    PrefabPropBehaviourData* behaviour;   /* 0x28 */
    PrefabPropBehaviourData* behaviour2;  /* 0x2c */
    PrefabPropActivateData* activate;     /* 0x30 */
    Prefab* prefab;          /* 0x34 */
    FVec3 position;          /* 0x38, from the start of the prefab */
    FVec3 offset;            /* 0x44, probably */
    FVec3 velocity;          /* 0x50, probably */
    float scale;             /* 0x5c */
    float radius;            /* 0x60, probably: unknown18 * scale / 20 */
    float swell;             /* 0x64: 1, and up to 1.5 when it is touched, probably; above 1 it glows */
    float unknown68;         /* 0x68 */
    float rotation;          /* 0x6c, in radians */
    float phase;             /* 0x70: random from 0 to 1 with PROP_FLAG_RANDOM_PHASE */
    float unknown74;         /* 0x74 */
    short unknown78;         /* 0x78, starts at -1 */
    short unknown7a;         /* 0x7a, starts at -1 */
    short firstChild;        /* 0x7c, -1 if none */
    short nextSibling;       /* 0x7e, -1 if none */
    short model;             /* 0x80: index in PropManager */
    short unknown82;         /* 0x82 */
    u8 rippleIndex;          /* 0x84: where the wave that runs through the bubbles gets to it */
    bool visible;            /* 0x85 */
    bool active;             /* 0x86 */
    bool unknown87;          /* 0x87 */
    bool released;           /* 0x88: a sticky prop that Sackboy has left */
    bool unknown89;          /* 0x89 */
    bool noseGlows;          /* 0x8a: a missile whose nose flickers */
    bool ownLight;           /* 0x8b: not lit like the prefab. For bubbles, stickers and pickups */
    bool darkLight;          /* 0x8c: lit by the ambient light only */
    bool ripples;            /* 0x8d */
    bool isSticker;          /* 0x8e */
    AudioSource* sound;      /* 0x90: only ours while its playId is soundId */
    u32 soundId;             /* 0x94 */

    Prop() {}
    ~Prop() {
        if (sound) {
            sound->Stop();
            sound = 0;
        }
        PropManager::g_propManager.Release(model);
    }

    void InitState(Pak::File* file, PrefabPropBehaviourData* behaviours, PrefabPropActivateData* activates, Prefab* owner);
    void InitGeometry(Prop* props, float prefabX, bool alternative, bool async);
    FVec3 GetPosWorldSpace();
    static int PosToRippleIndex(float x, float y);
    int RayTest(const FVec2& from, const FVec2& to, FVec2& outHit) const;
    void ResolveCollision();

    /** Hides it, and those of its children that are not worth anything (or, with all, every one). */
    void Hide(Prop* props, bool all) {
        visible = false;
        active = false;
        for (int i = firstChild; i >= 0; i = props[i].nextSibling) {
            if (all || props[i].unknownC == 0) {
                props[i].visible = false;
                props[i].active = false;
            }
        }
    }
    /** Lets it move with the wave that runs through the bubbles. */
    void StartRipple() {
        ownLight = true;
        ripples = true;
        rippleIndex = PosToRippleIndex(baseX, baseY);
    }

    /** How big it is drawn, with the wave that runs through the bubbles. */
    float GetDrawScale() const;

    PrefabPropBehaviourData* CurrentBehaviour() const { return active ? behaviour2 : behaviour; }
};

/** A piece of ground with one tile picture. */
struct PrefabMesh {
    // The first 20 bytes come from the file.
    int tile;                /* 0x0: number of the picture, Tiles/tile<n> */
    int seam;                /* 0x4: number of the picture of the second layer, Seams/seam<n> */
    int vertexCount;         /* 0x8 */
    int indexCount;          /* 0xc */
    int blendIndexCount;     /* 0x10: 0 if it has no second layer */
    VertexBuffer* vertices;  /* 0x14 */
    IndexBuffer* indices;    /* 0x18 */
    IndexBuffer* blendIndices;  /* 0x1c */
    u16* rangeStart;         /* 0x20: for each step along the prefab, the first triangle of it... */
    u16* rangeEnd;           /* 0x24: ...and the last, so that only what is on screen is drawn */
    u16* blendRangeStart;    /* 0x28 */
    u16* blendRangeEnd;      /* 0x2c */
    int rangeCount;          /* 0x30 */
    int texture;             /* 0x34: index in TileManager */
    int blendTexture;        /* 0x38 */
    u32 attributes;          /* 0x3c: where the shader wants position, texture coordinate and colour, 4 bits each */

    ~PrefabMesh();
    void Init(Pak::File* file, int columns, bool alternative, bool async);
    void Render(int from, int to, bool flag);
};

/** Part of the ground that can be stood on, one per step along the prefab. */
struct PrefabSurface {
    float top;               /* 0x0 */
    float bottom;            /* 0x4 */
    short topSurface;        /* 0x8 */
    short bottomSurface;     /* 0xa */
    int next;                /* 0xc: same surface in the next step, below 1 if it ends */
    int above;               /* 0x10: another surface in the same step, or -1 */
};

/** Start of a prefab file. */
struct PrefabHeader {
    int unknown0;
    int unknown4;
    float width;             /* 0x8 */
    UNKNOWN(0xc, 0x18);
    u32 meshCount;           /* 0x18 */
    u32 propCount;           /* 0x1c */
    u8 behaviourCount;       /* 0x20 */
    u8 activateCount;        /* 0x21 */
    UNKNOWN(0x22, 0x24);
    float stepWidth;         /* 0x24 */
    int stepCount;           /* 0x28 */
    int surfaceCount;        /* 0x2c */
};

/** A piece of level: ground, and the props on it. The run is made of them. */
struct Prefab {
    bool pending;            /* 0x0: still loading in the background */
    int request;             /* 0x4: AsyncFile request */
    Prefab* previousPending; /* 0x8 */
    Prefab* nextPending;     /* 0xc */
    int unknown10;
    float unknown14;         /* 0x14 */
    float x;                 /* 0x18: where it is now; it moves towards the player */
    FVec3 diffuse;           /* 0x1c */
    FVec3 ambient;           /* 0x28 */
    union {
        PrefabHeader header; /* 0x34 */
        struct {
            UNKNOWN(0x34, 0x3c);
            float width;     /* 0x3c */
            UNKNOWN(0x40, 0x4c);
            u32 meshCount;   /* 0x4c */
            u32 propCount;   /* 0x50 */
            u8 behaviourCount;  /* 0x54 */
            u8 activateCount;   /* 0x55 */
            float stepWidth; /* 0x58 */
            int stepCount;   /* 0x5c */
            int surfaceCount;  /* 0x60 */
        };
    };
    PrefabMesh* meshes;      /* 0x64 */
    PrefabSurface* surfaces; /* 0x68 */
    Prop* props;             /* 0x6c */
    char* propsBackup;       /* 0x70: a copy of how the props were at the start, for the tutorial */
    u16* propOrder;          /* 0x74 */
    PrefabPropBehaviourData* behaviours;  /* 0x78 */
    PrefabPropActivateData* activates;    /* 0x7c */
    int gooTile;             /* 0x80: index in TileManager */
    int electricTile;        /* 0x84 */
    int electricUvTile;      /* 0x88 */
    float pickupSpin;        /* 0x8c: how far the pickups have turned, in radians */
    bool electricDisabled;   /* 0x90 */
    bool alternative;        /* 0x91 */
    bool keepBackup;         /* 0x92 */

    /** The prefabs that are still loading. */
    static Prefab* g_pFirstPending;

    /** Loads it now, or starts loading it in the background. */
    Prefab(const char* path, float startX, bool useAlternative, bool async, bool backup) {
        memset(this, 0, sizeof(Prefab));
        diffuse.x = 1.2f;
        diffuse.y = 1.2f;
        diffuse.z = 1.2f;
        ambient.x = 0.6f;
        ambient.y = 0.6f;
        ambient.z = 0.6f;
        pending = false;
        keepBackup = backup;
        if (async == true) {
            alternative = useAlternative;
            pending = true;
            request = Resource::RequestFile(path, 0, AsyncFile::PRIORITY_1);
            nextPending = g_pFirstPending;
            g_pFirstPending = this;
            if (nextPending)
                nextPending->previousPending = this;
        } else {
            Pak::File* file = Resource::OpenFile(path);
            Init(file, startX, useAlternative, false, backup);
            file->Close();
            delete file;
        }
    }
    ~Prefab();
    void Init(Pak::File* file, float x, bool alternative, bool async, bool keepBackup);
    static void UpdateAsync();

    static void UpdatePropRipple();
    void ResetProps();
    void RestorePropsFromBackup();
    void DeleteAllProps();
    void HideAllProps();
    void HideDangers();
    void HideTutorialTriggers();
    void CreateJetpackProps(bool create);
    void ResetPickups();
    void UpgradeAllBubbles();
    void StopAudio();

    /** Takes it out of the list of those that are still loading. */
    void RemovePending() {
        pending = false;
        if (g_pFirstPending == this)
            g_pFirstPending = nextPending;
        if (previousPending)
            previousPending->nextPending = nextPending;
        if (nextPending)
            nextPending->previousPending = previousPending;
        previousPending = 0;
        nextPending = 0;
    }

    /** The parent of the parent of... a prop. */
    Prop* GetRoot(Prop* prop) const {
        while (prop->parent != -1)
            prop = &props[prop->parent];
        return prop;
    }

    /** Takes a prop away from its parent. */
    void RemoveChild(Prop* prop) {
        int index = (u32)((char*)prop - (char*)props) / sizeof(Prop);
        Prop* self = &props[index];
        if (self->parent != -1) {
            Prop& parent = props[self->parent];
            if (parent.firstChild == index) {
                parent.firstChild = props[index].nextSibling;
            } else {
                int i = parent.firstChild;
                while (&props[i] && props[i].nextSibling != -1) {
                    if (props[i].nextSibling == index) {
                        props[i].nextSibling = props[index].nextSibling;
                        break;
                    }
                    i = props[i].nextSibling;
                }
            }
        }
        self->parent = -1;
    }

    /** The first prop of a type, or -1. */
    int FindProp(int type, bool visibleOnly) const {
        if (pending)
            return -1;
        if (visibleOnly == true) {
            for (u32 i = 0; i < propCount; i++)
                if (props[i].type == type && props[i].visible)
                    return i;
        } else {
            for (u32 i = 0; i < propCount; i++)
                if (props[i].type == type)
                    return i;
        }
        return -1;
    }

    void PopProp(Prop* prop, bool byPlayer, bool withShield);
    void PopHierarchy(Prop* prop, bool& ioCounted, bool byPlayer, bool withShield);
    void PopBrain(Prop* prop, bool byPlayer, bool withShield);
    void PopBrainHierarchy(Prop* prop, bool& ioCounted, bool byPlayer, bool withShield);
    bool CheckChildActivateStateAll(Prop* prop, bool active);
    bool CheckChildVisibleStateAll(Prop* prop, bool visible);
    void CheckIndirectTriggers(Prop* prop, bool activeChanged, bool visibleChanged);
    void CheckSpawnAppearParticle(Prop* prop, float x);
    void ToggleActive(Prop* prop);
    void UpdateProps(float, const FVec2&, float, float, float, float, u32&, u32&);

    float GetCollisionPos(const FVec2& from, const FVec2& to, Prop*& outProp, BoxIntersection* outIntersection, bool, u32 flags);
    float GetCollisionPosH(float prefabX, float fromX, float toX, float y, int& outSurface);
    float GetCollisionPosV(float prefabX, float x, float fromY, float toY, int& outSurface, float& outSlope);

    Texture* GetElectricTexture();
    Texture* GetElectricTextureUV();
    void Render(const FVec2& from, const FVec2& to);
    bool IsPropDrawn(const Prop& prop, const FVec3& position, GenericModel* model, const FVec2& clipMin, const FVec2& clipMax);
    void RenderOpaque(const FVec2& from, const FVec2& to);
    void RenderBlend(const FVec2& from, const FVec2& to);
    void RenderRefract(const FVec2& from, const FVec2& to);
};
