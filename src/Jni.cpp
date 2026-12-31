#include "Jni.h"

#include <jni.h>
#include <semaphore.h>
#include <string.h>

namespace AppMain {
extern const char *kProductDoubleBubbleString, *kProductStickerChance, *kProductFreeBost, *kProductAutoShield;
extern const char* kProductCostumeSantaClaus;
void ExplicitAwardPurchase(const char* product);
void RestoreProduct(const char* product);
void EnterBackgroundState();
void PauseAudio();
bool PressBack();
bool OwnsDoubleBubble();
bool OwnsFreeBoosts();
bool OwnsMoreGoodies();
bool OwnsAutoShield();
bool OwnsSantaCostume();
}
namespace Resource {
void SetSaveDir(const char* path);
void SetSaveID(const char* id);
void SetUniqueDeviceID(const char* id);
}

enum JniCommand {
    JNI_PLAY_MUSIC,
    JNI_STOP_MUSIC,
    JNI_PAUSE_MUSIC,
    JNI_RESUME_MUSIC,
    JNI_RESTART_MUSIC,
    JNI_SET_MUSIC_VOLUME,
    JNI_IAP_PURCHASE_AVAILABLE,
    JNI_IAP_GET_PRODUCT_COUNT,
    JNI_SIGN_IN,            /* flag: in or out */
    JNI_OPEN_LEADERBOARDS,
    JNI_OPEN_ACHIEVEMENTS,
    JNI_RANKING_0,          /* number; the two rankings are not named */
    JNI_RANKING_1,
    JNI_POST_ACHIEVEMENT,
    JNI_UPLOAD_STATE,
    JNI_EXPIRED,
    JNI_HARI_KARI           /* closes the game */
};

struct QueuedCommand {
    JniCommand command;     /* 0x0 */
    union {                 /* 0x8 */
        struct {
            bool loop;
            float volume;
            char path[16];
        } music;
        struct {
            void* data;
            int size;
        } state;
        u64 number;
        int value;
        bool flag;
    };
};

bool bInitialised;
jmethodID ID_PlayMusic, ID_StopMusic, ID_PauseMusic, ID_ResumeMusic, ID_RestartMusic, ID_SetMusicVolume;
jmethodID ID_IAPPurchaseAvailable, ID_IAPPGetProductCount, ID_Signin, ID_PlayServices, ID_UploadState, ID_Ranking;
jmethodID ID_PostAchievement, ID_HariKari, ID_Expired;
QueuedCommand commandQueue[16];
int commandIndex;
sem_t commandMutex;
bool bWaitingForExpansion;
bool bGrassed;              // Jni::OK asks Java to end the game when this is set, probably for a copy that wasn't bought
bool bSignedIn;
u32 stateLength;
void* stateData;
sem_t stateMutex;
bool achievementsSet;
u64 achievementsState;

static jclass jniClass;     // has no name in the library

void Jni::Initialise() {
    if (bInitialised)
        return;
    sem_init(&commandMutex, 0, 1);
    sem_init(&stateMutex, 0, 1);
    bInitialised = true;
}

