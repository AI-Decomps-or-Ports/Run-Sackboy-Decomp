#pragma once
#include <stddef.h>

#include "AppMainBase.h"
#include "Hud.h"
#include "PrimitiveBuffer.h"
#include "Texture.h"
#include "types.h"

namespace Resource { int GetLocale(); }

namespace AppMain {
float GetLogicalWidth();
float GetLogicalHeight();
bool TouchTestRect(const FVec2& position, const FVec2& size, FVec2* outPosition, bool allowHeld);
}


/** Number 0 means "no picture" for the menus. */
const Hud::Image IMAGE_NONE = (Hud::Image)0;

namespace Menu {

/** Bits of Widget::flags. */
enum WidgetFlag {
    WIDGET_BUTTON = 1 << 0,           /**< draws images[]; the plain picture widgets use WIDGET_IMAGE */
    WIDGET_BOX = 1 << 1,              /**< a frame stretched from borderImage */
    WIDGET_IMAGE = 1 << 2,
    WIDGET_SLIDER = 1 << 3,           /**< holds other widgets and scrolls them */
    WIDGET_VISIBLE = 1 << 4,
    WIDGET_ENABLED = 1 << 5,
    WIDGET_SCROLL_X = 1 << 6,
    WIDGET_SCROLL_Y = 1 << 7,
    WIDGET_CLAMP_SCROLL = 1 << 8,
    WIDGET_IN_SLIDER = 1 << 9,
    WIDGET_TOUCH_BOX = 1 << 10,       /**< reacts to touches although it has no picture */
    WIDGET_FIXED_SIZE = 1 << 11,      /**< keeps its size instead of taking it from the picture */
    WIDGET_NO_SNAP = 1 << 12,         /**< the slider does not come to rest on an item */
    WIDGET_SCROLL_TO_EDGES = 1 << 13, /**< the slider's limits come from the edges of its items, not their middles */
    WIDGET_SWIPER_X = 1 << 14,
    WIDGET_SWIPER_Y = 1 << 15,
    WIDGET_PIE_CHART = 1 << 16,
    WIDGET_CLIP = 1 << 17,            /**< clipped to its own area */
    WIDGET_DIRTY = 1 << 18,           /**< the text has to be measured again */
    WIDGET_ADDITIVE = 1 << 19,
    WIDGET_BACK_BUTTON = 1 << 20,     /**< also released by the device's back button */
    WIDGET_CLAMP_X = 1 << 21,
    WIDGET_CLAMP_Y = 1 << 22
};

/** Bits of Widget::anchors: which of the anchor values UpdateBounds recomputes the position and size from. */
enum WidgetAnchor {
    ANCHOR_RIGHT = 1 << 0,
    ANCHOR_BOTTOM = 1 << 1,
    ANCHOR_CENTRE_X = 1 << 2,
    ANCHOR_CENTRE_Y = 1 << 3,
    ANCHOR_RELATIVE_X = 1 << 4,
    ANCHOR_RELATIVE_Y = 1 << 5,
    ANCHOR_STRETCH_X = 1 << 6,
    ANCHOR_STRETCH_Y = 1 << 7,
    ANCHOR_RELATIVE_WIDTH = 1 << 8,
    ANCHOR_RELATIVE_HEIGHT = 1 << 9
};

/** Bits of Widget::transition: how it comes in and goes out with its page. */
enum WidgetTransition {
    TRANSITION_GROW = 1 << 0,
    TRANSITION_GROW_X = 1 << 1,
    TRANSITION_GROW_Y = 1 << 2,
    TRANSITION_FROM_LEFT = 1 << 3,
    TRANSITION_FROM_RIGHT = 1 << 4,
    TRANSITION_FROM_TOP = 1 << 5,
    TRANSITION_FROM_BOTTOM = 1 << 6,
    TRANSITION_WHOLE_SCREEN = 1 << 7,  /**< moves by the size of the screen, not just out of view */
    TRANSITION_FADE = 1 << 8
};

/** Bits of Widget::align and Widget::textAlign. */
enum Align {
    ALIGN_CENTRE_X = 1 << 0,
    ALIGN_RIGHT = 1 << 1,
    ALIGN_CENTRE_Y = 1 << 2,
    ALIGN_BOTTOM = 1 << 3,
    ALIGN_CENTRE = ALIGN_CENTRE_X | ALIGN_CENTRE_Y
};

/** Widget::textPlacement: where the text goes. */
enum TextPlacement {
    TEXT_NONE = 0,
    TEXT_ABOVE = 1,
    TEXT_BELOW = 2,
    TEXT_CENTRE = 3
};

/** Anything on a menu page: a button, picture, text, frame or a scrolling list ("slider"). */
struct Widget {
    u32 flags;                  /* 0x0, WidgetFlag bits */
    u32 transition;             /* 0x4, WidgetTransition bits */
    u32 anchors;                /* 0x8, WidgetAnchor bits */
    float transitionDelay;      /* 0xc, added to the page's 0..1 transition */
    float transitionSpeed;      /* 0x10 */
    float scale;                /* 0x14 */
    float rotation;             /* 0x18, in degrees */
    FVec2 scroll;               /* 0x1c, sliders only */
    FVec2 scrollSpeed;          /* 0x24 */
    float itemFarScale;         /* 0x2c, size of a slider's items away from its middle */
    float itemNearDistance;     /* 0x30 */
    float itemFarDistance;      /* 0x34 */
    FVec2 position;             /* 0x38 */
    FVec2 size;                 /* 0x40 */
    FVec2 fromRightBottom;      /* 0x48, the anchor values follow */
    FVec2 fromCentre;           /* 0x50 */
    FVec2 relativePosition;     /* 0x58 */
    FVec2 marginRightBottom;    /* 0x60 */
    FVec2 relativeSize;         /* 0x68 */
    FVec2 boundsMin, boundsMax; /* 0x70 */
    FVec2 scrollMin, scrollMax; /* 0x80 */
    int pageCountX, pageCountY; /* 0x90, "swiper" sliders stop at whole pages */
    int pageX, pageY;           /* 0x98 */
    int nextPageX, nextPageY;   /* 0xa0 */
    FVec2 pageThreshold;        /* 0xa8, how far to pull before the page turns */
    float pageSpring;           /* 0xb0 */
    FVec2 pageSize;             /* 0xb4 */
    FVec2 pageOffset;           /* 0xbc */
    Texture* textures[2];       /* 0xc4, normal and pressed; used instead of images if set */
    Hud::Image images[2];       /* 0xcc, normal and pressed */
    Hud::Image borderImage;     /* 0xd4 */
    float borderSize;           /* 0xd8 */
    const char* text;           /* 0xdc, used instead of stringId if set */
    int stringId;               /* 0xe0 */
    int textAlign;              /* 0xe4, Align bits */
    int align;                  /* 0xe8, Align bits */
    float textScale;            /* 0xec */
    int textPlacement;          /* 0xf0, TextPlacement */
    FVec2 textPosition;         /* 0xf4 */
    FVec2 textPivot;            /* 0xfc */
    FVec2 textSize;             /* 0x104 */
    int fontStyle;              /* 0x10c, AppMain::FontStyle */
    u32 textColour;             /* 0x110 */
    u32 colour;                 /* 0x114 */
    int sound;                  /* 0x118, AudioFX::ID played on release */
    Widget* next;               /* 0x11c, on the page */
    union {
        Widget* lastItem;       /* 0x120, in a slider: the item added last */
        Widget* slider;         /* 0x120, in an item: the slider it belongs to */
    };
    Widget* selectedItem;       /* 0x124, the item a slider comes to rest on */
    Widget* touchedItem;        /* 0x128 */
    Widget* pressedItem;        /* 0x12c */
    Widget* nextItem;           /* 0x130, added after this one */
    Widget* previousItem;       /* 0x134 */
    FVec2 textOffset;           /* 0x138 */

