#include "AsyncFile.h"

#include <sched.h>
#include <string.h>
#include <unistd.h>

namespace AsyncFile {
int pthread_sleep(int turns) {
    for (; turns; turns--)
        sched_yield();
    return 0;
}

void ThreadSleep(int milliseconds) { usleep(milliseconds * 1000); }

bool LockQueue() {
    pthread_mutex_lock(&g_mutex);
    return true;
}

void UnlockQueue() { pthread_mutex_unlock(&g_mutex); }

void Init() {
    pthread_create(&g_threadId, 0, ThreadMain, 0);
    sched_param parameters;
    parameters.sched_priority = 1;
    pthread_setschedparam(g_threadId, SCHED_FIFO, &parameters);
    pthread_mutex_init(&g_mutex, 0);
}

/** Stops the thread and waits for it. */
void Shutdown() {
    if (!g_bInitialised || g_bShutdownPending)
        return;
    while (!g_bShutdownComplete)
        g_bShutdownPending = true;
    pthread_mutex_destroy(&g_mutex);
    g_bShutdownPending = false;
    g_bInitialised = false;
}

/** Marks a request as cancelled. False if there is none in that slot. */
bool Cancel(int slot) {
    if (!g_queue[slot].size)
        return false;
    g_queue[slot].cancelled = true;
    return true;
}

/** Frees a finished request and its data. */
bool Release(int slot) {
    if (!g_queue[slot].size || !g_queue[slot].ready)
        return false;
    LockQueue();
    char* data = g_queue[slot].data;
    memset(&g_queue[slot], 0, sizeof(QueueItem));
    if (data != 0 && data != (char*)-1)
        delete[] data;
    UnlockQueue();
    return true;
}

int GetPendingCount() { return g_pendingCount; }

/** ORIGINAL BEHAVIOR: the same as GetPendingCount. */
int GetPendingCurrent() { return g_pendingCount; }
int GetPendingCountMax() { return g_pendingCountMax; }
bool IsPending(int slot) { return g_queue[slot].pending; }
bool IsReading(int slot) { return g_queue[slot].reading; }
bool IsReady(int slot) { return g_queue[slot].ready; }
u32 GetSize(int slot) { return g_queue[slot].size; }
char* GetData(int slot) { return g_queue[slot].data; }
const char* GetPath(int slot) { return g_queue[slot].path; }
}
