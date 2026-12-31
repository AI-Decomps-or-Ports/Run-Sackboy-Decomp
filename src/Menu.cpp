#include "Menu.h"
#include "Resource.h"
#include <math.h>
#include <string.h>

namespace AppMain {
FreeTypeFont* GetTrueTypeFont(FontStyle style);
int GetTrueTypeFontSize(FontStyle style);
bool HasBackBeenPressed();
float GetResolutionScalarRecip();
FVec2 TouchGetDragDelta(bool physical);
}
namespace AudioFX { void Play(ID sound, float volume, float pitch, bool loop, bool unknown); }

namespace Menu {

/** Page transitions take 1 / TRANSITION_SPEED seconds. */
static const float TRANSITION_SPEED = 5.0f;

static inline void StartEnter(Page* page) {
    page->entering = true;
    page->exiting = false;
    page->transitionTime = 0;
    page->BeginEnter();
}

static inline void StartExit(Page* page) {
    page->entering = false;
    page->exiting = true;
    page->transitionTime = 0;
    page->BeginExit();
}

u32 ReportMem() { return sizeof(Widget) * MAX_WIDGETS; }
Page* GetPage(u32 layer) { return g_layers[layer].current; }
void ClearState() { g_bHaveSavedLayers = false; }

/** Remembers the open pages, so that they can come back after an interruption. */
bool SaveState() {
    if (g_bHaveSavedLayers)
        return false;
    g_bHaveSavedLayers = true;
    for (int i = 0; i < LAYER_COUNT; i++)
        g_savedLayers[i] = g_layers[i];
    return true;
}

bool RestoreState() {
    if (!g_bHaveSavedLayers)
        return false;
    g_bHaveSavedLayers = false;
    for (int i = 0; i < LAYER_COUNT; i++) {
        Flush(true, i);
        g_layers[i] = g_savedLayers[i];
        Page* page = g_layers[i].current;
        page->exiting = false;
        page->entering = true;
        page->transitionTime = 0;
        page->BeginEnter();
    }
    return true;
}

/** Closes the layer's page. ORIGINAL BEHAVIOR: without a page and with `immediately`, nothing is reset but the stack. */
void Flush(bool immediately, int layer) {
    Layer& l = g_layers[layer];
    l.pending = 0;
    l.depth = 0;
    if (immediately == true) {
        if (l.current) {
            l.current->FinishExit();
            l.current = 0;
        }
    } else if (l.current) {
        StartExit(l.current);
    } else {
        l.current = 0;
    }
}

void Page::BeginEnter() {
    time = 0;
    pressedWidget = 0;
    scrolling = false;
    touchStarted = false;
    UpdateLayout();
    OnBeginEnter();
}

void Page::FinishExit() { OnFinishExit(); }
void Page::BeginExit() { OnBeginExit(); }

/** Replaces the page on top of the stack. */
void SetPage(Page* page, int layer) {
    Layer& l = g_layers[layer];
    l.pending = page;
    l.pages[l.depth] = page;
    if (l.current) {
        StartExit(l.current);
    } else {
        l.current = l.pending;
        if (l.current)
            StartEnter(l.current);
    }
}

void PushPage(Page* page, int layer, bool immediately) {
    Layer& l = g_layers[layer];
    l.depth++;
    l.pages[l.depth] = page;
    if (immediately == true) {
        if (l.current)
            l.current->FinishExit();
        l.current = page;
        l.pending = page;
        if (page)
            StartEnter(page);
    } else {
        l.pending = page;
        if (l.current) {
            StartExit(l.current);
        } else {
            l.current = page;
            if (page)
                StartEnter(page);
        }
    }
}

/** Goes back to the page below. */
void PopPage(int layer, bool immediately) {
    Layer& l = g_layers[layer];
    if (immediately == true) {
        if (l.depth) {
            if (l.current)
                l.current->FinishExit();
            l.depth--;
            Page* page = l.pages[l.depth];
            l.current = page;
            l.pending = page;
            if (page)
                StartEnter(page);
        } else {
            l.current = 0;
            l.pending = 0;
        }
    } else if (l.depth) {
        l.depth--;
        l.pending = l.pages[l.depth];
        if (l.current) {
            StartExit(l.current);
        } else {
            // ORIGINAL BEHAVIOR: crashes if the page below is null; everywhere else that is checked.
            l.current = l.pending;
            StartEnter(l.current);
        }
    } else {
        l.pending = 0;
        if (l.current) {
            // ORIGINAL BEHAVIOR: unlike everywhere else, `entering` is not cleared.
            l.current->exiting = true;
            l.current->transitionTime = 0;
            l.current->BeginExit();
        }
    }
}

/** The page below the one on top of the stack. */
Page* GetParent(u32 layer) {
    if (g_layers[layer].depth)
        return g_layers[layer].pages[g_layers[layer].depth - 1];
    return 0;
}

int UpdatePage(float deltaTime, u32 layer) {
    Layer& l = g_layers[layer];
    bool touchEnabled = g_bEnableInput;
    if (layer == 0)
        touchEnabled = (g_layers[1].current == 0) && touchEnabled;
    if (l.current && touchEnabled) {
        g_bScreenWasPressed = g_bScreenPressed;
        float width = AppMain::GetLogicalWidth();
        float height = AppMain::GetLogicalHeight();
        g_bScreenPressed = AppMain::TouchTestRect(MakeVec2(0, 0), MakeVec2(width, height), 0, false);
    }
    if (l.pending != l.current) {
        if (l.current->exiting) {
            l.current->transitionTime += deltaTime;
            if (l.current->transitionTime * TRANSITION_SPEED > 1.0f) {
                l.current->exiting = false;
                l.current->FinishExit();
                l.current = l.pending;
                if (l.current) {
                    l.current->entering = true;
                    l.current->transitionTime = 0;
                    l.current->BeginEnter();
                }
            }
        }
        return 0;
    }
    if (!l.current)
        return 0;
    if (l.current->entering) {
        l.current->transitionTime += deltaTime;
        if (l.current->transitionTime * TRANSITION_SPEED >= 1.0f) {
            l.current->entering = false;
            l.current->FinishEnter();
        }
        if (l.current->entering)
            return 0;
    }
    if (l.current->exiting)
        return 0;
    int result = l.current->OnUpdate(deltaTime);
    if (l.current) {
        l.current->UpdateButtons(touchEnabled, layer);
        l.current->time += deltaTime;
        if (!g_bScreenPressed && l.current->pressedWidget)
            l.current->pressedWidget = 0;
    }
    return result;
}

void Page::FinishEnter() { OnFinishEnter(); }

void RenderPage(PrimitiveBuffer* buffer, u32 layer) {
    Layer& l = g_layers[layer];
    if (l.current && l.current->visible) {
        l.current->OnRender(buffer);
        if (l.current)
            l.current->RenderButtons(buffer);
        if (l.current)
            l.current->RenderFramePostMenu2D(buffer);
    }
}

void Widget::AddSliderItem(Widget* item) {
    if (lastItem) {
        if (item->boundsMin.x < boundsMin.x)
            boundsMin.x = item->boundsMin.x;
        if (item->boundsMin.y < boundsMin.y)
            boundsMin.y = item->boundsMin.y;
        if (item->boundsMax.x > boundsMax.x)
            boundsMax.x = item->boundsMax.x;
        if (item->boundsMax.y > boundsMax.y)
            boundsMax.y = item->boundsMax.y;
    } else {
        boundsMin = item->boundsMin;
        boundsMax = item->boundsMax;
    }
    item->slider = this;
    item->SetFlag(WIDGET_IN_SLIDER);
    if (lastItem)
        lastItem->nextItem = item;
    item->previousItem = lastItem ? lastItem : 0;
    lastItem = item;
    if (!selectedItem)
        selectedItem = item;
    UpdateBounds();
}

/** Recomputes the position and size from the anchors, then the area that the widget and its text cover. */
void Widget::UpdateBounds() {
    float width = AppMain::GetLogicalWidth();
    float height = AppMain::GetLogicalHeight();
    float halfWidth = width * 0.5f;
    float halfHeight = height * 0.5f;
    if (anchors & ANCHOR_RIGHT)
        position.x = width - fromRightBottom.x;
    else if (anchors & ANCHOR_CENTRE_X)
        position.x = halfWidth - fromCentre.x;
    else if (anchors & ANCHOR_RELATIVE_X)
        position.x = width * relativePosition.x;
    if (anchors & ANCHOR_BOTTOM)
        position.y = height - fromRightBottom.y;
    else if (anchors & ANCHOR_CENTRE_Y)
        position.y = halfHeight - fromCentre.y;
    else if (anchors & ANCHOR_RELATIVE_Y)
        position.y = height * relativePosition.y;
    if (anchors & ANCHOR_STRETCH_X)
        size.x = width - marginRightBottom.x - position.x;
    else if (anchors & ANCHOR_RELATIVE_WIDTH)
        size.x = width * relativeSize.x;
    if (anchors & ANCHOR_STRETCH_Y)
        size.y = height - marginRightBottom.y - position.y;
    else if (anchors & ANCHOR_RELATIVE_HEIGHT)
        size.y = height * relativeSize.y;

    if (flags & WIDGET_SLIDER) {
        const float EDGE = 48.0f;
        FVec2 centre = GetCentre();
        Widget* item = lastItem;
        FVec2 topLeft = GetPosition();
        FVec2 bottomRight = topLeft + GetSize();
        scrollMin.x = 9999999.0f;
        scrollMin.y = 9999999.0f;
        scrollMax.x = -9999999.0f;
        scrollMax.y = -9999999.0f;
        for (; item; item = item->previousItem) {
            item->UpdateBounds();
            if (item->flags & WIDGET_VISIBLE) {
                if (flags & WIDGET_SCROLL_TO_EDGES) {
                    float left = bottomRight.x - item->boundsMax.x - EDGE;
                    float right = topLeft.x - item->boundsMin.x + EDGE;
                    float top = bottomRight.y - item->boundsMax.y - EDGE;
                    float bottom = topLeft.y - item->boundsMin.y + EDGE;
                    if (left < scrollMin.x)
                        scrollMin.x = left;
                    if (right > scrollMax.x)
                        scrollMax.x = right;
                    if (top < scrollMin.y)
                        scrollMin.y = top;
                    if (bottom > scrollMax.y)
                        scrollMax.y = bottom;
                    if (!item->previousItem) {
                        if (scrollMin.x > scrollMax.x)
                            scrollMax.x = scrollMin.x;
                        if (scrollMin.y > scrollMax.y)
                            scrollMax.y = scrollMin.y;
                    }
                } else if (item->flags & WIDGET_ENABLED) {
                    FVec2 itemCentre = item->GetCentre();
                    float x = centre.x - itemCentre.x;
                    float y = centre.y - itemCentre.y;
                    if (x < scrollMin.x)
                        scrollMin.x = x;
                    if (x > scrollMax.x)
                        scrollMax.x = x;
                    if (y < scrollMin.y)
                        scrollMin.y = y;
                    if (y > scrollMax.y)
                        scrollMax.y = y;
                }
            }
        }
        UpdateSliderClamp();
        return;
    }

    if (!(flags & (WIDGET_BOX | WIDGET_FIXED_SIZE | WIDGET_CLIP))) {
        Hud::Image image = images[0];
        if (!image)
            image = images[1];
        if (image) {
            size = MakeVec2(Hud::GetImageWidth(image), Hud::GetImageHeight(image));
        } else {
            Texture* texture = textures[0];
            if (!texture)
                texture = textures[1];
            if (texture)
                size = MakeVec2(texture->width, texture->height);
        }
    }
    FVec2 offset = GetOffset();
    FVec2 topLeft = position + offset;
    FVec2 bottomRight = position + size + offset;
    float minX = topLeft.x;
    float minY = topLeft.y;
    float maxX = bottomRight.x;
    float maxY = bottomRight.y;
    if ((text || stringId != -1) && textPlacement != TEXT_NONE) {
        const char* string = text;
        if (!string)
            string = GetLoc(stringId, Resource::GetLocale());
        if (flags & WIDGET_DIRTY)
            PrimitiveBuffer::PrintExtent(&textSize, AppMain::GetTrueTypeFont((AppMain::FontStyle)fontStyle),
                                         AppMain::GetTrueTypeFontSize((AppMain::FontStyle)fontStyle), string);
        if ((textAlign & 3) == ALIGN_CENTRE_X) {
            textPosition.x = GetCentre().x - textSize.x * 0.5f;
            textPivot.x = GetCentre().x;
        } else if ((textAlign & 3) == ALIGN_RIGHT) {
            textPosition.x = maxX - textSize.x;
            textPivot.x = maxX;
        } else if ((textAlign & 3) == 0) {
            textPosition.x = minX;
            textPivot.x = minX;
        }
        if (textPlacement == TEXT_CENTRE) {
            textPosition.y = GetCentre().y - textSize.y * 0.5f;
            textPivot.y = GetCentre().y;
        } else if (textPlacement == TEXT_ABOVE) {
            textPosition.y = minY - textSize.y;
            textPivot.y = minY - textSize.y;
        } else {
            textPosition.y = maxY;
            textPivot.y = maxY;
        }
        FVec2 textBottomRight = textPosition + textSize;
        if (textPosition.y < minY)
            minY = textPosition.y;
        if (textPosition.x < minX)
            minX = textPosition.x;
        if (textBottomRight.x > maxX)
            maxX = textBottomRight.x;
        if (textBottomRight.y > maxY)
            maxY = textBottomRight.y;
    }
    boundsMin.x = minX;
    boundsMin.y = minY;
    boundsMax.x = maxX;
    boundsMax.y = maxY;
    flags |= WIDGET_DIRTY;
    flags -= WIDGET_DIRTY;
}

/** Selects the item that is nearest to the middle of the slider. */
void Widget::UpdateSliderSelection() {
    Widget* item = lastItem;
    FVec2 centre = GetCentre();
    Widget* nearest = 0;
    float nearestDistance = 999999.0f;
    for (; item; item = item->previousItem) {
        if (item->flags & WIDGET_ENABLED) {
            FVec2 itemCentre = item->GetCentre() + scroll;
            float x = Abs(itemCentre.x - centre.x);
            float y = Abs(itemCentre.y - centre.y);
            if ((flags & WIDGET_SCROLL_X) && x < nearestDistance) {
                nearestDistance = x;
                nearest = item;
            }
            if ((flags & WIDGET_SCROLL_Y) && y < nearestDistance) {
                nearestDistance = y;
                nearest = item;
            }
        }
    }
    selectedItem = nearest;
}

float Widget::GetOffsetX() {
    switch (align & 3) {
    case ALIGN_CENTRE_X: return size.x * -0.5f;
    case ALIGN_RIGHT: return -size.x;
    default: return 0;
    }
}

float Widget::GetOffsetY() {
    if ((align & 12) == ALIGN_CENTRE_Y)
        return size.y * -0.5f;
    if ((align & 12) == ALIGN_BOTTOM)
        return -size.y;
    return 0;
}

void Widget::UpdateSliderClamp() {
    if (!(flags & WIDGET_CLAMP_SCROLL))
        return;
    if (flags & (WIDGET_SCROLL_X | WIDGET_CLAMP_X)) {
        if (scroll.x < scrollMin.x) {
            scroll.x = scrollMin.x;
            scrollSpeed.x = 0;
        } else if (scroll.x > scrollMax.x) {
            scroll.x = scrollMax.x;
            scrollSpeed.x = 0;
        }
    } else {
        scroll.x = 0;
        scrollSpeed.x = 0;
    }
    if (flags & (WIDGET_SCROLL_Y | WIDGET_CLAMP_Y)) {
        if (scroll.y < scrollMin.y) {
            scroll.y = scrollMin.y;
            scrollSpeed.y = 0;
        } else if (scroll.y > scrollMax.y) {
            scroll.y = scrollMax.y;
            scrollSpeed.y = 0;
        }
    } else {
        scroll.y = 0;
        scrollSpeed.y = 0;
    }
}

/** Remembers where the widget is relative to every edge, for layouts on other screen sizes. */
void Widget::UpdateAnchors() {
    float width = AppMain::GetLogicalWidth();
    float height = AppMain::GetLogicalHeight();
    fromRightBottom.x = width - position.x;
    fromRightBottom.y = height - position.y;
    fromCentre.x = width * 0.5f - position.x;
    fromCentre.y = height * 0.5f - position.y;
    relativePosition.x = position.x / width;
    relativePosition.y = position.y / height;
    marginRightBottom.x = width - (position.x + size.x);
    marginRightBottom.y = height - (position.y + size.y);
    relativeSize.x = size.x / width;
    relativeSize.y = size.y / height;
}

/** Lets the pages rebuild their texts and measures all widgets again. */
void UpdateLayout() {
    for (int i = 0; i < LAYER_COUNT; i++) {
        Page* page = g_layers[i].current;
        if (page) {
            page->InitAllDynamicText();
            page->SetAllDirty();
            page->UpdateBounds();
        }
    }
}

void Page::SetAllDirty() {
    for (Widget* w = widgets; w; w = w->next)
        w->flags |= WIDGET_DIRTY;
}

void Page::UpdateBounds() {
    for (Widget* w = widgets; w; w = w->next)
        w->UpdateBounds();
}

void Page::AttachWidget(Widget* widget) {
    widget->next = widgets;
    widgets = widget;
}

/** Moves a widget to the end of the list, so that it is drawn over all others. */
void Page::MoveToTop(Widget* widget) {
    if (widgets == widget) {
        widgets = widget->next;
        // ORIGINAL BEHAVIOR: the only widget of a page is dropped from it.
        if (!widgets)
            return;
    }
    Widget* last = widgets;
    while (last) {
        if (!last->next)
            break;
        if (last->next == widget)
            last->next = widget->next;
        if (last->next)
            last = last->next;
        else 
            continue;
    }
    widget->next = 0;
    last->next = widget;
}

static inline Widget* NewWidget(u32 flags, u32 transition, const FVec2& position) {
    Widget* w = &g_pWidget[g_currentWidget++];
    w->flags = flags;
    w->transition = transition;
    w->position = position;
    return w;
}

/** ORIGINAL BEHAVIOR (all pictures and buttons): the height is set from the picture's width. */
Widget* Page::AddButton(Hud::Image image, const FVec2& position, const char* text, u32 transition, Hud::Image pressedImage) {
    Widget* w = NewWidget(WIDGET_BUTTON, transition, position);
    w->size = MakeVec2(Hud::GetImageWidth(image), Hud::GetImageWidth(image));
    w->text = text;
    w->stringId = -1;
    w->textScale = 1.0f;
    w->next = 0;
    w->images[0] = image;
    w->images[1] = pressedImage;
    w->textures[0] = 0;
    w->textures[1] = 0;
    w->scale = 1.0f;
    w->fontStyle = 0;
    w->textColour = 0xffffffff;
    w->colour = 0xffffffff;
    if (text)
        w->textPlacement = TEXT_BELOW;
    w->UpdateAnchors();
    w->UpdateBounds();
    w->SetFlag(WIDGET_ENABLED);
    w->SetFlag(WIDGET_VISIBLE);
    AttachWidget(w);
    return w;
}

Widget* Page::AddButton(Hud::Image image, const FVec2& position, int stringId, u32 transition, Hud::Image pressedImage) {
    Widget* w = NewWidget(WIDGET_BUTTON, transition, position);
    w->size = MakeVec2(Hud::GetImageWidth(image), Hud::GetImageWidth(image));
    w->text = 0;
    w->stringId = stringId;
    w->textScale = 1.0f;
    w->next = 0;
    w->images[0] = image;
    w->images[1] = pressedImage;
    w->textures[0] = 0;
    w->textures[1] = 0;
    w->scale = 1.0f;
    w->fontStyle = 0;
    w->textColour = 0xffffffff;
    w->colour = 0xffffffff;
    if (stringId >= 0)
        w->textPlacement = TEXT_BELOW;
    w->UpdateAnchors();
    w->UpdateBounds();
    w->SetFlag(WIDGET_ENABLED);
    w->SetFlag(WIDGET_VISIBLE);
    AttachWidget(w);
    return w;
}

Widget* Page::AddImage(Hud::Image image, const FVec2& position, const char* text, u32 transition) {
    Widget* w = NewWidget(WIDGET_IMAGE, transition, position);
    w->size = MakeVec2(Hud::GetImageWidth(image), Hud::GetImageWidth(image));
    w->text = text;
    w->stringId = -1;
    w->textScale = 1.0f;
    w->next = 0;
    w->images[0] = image;
    w->images[1] = Hud::IMAGE_NONE;
    w->textures[0] = 0;
    w->textures[1] = 0;
    w->scale = 1.0f;
    w->fontStyle = 0;
    w->textColour = 0xffffffff;
    w->colour = 0xffffffff;
    if (text)
        w->textPlacement = TEXT_BELOW;
    w->UpdateAnchors();
    w->UpdateBounds();
    w->SetFlag(WIDGET_ENABLED);
    w->SetFlag(WIDGET_VISIBLE);
    AttachWidget(w);
    return w;
}

Widget* Page::AddImage(Hud::Image image, const FVec2& position, int stringId, u32 transition) {
    Widget* w = NewWidget(WIDGET_IMAGE, transition, position);
    w->size = MakeVec2(Hud::GetImageWidth(image), Hud::GetImageWidth(image));
    w->text = 0;
    w->stringId = stringId;
    w->textScale = 1.0f;
    w->next = 0;
    w->images[0] = image;
    w->images[1] = Hud::IMAGE_NONE;
    w->textures[0] = 0;
    w->textures[1] = 0;
    w->scale = 1.0f;
    w->fontStyle = 0;
    w->textColour = 0xffffffff;
    w->colour = 0xffffffff;
    if (stringId >= 0)
        w->textPlacement = TEXT_BELOW;
    w->UpdateAnchors();
    w->UpdateBounds();
    w->SetFlag(WIDGET_ENABLED);
    w->SetFlag(WIDGET_VISIBLE);
    AttachWidget(w);
    return w;
}

Widget* Page::AddText(const FVec2& position, float scale, const char* text, u32 transition) {
    Widget* w = NewWidget(0, transition, position);
    w->text = text;
    w->stringId = -1;
    w->textScale = scale;
    w->next = 0;
    w->textures[0] = 0;
    w->textures[1] = 0;
    w->images[0] = Hud::IMAGE_NONE;
    w->images[1] = Hud::IMAGE_NONE;
    w->scale = 1.0f;
    if (text)
        w->textPlacement = TEXT_BELOW;
    w->textAlign = 0;
    w->fontStyle = 0;
    w->textColour = 0xffffffff;
    w->colour = 0xffffffff;
    w->UpdateAnchors();
    w->UpdateBounds();
    w->SetFlag(WIDGET_ENABLED);
    w->SetFlag(WIDGET_VISIBLE);
    AttachWidget(w);
    return w;
}

Widget* Page::AddText(const FVec2& position, float scale, int stringId, u32 transition) {
    Widget* w = NewWidget(0, transition, position);
    w->text = 0;
    w->stringId = stringId;
    w->textScale = scale;
    w->next = 0;
    w->textures[0] = 0;
    w->textures[1] = 0;
    w->images[0] = Hud::IMAGE_NONE;
    w->images[1] = Hud::IMAGE_NONE;
    w->scale = 1.0f;
    if (stringId >= 0)
        w->textPlacement = TEXT_BELOW;
    w->textAlign = 0;
    w->fontStyle = 0;
    w->textColour = 0xffffffff;
    w->colour = 0xffffffff;
    w->UpdateAnchors();
    w->UpdateBounds();
    w->SetFlag(WIDGET_ENABLED);
    w->SetFlag(WIDGET_VISIBLE);
    AttachWidget(w);
    return w;
}

Widget* Page::AddBox(const FVec2& position, const FVec2& size, const char* text, u32 transition) {
    Widget* w = NewWidget(WIDGET_BOX, transition, position);
    w->size = size;
    w->text = text;
    w->stringId = -1;
    w->textScale = 1.0f;
    w->next = 0;
    w->textures[0] = 0;
    w->textures[1] = 0;
    w->images[0] = Hud::IMAGE_NONE;
    w->images[1] = Hud::IMAGE_NONE;
    w->scale = 1.0f;
    w->align = 0;
    if (text)
        w->textPlacement = TEXT_BELOW;
    w->fontStyle = 0;
    w->textColour = 0xffffffff;
    w->colour = 0xffffffff;
    // ORIGINAL BEHAVIOR: borderImage is not set yet; the pages set both again.
    w->borderSize = Hud::GetImageWidth(w->borderImage) * 0.25f;
    w->UpdateAnchors();
    w->UpdateBounds();
    w->SetFlag(WIDGET_ENABLED);
    w->SetFlag(WIDGET_VISIBLE);
    AttachWidget(w);
    return w;
}

void Widget::ScrollToTop() {
    if (flags & WIDGET_SLIDER)
        scroll.y = scrollMax.y;
}

void Widget::ScrollToBottom() {
    if (flags & WIDGET_SLIDER)
        scroll.y = scrollMin.y;
}

Widget* Page::AddSlider(const FVec2& topLeft, const FVec2& bottomRight) {
    Widget* w = &g_pWidget[g_currentWidget++];
    w->flags = WIDGET_SLIDER | WIDGET_SCROLL_X | WIDGET_CLAMP_SCROLL | WIDGET_NO_SNAP | WIDGET_SCROLL_TO_EDGES;
    w->position = topLeft;
    w->size = bottomRight - topLeft;
    w->text = 0;
    w->textScale = 0;
    w->fontStyle = 0;
    w->textColour = 0xffffffff;
    w->next = 0;
    w->textures[0] = 0;
    w->textures[1] = 0;
    w->images[0] = Hud::IMAGE_NONE;
    w->images[1] = Hud::IMAGE_NONE;
    w->scale = 1.0f;
    w->pageOffset = MakeVec2(-1.0f, -1.0f);
    w->itemFarScale = 0.9f;
    w->itemNearDistance = w->size.x * 0.25f;
    w->itemFarDistance = w->size.x * 0.5f;
    w->align = 0;
    w->colour = 0xffffffff;
    w->UpdateAnchors();
    w->UpdateBounds();
    w->SetFlag(WIDGET_ENABLED);
    w->SetFlag(WIDGET_VISIBLE);
    AttachWidget(w);
    return w;
}

/** Moves a slider with pages to the nearest page once it is let go. */
void Page::UpdateSwiperX(Widget* slider, bool touching) {
    FVec2 scroll = slider->GetScroll();
    int count = slider->pageCountX;
    float width = slider->pageSize.x;
    float offset = slider->pageOffset.x;
    if (!touching)
        slider->scrollSpeed.x = 0;
    if (count >= 2) {
        float position = (scroll.x - offset) / width;
        float current = slider->pageX;
        float threshold = slider->pageThreshold.x;
        float part = position - (int)position;
        float page = floorf(position);
        if (position >= current) {
            if (part > threshold)
                page = ceilf(position);
        } else {
            if (part > 1.0f - threshold)
                page = ceilf(position);
        }
        float target = offset + width * page;
        if (count > (int)page)
            slider->nextPageX = page;
        if (target < offset)
            target = offset;
        if (!touching) {
            float step = (scroll.x - target) * slider->pageSpring;
            if (Abs(step) < 1.0f) {
                if (count > (int)page)
                    slider->pageX = page;
                scroll.x = target;
            } else {
                scroll.x -= step;
            }
            slider->SetScroll(scroll);
        }
    }
}

void Page::UpdateSwiperY(Widget* slider, bool touching) {
    FVec2 scroll = slider->GetScroll();
    int count = slider->pageCountY;
    if (count >= 2) {
        float offset = slider->scrollMin.y;
        float height = (slider->scrollMax.y - offset) / (count - 1);
        float position = (scroll.y - offset) / height;
        float current = slider->pageY;
        float threshold = slider->pageThreshold.y;
        float part = position - (int)position;
        float page = floorf(position);
        if (position >= current) {
            if (part > threshold)
                page = ceilf(position);
        } else {
            if (part > 1.0f - threshold)
                page = ceilf(position);
        }
        if (count > (int)page)
            slider->nextPageY = page;
        if (!touching) {
            float target = height * page + slider->scrollMin.y;
            float step = (scroll.y - target) * slider->pageSpring;
            if (Abs(step) < 1.0f) {
                if (count > (int)page)
                    slider->pageY = page;
                scroll.y = target;
            } else {
                scroll.y -= step;
            }
            slider->SetScroll(scroll);
        }
    }
}

}
