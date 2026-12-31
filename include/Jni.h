#pragma once
#include "types.h"

typedef unsigned long long u64;

/** What the game asks Java to do. Java fetches the requests with JNI_Poll.
 *  ORIGINAL BEHAVIOR: nothing in this game calls these functions; they look like they come from an earlier game. The calls
 *  in AndroidMain.cpp are the ones that are used. */
namespace Jni {
void Initialise();
bool PlayMusic(const char* path, float volume, bool loop);
void StopMusic();
void PauseMusic();
void ResumeMusic();
void RestartMusic();
void SetVolume(float volume);
bool WaitingForExpansion();
void HariKari();
void SignIn();
void SignOut();
bool SignedIn();
void OpenLeaderboards();
void OpenAchievements();
void PostAchievement(int achievement);
void UploadState(void* data, u32 size);
bool HaveNewState();
void* GetNewState(u32& outSize);
bool HaveAchievements();
u64 GetAchievementFlags();
bool OK();
}
