#include "AsyncFile.h"

#include <sched.h>
#include <string.h>
#include <unistd.h>

#include "CopyText.h"
#include "Pak.h"

namespace Resource { Pak::Archive* FindArchiveForFile(const char* path); }

namespace AsyncFile {
int g_pendingCurrent = -1;
u32 g_preCachedFileCount;
PreCachedFile g_preCachedFile[32];
QueueItem g_queue[256];
volatile int g_pendingCount, g_pendingCountMax;
volatile int g_currentQueuePos, g_nextQueuePos;
pthread_mutex_t g_mutex;
pthread_t g_threadId;
volatile bool g_bInitialised, g_bShutdownPending, g_bShutdownComplete;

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

/** Keeps a file in memory, still packed. */
bool CacheFile(const char* path) {
    if (g_preCachedFileCount < 32) {
        Pak::Archive* archive = Resource::FindArchiveForFile(path);
        if (archive) {
            PreCachedFile& file = g_preCachedFile[g_preCachedFileCount];
            file.hash = Pak::StringCrc32((const u8*)path);
            file.data = archive->LoadRaw(path, &file.packedSize);
            file.size = file.packedSize;
            int index = archive->FindHash(file.hash);
            if (index != -1)
                file.size = archive->entries[index].size;
            if (file.data) {
                g_preCachedFileCount++;
                return true;
            }
        }
    }
    return false;
}

char* LoadFromCache(const char* path, u32* outPackedSize, u32* outSize) {
    u32 hash = Pak::StringCrc32((const u8*)path);
    for (u32 i = 0; i < g_preCachedFileCount; i++) {
        if (g_preCachedFile[i].hash == hash) {
            if (outPackedSize)
                *outPackedSize = g_preCachedFile[i].packedSize;
            if (outSize)
                *outSize = g_preCachedFile[i].size;
            return g_preCachedFile[i].data;
        }
    }
    return 0;
}

static inline void DeleteData(char* data) {
    if (data != 0 && data != (char*)-1)
        delete[] data;
}

static inline void Clear(int slot) {
    LockQueue();
    DeleteData(g_queue[slot].data);
    memset(&g_queue[slot], 0, sizeof(QueueItem));
    UnlockQueue();
}

/** Loads one request after the other until Shutdown is called. */
void* ThreadMain(void* argument) {
    while (!g_bShutdownPending) {
        int pendingCount = 0;
        for (int i = 0; i < 256; i++) {
            bool pending = g_queue[i].pending;
            if (g_queue[i].cancelled)
                Clear(i);
            pendingCount += pending;
        }
        g_pendingCount = pendingCount;
        if (g_pendingCount > g_pendingCountMax)
            g_pendingCountMax = g_pendingCount;

        LockQueue();
        if (!g_queue[g_currentQueuePos].pending && g_currentQueuePos != g_nextQueuePos)
            g_currentQueuePos = (g_currentQueuePos + 1) & 0xff;
        UnlockQueue();
        if (g_pendingCount <= 0) {
            ThreadSleep(8);
            continue;
        }
        LockQueue();
        int current = g_currentQueuePos;
        int next = g_nextQueuePos;
        UnlockQueue();
        if (current == next) {
            ThreadSleep(8);
            continue;
        }

        QueueItem& item = g_queue[current];
        if (item.cancelled) {
            Clear(current);
            continue;
        }
        if (!item.pending || !item.size)
            continue;
        g_pendingCurrent = current;
        if (item.data == (char*)-1) {
            u32 packedSize = 0;
            u32 size = 0;
            char* cached = LoadFromCache(item.path, &packedSize, &size);
            if (cached) {
                if (packedSize < size) {
                    item.data = Pak::Inflate(cached, packedSize, size, false);
                } else {
                    item.data = new char[packedSize];
                    memcpy(item.data, cached, packedSize);
                }
                item.pending = false;
                item.ready = true;
            } else {
                Pak::Archive* archive = Resource::FindArchiveForFile(item.path);
                Pak::File* file = new Pak::File(archive, item.path, true, true);
                int index = archive->FindHash(Pak::StringCrc32((const u8*)item.path));
                if (index != -1) {
                    size = archive->entries[index].size;
                    packedSize = archive->entries[index].packedSize;
                }
                if (file->IsValid()) {
                    item.data = new char[packedSize];
                    memset(item.data, 0, packedSize);
                    item.position = 0;
                    item.pending = false;
                    item.reading = true;
                    u32 left = packedSize;
                    while (left && !item.cancelled) {
                        u32 count = file->Read(item.data + item.position, left < 0x10000 ? left : 0x10000);
                        item.position += count;
                        left -= count;
                    }
                    item.reading = false;
                    if (item.cancelled) {
                        LockQueue();
                        char* data = item.data;
                        memset(&item, 0, sizeof(QueueItem));
                        DeleteData(data);
                        UnlockQueue();
                    } else {
                        if (packedSize < size) {
                            char* data = Pak::Inflate(item.data, packedSize, size, false);
                            delete[] item.data;
                            item.data = data;
                        }
                        item.ready = true;
                    }
                }
                delete file;
            }
            ThreadSleep(8);
        }
        g_pendingCurrent = -1;
    }
    return 0;
}

/** ORIGINAL BEHAVIOR: crashes if no archive has the file. */
u32 FileSize(const char* path) { return Resource::FindArchiveForFile(path)->GetFileSize(path); }

/** Asks for a file. Returns the slot for the other functions.
 *  ORIGINAL BEHAVIOR: when the queue is full the slot is -1, and the request is written in front of the queue. */
int Request(const char* path, Priority priority) {
    LockQueue();
    int slot = g_currentQueuePos;
    if (priority == PRIORITY_2) {
        int free = g_currentQueuePos;
        free = free < 1 ? free + 255 : free - 1;
        while (free != g_nextQueuePos && g_queue[free].size)
            free = free < 1 ? free + 255 : free - 1;
        if (!g_queue[free].size) {
            slot = free;
            g_currentQueuePos = free;
        } else {
            slot = -1;
        }
    } else {
        int end = slot;
        slot = g_nextQueuePos;
        while (slot != end && g_queue[slot].size)
            slot = (u32)(slot + 1) > 255 ? slot - 255 : slot + 1;
        if (g_queue[slot].size)
            slot = -1;
    }

    u32 size = FileSize(path);
    QueueItem& item = g_queue[slot];
    CopyText(item.path, path);
    item.size = size;
    item.data = (char*)-1;
    item.cancelled = false;
    item.reading = false;
    item.ready = false;
    item.pending = true;
    if (priority == PRIORITY_2) {
        u32 packedSize, unpackedSize;
        char* cached = LoadFromCache(path, &packedSize, &unpackedSize);
        if (cached) {
            if (packedSize < unpackedSize) {
                item.data = Pak::Inflate(cached, packedSize, unpackedSize, false);
            } else {
                item.data = new char[packedSize];
                memcpy(item.data, cached, packedSize);
            }
            item.ready = true;
            item.pending = false;
        }
    } else {
        g_nextQueuePos = (g_nextQueuePos + 1) & 0xff;
    }
    UnlockQueue();
    return slot;
}

/** Name of the file that is being loaded, for the screen that shows it. */
const char* GetPendingCurrentFile(u32* outSize) {
    static char path[256];
    LockQueue();
    if (g_pendingCurrent != -1) {
        CopyText(path, g_queue[g_pendingCurrent].path);
        if (outSize)
            *outSize = g_queue[g_pendingCurrent].size;
        UnlockQueue();
        return path;
    }
    UnlockQueue();
    return "<no file>";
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
