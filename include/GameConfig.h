#pragma once
#include "RemoteConfig.h"
#include "types.h"

class SerialiseObject;
class Texture;

/** Which settings of the web server a value belongs to, as the key in RemoteConfig. */
enum GameConfigKey {
    CONFIG_KEY_GAME = 1,
    CONFIG_KEY_COMMERCE = 7,
    CONFIG_KEY_SEASON = 0x15
};

/** Downloads settings, and the adverts for the loading screen, from the game's web server. */
namespace GameConfig {
void Init();
RemoteConfig* Get();
bool Request();
bool RequestAdvert();
bool RequestAdvertCatalog();
void CheckAdvertLocale();
bool ProcessSerialiseObject(SerialiseObject* object, u32 key);
}
