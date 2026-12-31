#pragma once
#include <pthread.h>

#include "types.h"

/** Loads files on a background thread. */
namespace AsyncFile {
enum Priority {
    PRIORITY_0,          /* not on the thread: callers load the file at once */
    PRIORITY_1,
    PRIORITY_2           /* before all others, and at once if the file is cached */
};

struct QueueItem {
    u32 size;            /* 0x0: size once unpacked; 0 when the slot is free */
    u32 position;        /* 0x4: bytes read so far */
    char* data;          /* 0x8: -1 until it is loaded */
    bool pending;        /* 0xc */
    bool reading;        /* 0xd */
    bool ready;          /* 0xe */
    bool cancelled;      /* 0xf */
    char path[0x100];    /* 0x10 */
};

extern QueueItem g_queue[256];
extern pthread_mutex_t g_mutex;
extern pthread_t g_threadId;
extern volatile int g_pendingCount, g_pendingCountMax;
extern volatile int g_currentQueuePos;  /* the next one that the thread loads */
extern volatile int g_nextQueuePos;     /* where the next request goes */
extern int g_pendingCurrent;            /* the one that is being loaded, or -1 */

/** A packed file that stays in memory. */
struct PreCachedFile {
    u32 hash;
    char* data;
    u32 packedSize;
    u32 size;
};
extern PreCachedFile g_preCachedFile[32];
extern u32 g_preCachedFileCount;

extern volatile bool g_bInitialised, g_bShutdownPending, g_bShutdownComplete;

void* ThreadMain(void* argument);
char* LoadFromCache(const char* path, u32* outPackedSize, u32* outSize);
u32 FileSize(const char* path);
int Request(const char* path, Priority priority);
bool Cancel(int slot);
bool Release(int slot);
bool IsReady(int slot);
u32 GetSize(int slot);
char* GetData(int slot);
const char* GetPath(int slot);
}