    Widget() {
        memset(this, 0, offsetof(Widget, textOffset));
        textPlacement = TEXT_BELOW;
        textAlign = ALIGN_CENTRE_X;
        align = ALIGN_CENTRE;
        fontStyle = 0;
        borderImage = (Hud::Image)4;   /* "stretch_box" */
        stringId = -1;
        transitionSpeed = 1.0f;
        transitionDelay = 0.0f;
        pageCountX = pageCountY = 0;
        pageX = pageY = 0;
        pageThreshold = FVec2(0.1f, 0.1f);
        pageSpring = 0.3f;
        flags = WIDGET_DIRTY;
        position = FVec2(-10000.0f, -10000.0f);
        sound = 1;                     /* "PoppetSelect" */
    }

    void AddSliderItem(Widget* item);
    void UpdateBounds();
    void UpdateSliderSelection();
    float GetOffsetX();
    float GetOffsetY();
    void UpdateSliderClamp();
    void UpdateAnchors();
    void ScrollToTop();
    void ScrollToBottom();

    FVec2 GetOffset() { return FVec2(GetOffsetX(), GetOffsetY()); }
    FVec2 GetCentre() { return position + size * 0.5f + GetOffset(); }
    FVec2 GetScroll() { return scroll; }
    void SetScroll(const FVec2& newScroll) { scroll = newScroll; }
    FVec2 GetPosition() { return position; }
    FVec2 GetSize() { return size; }

