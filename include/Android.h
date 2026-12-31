#pragma once
#include <android/sensor.h>
#include <jni.h>

#include "types.h"
#include "android_native_app_glue.h"

/** The Java side: the class com.playstation.runsackboyrun.JNI and the NativeActivity. */
extern JNIEnv* gEnv;
extern android_app* gState;
extern AAssetManager* gAssetManager;
extern jclass jc_JNI;

AAssetManager* GetAssetManager();
bool HandleJNIException();
void engine_InitJavaClasses();
const char* engine_getExternalStorageDirectory();
const char* engine_getPackageName();
int engine_RenderTextWidth(const char* text, const char* font, float size);
void engine_RenderText(const char* text, const char* font, float size, int width, int height, int unknown5);
bool engine_PlayMusic(const char* path, bool loop);
void engine_StopMusic();
void engine_PauseMusic();
void engine_ResumeMusic();
void engine_RestartMusic();
void engine_SetMusicVolume(float volume);
bool droid_CheckAndroid43();
void droid_VoucherRedeem(const char* url, const char* certificate, u32 certificateSize);
void facebook_Logout();
void facebook_Share(int type, const char* text1, const char* text2, const char* text3, const char* text4,
                    const char* text5);
void facebook_Brag(const char* message, const char* text2, const char* text3);
void facebook_SetProfilePictureDataNotReady();
void SetupLocalAndroidNotification(int type, int argument2, int value1, bool argument4, const char* format, int value2,
                                   const char* title);