extern "C" {
JNIEXPORT void JNICALL Java_com_playstation_runsackboyrun_JNI_NativeExplicitAwardPurchase(JNIEnv* env, jobject,
                                                                                         jstring product) {
    const char* text = env->GetStringUTFChars(product, 0);
    AppMain::ExplicitAwardPurchase(text);
    env->ReleaseStringUTFChars(product, text);
}

JNIEXPORT void JNICALL Java_com_playstation_runsackboyrun_JNI_JNIEnterBackgroundState(JNIEnv*, jobject) {
    AppMain::EnterBackgroundState();
    AppMain::PauseAudio();
}

/** ORIGINAL BEHAVIOR: the second path is fetched but not used; the save id is the first path as well. */
JNIEXPORT void JNICALL Java_com_playstation_runsackboyrun_JNI_SetFilesDir(JNIEnv* env, jobject, jstring directory,
                                                                         jstring second) {
    const char* directoryText = env->GetStringUTFChars(directory, 0);
    const char* secondText = env->GetStringUTFChars(second, 0);
    Resource::SetSaveDir(directoryText);
    Resource::SetSaveID(directoryText);
    env->ReleaseStringUTFChars(directory, directoryText);
    env->ReleaseStringUTFChars(second, secondText);
}

JNIEXPORT void JNICALL Java_com_playstation_runsackboyrun_JNI_SetUniqueDeviceID(JNIEnv* env, jobject, jstring id) {
    const char* text = env->GetStringUTFChars(id, 0);
    Resource::SetUniqueDeviceID(text);
    env->ReleaseStringUTFChars(id, text);
}

JNIEXPORT void JNICALL Java_com_playstation_runsackboyrun_JNI_RestoreDoubleBubble(JNIEnv*, jobject) {
    AppMain::RestoreProduct(AppMain::kProductDoubleBubbleString);
}

JNIEXPORT void JNICALL Java_com_playstation_runsackboyrun_JNI_RestoreMoreGoodies(JNIEnv*, jobject) {
    AppMain::RestoreProduct(AppMain::kProductStickerChance);
}

JNIEXPORT void JNICALL Java_com_playstation_runsackboyrun_JNI_RestoreFreeBoost(JNIEnv*, jobject) {
    AppMain::RestoreProduct(AppMain::kProductFreeBost);
}

JNIEXPORT void JNICALL Java_com_playstation_runsackboyrun_JNI_RestoreAutoShield(JNIEnv*, jobject) {
    AppMain::RestoreProduct(AppMain::kProductAutoShield);
}

JNIEXPORT void JNICALL Java_com_playstation_runsackboyrun_JNI_RestoreSantaCostume(JNIEnv*, jobject) {
    AppMain::RestoreProduct(AppMain::kProductCostumeSantaClaus);
}

JNIEXPORT bool JNICALL Java_com_playstation_runsackboyrun_JNI_OwnsDoubleBubble(JNIEnv*, jobject) {
    return AppMain::OwnsDoubleBubble();
}

JNIEXPORT bool JNICALL Java_com_playstation_runsackboyrun_JNI_OwnsFreeBoosts(JNIEnv*, jobject) {
    return AppMain::OwnsFreeBoosts();
}

JNIEXPORT bool JNICALL Java_com_playstation_runsackboyrun_JNI_OwnsMoreGoodies(JNIEnv*, jobject) {
    return AppMain::OwnsMoreGoodies();
}

JNIEXPORT bool JNICALL Java_com_playstation_runsackboyrun_JNI_OwnsAutoShield(JNIEnv*, jobject) {
    return AppMain::OwnsAutoShield();
}

JNIEXPORT bool JNICALL Java_com_playstation_runsackboyrun_JNI_OwnsSantaCostume(JNIEnv*, jobject) {
    return AppMain::OwnsSantaCostume();
}

JNIEXPORT bool JNICALL Java_com_playstation_runsackboyrun_JNI_Back(JNIEnv*, jobject) { return AppMain::PressBack(); }

/** Carries out the queued commands on the Java thread that calls it. */
JNIEXPORT void JNICALL Java_com_playstation_runsackboyrun_JNI_Poll(JNIEnv* env, jobject self) {
    if (!bInitialised || !commandIndex)
        return;
    if (!jniClass)
        jniClass = env->FindClass("com/playstation/runsackboyrun/JNI");
    if (!ID_PlayMusic)
        ID_PlayMusic = env->GetMethodID(jniClass, "PlayMusic", "(Ljava/lang/String;FZ)V");
    if (!ID_StopMusic)
        ID_StopMusic = env->GetMethodID(jniClass, "StopMusic", "()V");
    if (!ID_PauseMusic)
        ID_PauseMusic = env->GetMethodID(jniClass, "PauseMusic", "()V");
    if (!ID_ResumeMusic)
        ID_ResumeMusic = env->GetMethodID(jniClass, "ResumeMusic", "()V");
    if (!ID_RestartMusic)
        ID_RestartMusic = env->GetMethodID(jniClass, "RestartMusic", "()V");
    if (!ID_SetMusicVolume)
        ID_SetMusicVolume = env->GetMethodID(jniClass, "SetMusicVolume", "(F)V");
    if (!ID_HariKari)
        ID_HariKari = env->GetMethodID(jniClass, "HariKari", "()V");
    if (!ID_Signin)
        ID_Signin = env->GetMethodID(jniClass, "Signin", "(Z)V");
    if (!ID_PlayServices)
        ID_PlayServices = env->GetMethodID(jniClass, "PlayServices", "(I)V");
    if (!ID_Ranking)
        ID_Ranking = env->GetMethodID(jniClass, "Ranking", "(IJ)V");
    if (!ID_PostAchievement)
        ID_PostAchievement = env->GetMethodID(jniClass, "PostAchievement", "(I)V");
    if (!ID_UploadState)
        ID_UploadState = env->GetMethodID(jniClass, "UploadState", "([B)V");
    if (!ID_Expired)
        ID_Expired = env->GetMethodID(jniClass, "Expired", "()V");
    if (!ID_IAPPurchaseAvailable)
        ID_IAPPurchaseAvailable = env->GetMethodID(jniClass, "iap_PurchaseAvailable", "()Z");
    if (!ID_IAPPGetProductCount)
        ID_IAPPGetProductCount = env->GetMethodID(jniClass, "iap_GetProductCount", "()I");

    if (sem_trywait(&commandMutex) != 0)
        return;
    for (int i = 0; i < commandIndex; i++) {
        switch (commandQueue[i].command) {
            case JNI_PLAY_MUSIC:
                env->CallVoidMethod(self, ID_PlayMusic, env->NewStringUTF(commandQueue[i].music.path),
                                    commandQueue[i].music.volume, commandQueue[i].music.loop);
                break;
            case JNI_STOP_MUSIC:
                env->CallVoidMethod(self, ID_StopMusic);
                break;
            case JNI_PAUSE_MUSIC:
                env->CallVoidMethod(self, ID_PauseMusic);
                break;
            case JNI_RESUME_MUSIC:
                env->CallVoidMethod(self, ID_ResumeMusic);
                break;
            case JNI_RESTART_MUSIC:
                env->CallVoidMethod(self, ID_RestartMusic);
                break;
            case JNI_SET_MUSIC_VOLUME:
                env->CallVoidMethod(self, ID_SetMusicVolume, commandQueue[i].music.volume);
                break;
            case JNI_IAP_PURCHASE_AVAILABLE:
                env->CallBooleanMethod(self, ID_IAPPurchaseAvailable);
                break;
            case JNI_IAP_GET_PRODUCT_COUNT:
                env->CallIntMethod(self, ID_IAPPGetProductCount);
                break;
            case JNI_SIGN_IN:
                env->CallVoidMethod(self, ID_Signin, commandQueue[i].flag);
                break;
            case JNI_OPEN_LEADERBOARDS:
                env->CallVoidMethod(self, ID_PlayServices, 0);
                break;
            case JNI_OPEN_ACHIEVEMENTS:
                env->CallVoidMethod(self, ID_PlayServices, 1);
                break;
            case JNI_RANKING_0:
                env->CallVoidMethod(self, ID_Ranking, 0, commandQueue[i].number);
                break;
            case JNI_RANKING_1:
                env->CallVoidMethod(self, ID_Ranking, 1, commandQueue[i].number);
                break;
            case JNI_POST_ACHIEVEMENT:
                env->CallVoidMethod(self, ID_PostAchievement, commandQueue[i].value);
                break;
            case JNI_UPLOAD_STATE: {
                jbyteArray bytes = env->NewByteArray(commandQueue[i].state.size);
                env->SetByteArrayRegion(bytes, 0, commandQueue[i].state.size, (jbyte*)commandQueue[i].state.data);
                delete[] (char*)commandQueue[i].state.data;
                env->CallVoidMethod(self, ID_UploadState, bytes);
                break;
            }
            case JNI_HARI_KARI:
                env->CallVoidMethod(self, ID_HariKari);
                break;
            case JNI_EXPIRED:
                env->CallVoidMethod(self, ID_Expired);
                break;
        }
    }
    commandIndex = 0;
    sem_post(&commandMutex);
}
}