    /** Turns a "swiper" slider to a page. */
    void SetPage(int x, int y) {
        if (pageCountX > x) {
            pageX = x;
            nextPageX = x;
        }
        if (pageCountY > y) {
            pageY = y;
            nextPageY = y;
        }
    }
    void SetFlag(u32 flag, bool on = true) {
        flags |= flag;
        if (!on)
            flags -= flag;
        UpdateBounds();
    }
    void SetVisible(bool visible) { SetFlag(WIDGET_VISIBLE, visible); }
    void SetEnabled(bool enabled) { SetFlag(WIDGET_ENABLED, enabled); }
    void SetScale(float newScale) {
        scale = newScale;
        UpdateBounds();
    }
    void SetRotation(float degrees) {
        rotation = degrees;
        UpdateBounds();
    }
    void SetPosition(const FVec2& newPosition) {
        position = newPosition;
        UpdateAnchors();
        UpdateBounds();
    }
    void SetX(float x) { SetPosition(FVec2(x, GetPosition().y)); }
    void SetY(float y) { SetPosition(FVec2(GetPosition().x, y)); }
    void SetSize(const FVec2& newSize) {
        size = newSize;
        UpdateAnchors();
        UpdateBounds();
    }
    void SetWidth(float width) { SetSize(FVec2(width, GetSize().y)); }
    void SetHeight(float height) { SetSize(FVec2(GetSize().x, height)); }
    void SetAnchor(u32 anchor) {
        anchors |= anchor;
        UpdateBounds();
    }
    void SetFont(int style) {
        flags |= WIDGET_DIRTY;
        fontStyle = style;
    }
    void SetTextAlign(int newAlign) {
        flags |= WIDGET_DIRTY;
        textAlign = newAlign;
    }
    void SetText(const char* newText) {
        flags |= WIDGET_DIRTY;
        text = newText;
        stringId = -1;
        UpdateBounds();
    }
    void SetText(int newStringId) {
        flags |= WIDGET_DIRTY;
        text = 0;
        stringId = newStringId;
        UpdateBounds();
    }
    void SetTextScale(float newScale) {
        textScale = newScale;
        UpdateBounds();
    }
    /** Shrinks the text if it is wider than this. */
    void FitText(float width) {
        if (textScale != 1.0f)
            SetTextScale(1.0f);
        float ratio = textSize.x / width;
        if (ratio > 1.0f)
            SetTextScale(1.0f / ratio);
    }
    /** Changes the normal (0) or pressed (1) picture and takes over its size. */
    void SetImage(Hud::Image image, int state = 0) {
        size = FVec2(Hud::GetImageWidth(image), Hud::GetImageHeight(image));
        images[state] = image;
        textures[state] = 0;
        UpdateBounds();
    }
    void SetBorder(Hud::Image image) {
        borderImage = image;
        borderSize = Hud::GetImageWidth(image) * 0.25f;
    }
    void SetBorder(Hud::Image image, float size) {
        SetBorder(image);
        borderSize = size;
    }
};

/** A screen, dialog or overlay made of widgets. */
struct Page {
    float time;                 /* 0x4, seconds since it was opened */
    bool scrolling;             /* 0x8, a slider is being dragged */
    bool touchStarted;          /* 0x9 */
    bool canScrollX;            /* 0xa */
    bool canScrollY;            /* 0xb */
    Widget* widgets;            /* 0xc */
    Widget* pressedWidget;      /* 0x10 */
    float unknown14;            /* 0x14 */
    float unknown18;            /* 0x18 */
    float transitionTime;       /* 0x1c, seconds; a transition takes 0.2 */
    bool entering;              /* 0x20 */
    bool exiting;               /* 0x21 */
    bool visible;               /* 0x22 */
    char name[33];              /* 0x23, only some pages have one; real length unknown */

