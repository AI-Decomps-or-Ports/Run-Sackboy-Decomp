#pragma once
#include <pthread.h>

#include "types.h"

/** Loads files on a background thread. */
namespace AsyncFile {
enum Priority { PRIORITY_0, PRIORITY_1, PRIORITY_2 };

struct QueueItem {
    u32 size;            /* 0x0: size once unpacked; 0 when the slot is free */
    UNKNOWN(0x4, 0x8);
    char* data;          /* 0x8 */
    bool pending;        /* 0xc */
    bool reading;        /* 0xd */
    bool ready;          /* 0xe */
    bool cancelled;      /* 0xf */
    char path[0x100];    /* 0x10 */
};

extern QueueItem g_queue[256];
extern pthread_mutex_t g_mutex;
extern pthread_t g_threadId;
extern int g_pendingCount, g_pendingCountMax;
extern volatile bool g_bInitialised, g_bShutdownPending, g_bShutdownComplete;

void* ThreadMain(void* argument);
}
