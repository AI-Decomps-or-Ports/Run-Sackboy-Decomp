#include "GameCamera.h"

#include "Engine.h"

void GameCamera::Update() {
    currentFocus = focus;
    currentPosition = position;
    AppMain::SetCameraFocus(currentFocus);
    AppMain::SetCameraPos(currentPosition);
    AppMain::SetCameraFov(fovY);
}