    Page() {
        widgets = 0;
        pressedWidget = 0;
        scrolling = false;
        touchStarted = false;
        unknown14 = 1.0f;
        unknown18 = 1.0f;
        transitionTime = 0;
        entering = false;
        exiting = false;
        visible = true;
        canScrollX = true;
        canScrollY = true;
        time = 0;
    }
    virtual ~Page() {}
    virtual void OnBeginEnter() = 0;
    virtual void OnFinishEnter() {}
    virtual void OnBeginExit() {}
    virtual void OnFinishExit() {}
    virtual int OnUpdate(float deltaTime) = 0;
    virtual void OnRender(PrimitiveBuffer* buffer) {}
    virtual void RenderFramePostMenu2D(PrimitiveBuffer* buffer) {}
    virtual void OnPress(Widget* widget) {}
    virtual void OnRelease(Widget* widget) = 0;
    virtual void InitAllDynamicText() {}

    void BeginEnter();
    void FinishEnter();
    void BeginExit();
    void FinishExit();
    void UpdateButtons(bool touchEnabled, int layer);
    void RenderButtons(PrimitiveBuffer* buffer);
    void SetAllDirty();
    void UpdateBounds();
    void AttachWidget(Widget* widget);
    void MoveToTop(Widget* widget);
    Widget* AddButton(Hud::Image image, const FVec2& position, const char* text, u32 transition, Hud::Image pressedImage);
    Widget* AddButton(Hud::Image image, const FVec2& position, int stringId, u32 transition, Hud::Image pressedImage);
    Widget* AddImage(Hud::Image image, const FVec2& position, const char* text, u32 transition);
    Widget* AddImage(Hud::Image image, const FVec2& position, int stringId, u32 transition);
    Widget* AddText(const FVec2& position, float scale, const char* text, u32 transition);
    Widget* AddText(const FVec2& position, float scale, int stringId, u32 transition);
    Widget* AddBox(const FVec2& position, const FVec2& size, const char* text, u32 transition);
    Widget* AddSlider(const FVec2& topLeft, const FVec2& bottomRight);
    void UpdateSwiperX(Widget* slider, bool touching);
    void UpdateSwiperY(Widget* slider, bool touching);
};

/** A stack of pages. Layer 1 lies over layer 0 and takes its input. */
struct Layer {
    enum { MAX_DEPTH = 32 };
    Page* pages[MAX_DEPTH];
    Page* current;              /* 0x80, the one on screen */
    Page* pending;              /* 0x84, the one that comes when the current one has left */
    int depth;                  /* 0x88, index of the top of the stack */
};

enum { LAYER_COUNT = 2, MAX_WIDGETS = 2900 };

extern Layer g_layers[LAYER_COUNT];
extern Layer g_savedLayers[LAYER_COUNT];
extern bool g_bHaveSavedLayers;
extern Widget g_pWidget[MAX_WIDGETS];
extern int g_currentWidget;
extern bool g_bScreenPressed, g_bScreenWasPressed, g_bEnableInput;

u32 ReportMem();
Page* GetPage(u32 layer);
void ClearState();
bool SaveState();
bool RestoreState();
void Flush(bool immediately, int layer);
void SetPage(Page* page, int layer);
void PushPage(Page* page, int layer, bool immediately);
void PopPage(int layer, bool immediately);
Page* GetParent(u32 layer);
int UpdatePage(float deltaTime, u32 layer);
void RenderPage(PrimitiveBuffer* buffer, u32 layer);
void UpdateLayout();

}