/** Locks the queue and returns its next place. ORIGINAL BEHAVIOR: when it is full, the last command is replaced. */
QueuedCommand* GetSlot() {
    Jni::Initialise();
    sem_wait(&commandMutex);
    if (commandIndex == 16)
        commandIndex = 15;
    return &commandQueue[commandIndex++];
}

/** Unlocks the queue. */
void Free() { sem_post(&commandMutex); }

void QueueCommand(JniCommand command) {
    QueuedCommand* slot = GetSlot();
    slot->command = command;
    Free();
}

void QueueCommand_Music(JniCommand command, bool loop, float volume, const char* path) {
    QueuedCommand* slot = GetSlot();
    slot->command = command;
    if (path)
        strncpy(slot->music.path, path, 15);
    slot->music.volume = volume;
    slot->music.loop = loop;
    Free();
}

void QueueCommand_Music(JniCommand command, float volume) {
    QueuedCommand* slot = GetSlot();
    slot->command = command;
    slot->music.volume = volume;
    Free();
}

void QueueCommand_State(JniCommand command, const void* data, int size) {
    QueuedCommand* slot = GetSlot();
    slot->command = command;
    slot->state.data = (void*)data;
    slot->state.size = size;
    Free();
}

void QueueCommand(JniCommand command, u64 number) {
    QueuedCommand* slot = GetSlot();
    slot->command = command;
    slot->number = number;
    Free();
}

