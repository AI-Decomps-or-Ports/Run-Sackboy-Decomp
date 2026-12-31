#include "Menu.h"
#include "FreeTypeFont.h"
#include <math.h>
#include <string.h>

const char* GetLoc(int stringId, int locale);

namespace AppMain {
FreeTypeFont* GetTrueTypeFont(FontStyle style);
int GetTrueTypeFontSize(FontStyle style);
bool HasBackBeenPressed();
float GetResolutionScalarRecip();
FVec2 TouchGetDragDelta(bool physical);
}

namespace Menu {
Layer g_layers[LAYER_COUNT];
Layer g_savedLayers[LAYER_COUNT];
bool g_bHaveSavedLayers;
Widget g_pWidget[MAX_WIDGETS];
int g_currentWidget;
bool g_bScreenPressed, g_bScreenWasPressed;
bool g_bEnableInput = true;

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
        g_bScreenPressed = AppMain::TouchTestRect(FVec2(0, 0), FVec2(width, height), 0, false);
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
            size = FVec2(Hud::GetImageWidth(image), Hud::GetImageHeight(image));
        } else {
            Texture* texture = textures[0];
            if (!texture)
                texture = textures[1];
            if (texture)
                size = FVec2(texture->width, texture->height);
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

/** Lets the widgets react to fingers and to the device's back button. */
void Page::UpdateButtons(bool touchEnabled, int layer) {
    const u32 BACK = WIDGET_BACK_BUTTON | WIDGET_VISIBLE | WIDGET_ENABLED;
    const float SCROLL_LIMIT = 40.0f;
    const float SCROLL_START = 2.0f;
    bool released = false;
    for (Widget* w = widgets; w; w = w->next) {
        if (touchEnabled == true && (w->flags & BACK) == BACK && AppMain::HasBackBeenPressed() == true) {
            OnRelease(w);
            AudioFX::Play((AudioFX::ID)w->sound, 1.0f, 1.0f, false, false);
            return;
        }
        if (w->flags & (WIDGET_BUTTON | WIDGET_TOUCH_BOX)) {
            if ((w->flags & (WIDGET_VISIBLE | WIDGET_ENABLED)) == (WIDGET_VISIBLE | WIDGET_ENABLED)) {
                if (w->flags & WIDGET_IN_SLIDER) {
                    Widget* slider = w->slider;
                    if (slider->flags & (WIDGET_VISIBLE | WIDGET_ENABLED)) {
                        if (!scrolling && !(w->flags & WIDGET_TOUCH_BOX)) {
                            if (touchEnabled == true &&
                                AppMain::TouchTestRect(w->boundsMin + slider->scroll, w->boundsMax - w->boundsMin, 0, false) == true) {
                                OnPress(w);
                                slider->touchedItem = w;
                                slider->pressedItem = w;
                            } else if (slider->pressedItem == w && !g_bScreenPressed) {
                                /* Only the item in the middle can be chosen. */
                                float distance = Abs(w->GetCentre().x + slider->scroll.x - slider->GetCentre().x);
                                if (distance < 48.0f && !scrolling) {
                                    OnRelease(w);
                                    AudioFX::Play((AudioFX::ID)w->sound, 1.0f, 1.0f, false, false);
                                }
                                slider->pressedItem = 0;
                            }
                        }
                        if ((w->flags & WIDGET_TOUCH_BOX) && !scrolling) {
                            if (touchEnabled == true && AppMain::TouchTestRect(slider->position, slider->size, 0, false) == true &&
                                AppMain::TouchTestRect(w->boundsMin + slider->scroll, w->boundsMax - w->boundsMin, 0, false) == true) {
                                if (pressedWidget == slider) {
                                    pressedWidget = 0;
                                    slider->touchedItem = 0;
                                    slider->pressedItem = 0;
                                }
                                if (!pressedWidget && !g_bScreenWasPressed) {
                                    pressedWidget = w;
                                    OnPress(w);
                                }
                            } else if (pressedWidget == w && !g_bScreenPressed && !scrolling) {
                                pressedWidget = 0;
                                OnRelease(w);
                                AudioFX::Play((AudioFX::ID)w->sound, 1.0f, 1.0f, false, false);
                            }
                        }
                    }
                } else if (touchEnabled == true && AppMain::TouchTestRect(w->boundsMin, w->boundsMax - w->boundsMin, 0, false) == true) {
                    if (!pressedWidget && !g_bScreenWasPressed) {
                        pressedWidget = w;
                        OnPress(w);
                        AudioFX::Play((AudioFX::ID)1, 0.75f, 0.4f, false, false);
                    }
                } else if (pressedWidget == w) {
                    if (!g_bScreenPressed) {
                        pressedWidget = 0;
                        OnRelease(w);
                        AudioFX::Play((AudioFX::ID)w->sound, 1.0f, 1.0f, false, false);
                    } else if (!AppMain::TouchTestRect(w->boundsMin, w->boundsMax - w->boundsMin, 0, false)) {
                        AudioFX::Play((AudioFX::ID)1, 0.65f, 0.3f, false, false);
                        pressedWidget = 0;
                    }
                }
            }
        } else if (w->flags & WIDGET_SLIDER) {
            int touching = 0;            /* 0 or 1 */
            if ((w->flags & (WIDGET_VISIBLE | WIDGET_ENABLED)) == (WIDGET_VISIBLE | WIDGET_ENABLED)) {
                if (touchEnabled == true)
                    touching = AppMain::TouchTestRect(w->position, w->size, 0, false);
                if (scrolling)
                    touching = touchEnabled ? g_bScreenPressed : false;
                if (!g_bScreenWasPressed)
                    touchStarted = true;
                if (touching && touchStarted) {
                    FVec2 delta = AppMain::TouchGetDragDelta(false);
                    if (!scrolling) {
                        canScrollX = true;
                        canScrollY = true;
                    }
                    float limit = AppMain::GetResolutionScalarRecip() * SCROLL_LIMIT;
                    float start = AppMain::GetResolutionScalarRecip() * SCROLL_START;
                    float x = Abs(delta.x);
                    float y = Abs(delta.y);
                    /* The first direction locks the other one. */
                    if ((w->flags & WIDGET_SCROLL_X) && canScrollX) {
                        if (delta.x > limit)
                            delta.x = limit;
                        if (delta.x < -limit)
                            delta.x = -limit;
                        if (scrolling) {
                            w->scroll.x += delta.x;
                            w->scrollSpeed.x = delta.x;
                        } else if (x > start && x >= y) {
                            scrolling = true;
                            w->touchedItem = 0;
                            w->pressedItem = 0;
                            canScrollY = false;
                        }
                    }
                    if ((w->flags & WIDGET_SCROLL_Y) && canScrollY) {
                        if (delta.y > limit)
                            delta.y = limit;
                        if (delta.y < -limit)
                            delta.y = -limit;
                        if (scrolling) {
                            w->scroll.y += delta.y;
                            w->scrollSpeed.y = delta.y;
                        } else if (y > start) {
                            scrolling = true;
                            w->touchedItem = 0;
                            w->pressedItem = 0;
                            canScrollX = false;
                        }
                    }
                } else {
                    if (pressedWidget == w)
                        pressedWidget = 0;
                    touchStarted = false;
                    released = true;
                }
            }
            if (!touching) {
                /* It glides on, and then comes to rest on an item. */
                if (scrolling && pressedWidget && pressedWidget->slider == w)
                    pressedWidget = 0;
                if (w->scrollSpeed.x * w->scrollSpeed.x + w->scrollSpeed.y * w->scrollSpeed.y > 25.0f) {
                    w->scroll = w->scroll + w->scrollSpeed;
                    w->scrollSpeed = w->scrollSpeed * 0.95f;
                } else {
                    w->scrollSpeed = FVec2(0, 0);
                    if (w->flags & WIDGET_ENABLED) {
                        if (w->touchedItem)
                            w->selectedItem = w->touchedItem;
                        else
                            w->UpdateSliderSelection();
                    }
                    if (!(w->flags & WIDGET_NO_SNAP) && w->selectedItem) {
                        FVec2 scroll = w->GetScroll();
                        if (w->flags & WIDGET_SCROLL_X)
                            scroll.x += (w->selectedItem->GetCentre().x + scroll.x - w->GetCentre().x) * -0.1f;
                        if (w->flags & WIDGET_SCROLL_Y)
                            scroll.y += (w->selectedItem->GetCentre().y + scroll.y - w->GetCentre().y) * -0.1f;
                        w->SetScroll(scroll);
                    }
                }
                released = true;
            }
            if (w->flags & WIDGET_SWIPER_X)
                UpdateSwiperX(w, touching);
            if (w->flags & WIDGET_SWIPER_Y)
                UpdateSwiperY(w, touching);
        }
        w->UpdateSliderClamp();
        /* Pressing something may have opened another page. */
        if (g_layers[layer].current != this)
            return;
    }
    if (released)
        scrolling = false;
}

/** Draws the widgets with their texts, on their way in and out too. */
void Page::RenderButtons(PrimitiveBuffer* buffer) {
    const float RADIANS = 3.14159f / 180.0f;
    float away = 0;
    if (entering)
        away = 1.0f - transitionTime * TRANSITION_SPEED;
    if (exiting) {
        away = transitionTime * TRANSITION_SPEED * 1.2f;
        if (away > 1.0f)
            return;
    }
    buffer->SetBlendMode(PrimitiveBuffer::BLEND_ALPHA);
    if (away < 0)
        away = 0;
    if (away > 1.0f)
        away = 1.0f;
    float width = AppMain::GetLogicalWidth();
    float height = AppMain::GetLogicalHeight();
    for (Widget* w = widgets; w; w = w->next) {
        float part = (away + w->transitionDelay) * w->transitionSpeed;
        if (part < 0)
            part = 0;
        if (part > 1.0f)
            part = 1.0f;
        float shown = 1.0f - part;
        /* Boxes grow first, what is in them follows. */
        float boxShown = shown * 2.0f;
        float contentShown = shown * 2.0f - 1.0f;
        if (boxShown > 1.0f)
            boxShown = 1.0f;
        if (contentShown < 0)
            contentShown = 0;
        if (!(w->flags & WIDGET_VISIBLE))
            continue;

        float scale = w->scale;
        FVec2 topLeft = w->position + w->GetOffset();
        FVec2 pivot = w->textPivot;
        Widget* slider = 0;
        int clipped = 0;             /* 1 inside a slider */
        if (w->flags & WIDGET_CLIP) {
            float halfWidth = scale * 0.5f * w->size.x;
            float halfHeight = scale * 0.5f * w->size.y;
            float right = w->position.x + halfWidth;
            float left = w->position.x - halfWidth;
            float bottom = w->position.y + halfHeight;
            float top = w->position.y - halfHeight;
            if (w->flags & WIDGET_IN_SLIDER) {
                slider = w->slider;
                right += slider->scroll.x;
                left += slider->scroll.x;
                bottom += slider->scroll.y;
                top += slider->scroll.y;
                float sliderRight = slider->position.x + slider->size.x;
                float sliderBottom = slider->position.y + slider->size.y;
                if (right > sliderRight)
                    right = sliderRight;
                if (left < slider->position.x)
                    left = slider->position.x;
                if (left > right)
                    left = right;
                if (right < left)
                    right = left;
                if (bottom > sliderBottom)
                    bottom = sliderBottom;
                if (top < slider->position.y)
                    top = slider->position.y;
                if (top > bottom)
                    top = bottom;
                if (bottom < top)
                    bottom = top;
            }
            buffer->SetClip(FVec2(left, top), FVec2(right, bottom));
        } else if (w->flags & WIDGET_IN_SLIDER) {
            slider = w->slider;
            buffer->SetClip(slider->position, slider->position + slider->size);
        }
        if (slider) {
            clipped = 1;
            FVec2 scroll = slider->GetScroll();
            pivot = pivot + scroll;
            topLeft = topLeft + scroll;
            /* Items get smaller away from the middle. */
            FVec2 centre = w->GetCentre() + scroll;
            FVec2 sliderCentre = slider->GetCentre();
            float distance = Abs(centre.x - sliderCentre.x);
            float distanceY = Abs(centre.y - sliderCentre.y);
            if (distanceY > distance)
                distance = distanceY;
            float far = (distance - slider->itemNearDistance) / (slider->itemFarDistance - slider->itemNearDistance);
            if (far > 0) {
                if (far >= 1.0f)
                    scale *= slider->itemFarScale;
                else
                    scale *= (1.0f - far) + far * slider->itemFarScale;
            }
        }

        bool wholeScreen = (w->transition & TRANSITION_WHOLE_SCREEN) != 0;
        float fromTop = w->boundsMax.y;
        float fromLeft = w->boundsMax.x;
        float fromBottom = height - w->boundsMin.y;
        float fromRight = width - w->boundsMin.x;
        if (wholeScreen) {
            fromTop = height;
            fromLeft = width;
            fromBottom = height;
            fromRight = width;
        }
        u32 alpha = 255;
        u32 textColour = w->textColour;
        FVec2 boxScale(scale, scale);
        FVec2 contentScale(scale, scale);
        if (w->transition & TRANSITION_FROM_LEFT) {
            float move = shown * fromLeft - fromLeft;
            pivot.x += move;
            topLeft.x += move;
        }
        if (w->transition & TRANSITION_FROM_RIGHT) {
            float move = fromRight - shown * fromRight;
            pivot.x += move;
            topLeft.x += move;
        }
        if (w->transition & TRANSITION_FROM_TOP) {
            float move = shown * fromTop - fromTop;
            pivot.y += move;
            topLeft.y += move;
        }
        if (w->transition & TRANSITION_FROM_BOTTOM) {
            float move = fromBottom - shown * fromBottom;
            pivot.y += move;
            topLeft.y += move;
        }
        if (w->transition & TRANSITION_FADE)
            alpha = (u32)(shown * 255.0f);
        if (w->transition & TRANSITION_GROW) {
            boxScale.x = boxShown * scale;
            boxScale.y = boxShown * scale;
            contentScale.x = contentShown * scale;
            contentScale.y = contentShown * scale;
        }
        if (w->transition & TRANSITION_GROW_X) {
            boxScale.x = boxShown * scale;
            contentScale.x = contentShown * scale;
        }
        if (w->transition & TRANSITION_GROW_Y) {
            boxScale.y = boxShown * scale;
            contentScale.y = contentShown * scale;
        }
        if (alpha > 255)
            alpha = 255;
        u32 colour = ((((w->colour >> 24) * alpha) >> 8) << 24) | (w->colour & 0xffffff);

        if (w->flags & (WIDGET_BUTTON | WIDGET_IMAGE)) {
            int state = pressedWidget == w ? 1 : 0;
            if (w->flags & WIDGET_ADDITIVE)
                buffer->SetBlendMode(PrimitiveBuffer::BLEND_GLINT);
            Texture* texture = w->textures[state];
            u32 fixedSize = w->flags & WIDGET_FIXED_SIZE;
            if (texture) {
                if (fixedSize) {
                    float drawWidth = contentScale.x * w->size.x;
                    float drawHeight = contentScale.y * w->size.y;
                    if (!(w->flags & WIDGET_CLIP) && (clipped ^ 1))
                        Hud::AddStretchSprite(texture, buffer, topLeft.x, topLeft.y, drawWidth, drawHeight, colour, 0);
                    else
                        Hud::AddStretchSpriteClip(texture, buffer, topLeft.x, topLeft.y, drawWidth, drawHeight, colour);
                } else {
                    bool whole = !(w->flags & WIDGET_CLIP) & !clipped;
                    if (w->rotation != 0) {
                        float angle = w->rotation * RADIANS;
                        if (whole)
                            Hud::AddRotatedSprite(texture, buffer, topLeft.x, topLeft.y, contentScale.x, angle, colour, 0);
                        else
                            Hud::AddRotatedSpriteClip(texture, buffer, topLeft.x, topLeft.y, contentScale.x, angle, colour, 0);
                    } else {
                        if (whole)
                            Hud::AddScaledSprite(texture, buffer, topLeft.x, topLeft.y, contentScale.x, contentScale.y, false, colour);
                        else
                            Hud::AddScaledSpriteClip(texture, buffer, topLeft.x, topLeft.y, contentScale.x, contentScale.y, colour);
                    }
                }
            } else {
                Hud::Image image = w->images[state];
                if (fixedSize) {
                    float drawWidth = contentScale.x * w->size.x;
                    float drawHeight = contentScale.y * w->size.y;
                    if (!(w->flags & WIDGET_CLIP) && (clipped ^ 1))
                        Hud::AddStretchSprite(image, buffer, topLeft.x, topLeft.y, drawWidth, drawHeight, colour, 0);
                    else
                        Hud::AddStretchSpriteClip(image, buffer, topLeft.x, topLeft.y, drawWidth, drawHeight, colour);
                } else {
                    bool whole = !(w->flags & WIDGET_CLIP) & !clipped;
                    if (w->rotation != 0) {
                        float angle = w->rotation * RADIANS;
                        if (whole)
                            Hud::AddRotatedSprite(image, buffer, topLeft.x, topLeft.y, contentScale.x, angle, colour, 0);
                        else
                            Hud::AddRotatedSpriteClip(image, buffer, topLeft.x, topLeft.y, contentScale.x, angle, colour, 0);
                    } else {
                        if (whole)
                            Hud::AddScaledSprite(image, buffer, topLeft.x, topLeft.y, contentScale.x, contentScale.y, false, colour);
                        else
                            Hud::AddScaledSpriteClip(image, buffer, topLeft.x, topLeft.y, contentScale.x, contentScale.y, colour);
                    }
                }
            }
        }
        if (w->flags & WIDGET_BOX) {
            if (w->flags & WIDGET_ADDITIVE)
                buffer->SetBlendMode(PrimitiveBuffer::BLEND_GLINT);
            float border = w->borderSize;
            float boxWidth = boxScale.x * w->size.x;
            float boxHeight = boxScale.y * w->size.y;
            if (boxWidth < border)
                boxWidth = border;
            if (boxHeight < border)
                boxHeight = border;
            float x = topLeft.x + w->size.x * 0.5f - boxWidth * 0.5f;
            float y = topLeft.y + w->size.y * 0.5f - boxHeight * 0.5f;
            if (clipped == 1)
                Hud::AddBorderSpriteClip(w->borderImage, buffer, x, y, boxWidth, boxHeight, border, colour);
            else
                Hud::AddBorderSprite(w->borderImage, buffer, x, y, boxWidth, boxHeight, border, colour);
        }
        if (w->flags & WIDGET_PIE_CHART)
            Hud::AddScaledPieChart(w->images[0], buffer, topLeft.x + w->size.x * 0.5f, topLeft.y + w->size.y * 0.5f, scale, scale, w->rotation,
                                   1.0f, true, w->colour);
        if (w->flags & WIDGET_ADDITIVE)
            buffer->SetBlendMode(PrimitiveBuffer::BLEND_ALPHA);

        if (w->textPlacement == TEXT_NONE)
            continue;
        textColour = ((((textColour >> 24) * alpha) >> 8) << 24) | (textColour & 0xffffff);
        const char* string;
        if (w->stringId >= 0)
            string = GetLoc(w->stringId, Resource::GetLocale());
        else
            string = w->text;
        if (!string)
            continue;
        FVec2 textSize(w->textSize.x * w->textScale * contentScale.x, w->textSize.y * w->textScale * contentScale.y);
        /* ORIGINAL BEHAVIOR: a text that was not measured yet is drawn with the size 0 this time. */
        if (w->textSize.x == 0 || w->textSize.y == 0) {
            w->flags |= WIDGET_DIRTY;
            w->UpdateBounds();
        }
        pivot = pivot + w->textOffset;
        FVec2 corner = pivot;
        if (w->textAlign & ALIGN_RIGHT)
            corner.x -= textSize.x;
        if (w->textAlign & ALIGN_BOTTOM)
            corner.y -= textSize.y;
        if (w->textAlign & ALIGN_CENTRE_X)
            corner.x -= textSize.x * 0.5f;
        if (w->textAlign & ALIGN_CENTRE_Y)
            corner.y -= textSize.y * 0.5f;
        if (clipped || (w->flags & WIDGET_CLIP)) {
            if (corner.y + textSize.y < buffer->clipMin.y || corner.x + textSize.x < buffer->clipMin.x || corner.y > buffer->clipMax.y ||
                corner.x > buffer->clipMax.x)
                continue;
        }
        FreeTypeFont* font = AppMain::GetTrueTypeFont((AppMain::FontStyle)w->fontStyle);
        int fontSize = AppMain::GetTrueTypeFontSize((AppMain::FontStyle)w->fontStyle);
        FreeTypeFont::Metrics metrics;
        Texture* texture = font->RenderWithCache(string, fontSize, metrics, (FreeTypeFont::Justify)(w->textAlign & 3));
        if (!texture)
            continue;
        buffer->SetBlendMode(PrimitiveBuffer::BLEND_ALPHA);
        buffer->SetTexture(texture);
        corner.y += metrics.offsetY;
        if (w->rotation != 0) {
            float angle = w->rotation * RADIANS;
            FVec2 toCorner = Rotate(corner - pivot, angle);
            FVec2 right = Rotate(FVec2(textSize.x, 0), angle);
            FVec2 down = Rotate(FVec2(0, textSize.y), angle);
            FVec2 across = right + down;
            if (clipped || (w->flags & WIDGET_CLIP))
                buffer->AddQuadClip(pivot + toCorner, pivot + toCorner + right, pivot + toCorner + across, pivot + toCorner + down,
                                    FVec2(0, 1.0f), FVec2(1.0f, 1.0f), FVec2(1.0f, 0), FVec2(0, 0), textColour);
            else
                buffer->AddQuad(pivot + toCorner, pivot + toCorner + right, pivot + toCorner + across, pivot + toCorner + down,
                                FVec2(0, 1.0f), FVec2(1.0f, 1.0f), FVec2(1.0f, 0), FVec2(0, 0), textColour, textColour,
                                textColour, textColour);
        } else {
            FVec2 end = corner + textSize;
            if (clipped || (w->flags & WIDGET_CLIP))
                buffer->AddQuadClipFast(corner, end, FVec2(0, 1.0f), FVec2(1.0f, 0), textColour, textColour, textColour, textColour);
            else
                buffer->AddQuad(corner, FVec2(end.x, corner.y), end, FVec2(corner.x, end.y), FVec2(0, 1.0f), FVec2(1.0f, 1.0f),
                                FVec2(1.0f, 0), FVec2(0, 0), textColour, textColour, textColour, textColour);
        }
    }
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
    w->size = FVec2(Hud::GetImageWidth(image), Hud::GetImageWidth(image));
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
    w->size = FVec2(Hud::GetImageWidth(image), Hud::GetImageWidth(image));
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
    w->size = FVec2(Hud::GetImageWidth(image), Hud::GetImageWidth(image));
    w->text = text;
    w->stringId = -1;
    w->textScale = 1.0f;
    w->next = 0;
    w->images[0] = image;
    w->images[1] = IMAGE_NONE;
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
    w->size = FVec2(Hud::GetImageWidth(image), Hud::GetImageWidth(image));
    w->text = 0;
    w->stringId = stringId;
    w->textScale = 1.0f;
    w->next = 0;
    w->images[0] = image;
    w->images[1] = IMAGE_NONE;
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
    w->images[0] = IMAGE_NONE;
    w->images[1] = IMAGE_NONE;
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
    w->images[0] = IMAGE_NONE;
    w->images[1] = IMAGE_NONE;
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
    w->images[0] = IMAGE_NONE;
    w->images[1] = IMAGE_NONE;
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
    w->images[0] = IMAGE_NONE;
    w->images[1] = IMAGE_NONE;
    w->scale = 1.0f;
    w->pageOffset = FVec2(-1.0f, -1.0f);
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