void QueueCommand(JniCommand command, int value) {
    QueuedCommand* slot = GetSlot();
    slot->command = command;
    slot->value = value;
    Free();
}

void QueueCommand(JniCommand command, bool flag) {
    QueuedCommand* slot = GetSlot();
    slot->command = command;
    slot->flag = flag;
    Free();
}

/** ORIGINAL BEHAVIOR: only the first 15 characters of the path are kept. */
bool Jni::PlayMusic(const char* path, float volume, bool loop) {
    if (!path || !*path)
        return false;
    QueueCommand_Music(JNI_PLAY_MUSIC, loop, volume, path);
    return true;
}

void Jni::StopMusic() { QueueCommand_Music(JNI_STOP_MUSIC, false, 0, 0); }
void Jni::PauseMusic() { QueueCommand_Music(JNI_PAUSE_MUSIC, false, 0, 0); }
void Jni::ResumeMusic() { QueueCommand_Music(JNI_RESUME_MUSIC, false, 0, 0); }
void Jni::RestartMusic() { QueueCommand_Music(JNI_RESTART_MUSIC, false, 0, 0); }
void Jni::SetVolume(float volume) { QueueCommand_Music(JNI_SET_MUSIC_VOLUME, volume); }
bool Jni::WaitingForExpansion() { return bWaitingForExpansion; }
void Jni::HariKari() { QueueCommand(JNI_HARI_KARI); }

void Jni::SignIn() {
    if (!bSignedIn)
        QueueCommand(JNI_SIGN_IN, true);
}

void Jni::SignOut() {
    bSignedIn = false;
    QueueCommand(JNI_SIGN_IN, false);
}

bool Jni::SignedIn() { return bSignedIn; }
void Jni::OpenLeaderboards() { QueueCommand(JNI_OPEN_LEADERBOARDS); }
void Jni::OpenAchievements() { QueueCommand(JNI_OPEN_ACHIEVEMENTS); }
void Jni::PostAchievement(int achievement) { QueueCommand(JNI_POST_ACHIEVEMENT, achievement); }

void Jni::UploadState(void* data, u32 size) {
    char* copy = new char[size];
    memcpy(copy, data, size);
    QueueCommand_State(JNI_UPLOAD_STATE, copy, size);
}

bool Jni::HaveNewState() { return stateLength != 0; }

void* Jni::GetNewState(u32& outSize) {
    sem_wait(&stateMutex);
    outSize = stateLength;
    void* data = stateData;
    stateLength = 0;
    sem_post(&stateMutex);
    return data;
}

bool Jni::HaveAchievements() { return achievementsSet; }
u64 Jni::GetAchievementFlags() { return achievementsState; }

/** False if the game may not go on; it has then asked Java to end it. */
bool Jni::OK() {
    if (!bGrassed)
        return true;
    QueueCommand(JNI_EXPIRED);
    return false;
}
