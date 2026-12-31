#pragma once
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <zlib.h>

#include "types.h"

/* The original defines all of this inside the class, in a header. EMIT makes the compiler keep a copy of each function, so that it
 * can be compared with the original one; it has no other effect. */
#define EMIT __attribute__((used))

extern "C" {
void* Obb_OpenFile(const char* path);
void Obb_CloseFile(void* file);
u32 Obb_Read(void* file, void* buffer, u32 size, u32 count);
int Obb_Seek(void* file, int offset, int origin);
int Obb_Tell(void* file);
}

/** The game's archive files (the two OBBs). docs/FORMATS.md describes the layout. */
struct Pak {
class File;
class Archive;

/** State of the Mersenne Twister (MT19937) that makes the scrambling mask. */
struct MersenneState {
    u32 seed;
    u32 mt[624];
    int index;

    void Seed(u32 value) {
        seed = value;
        mt[0] = value;
        for (index = 1; index < 624; index++)
            mt[index] = 0x6c078965 * (mt[index - 1] ^ (mt[index - 1] >> 30)) + index;
    }
};

static EMIT u32 GetRand(MersenneState& state) {
    static const u32 mag01[2] = {0, 0x9908b0df};
    u32 y;
    if (state.index >= 624) {
        int k;
        for (k = 0; k < 624 - 397; k++) {
            y = (state.mt[k] & 0x80000000) | (state.mt[k + 1] & 0x7fffffff);
            state.mt[k] = state.mt[k + 397] ^ (y >> 1) ^ mag01[y & 1];
        }
        for (; k < 623; k++) {
            y = (state.mt[k] & 0x80000000) | (state.mt[k + 1] & 0x7fffffff);
            state.mt[k] = state.mt[k + (397 - 624)] ^ (y >> 1) ^ mag01[y & 1];
        }
        y = (state.mt[623] & 0x80000000) | (state.mt[0] & 0x7fffffff);
        state.mt[623] = state.mt[396] ^ (y >> 1) ^ mag01[y & 1];
        state.index = 0;
    }
    y = state.mt[state.index++];
    y ^= y >> 11;
    y ^= (y << 7) & 0x9d2c5680;
    y ^= (y << 15) & 0xefc60000;
    y ^= y >> 18;
    return y;
}

/** Hash of a file name: lower case, with '/' for '\'.
 *  ORIGINAL BEHAVIOR: the table is built with signed shifts, so this is not the standard CRC-32. */
static EMIT u32 StringCrc32(const u8* text) {
    static int table[256];
    if (table[1] == 0) {
        for (int i = 0; i < 256; i++) {
            int value = i;
            for (int bit = 0; bit < 8; bit++)
                value = (value >> 1) ^ (-(value & 1) & 0xedb88320);
            table[i] = value;
        }
    }
    u32 crc = 0xffffffff;
    while (*text) {
        int c = tolower(*text++);
        if (c == '\\')
            c = '/';
        crc = (crc >> 8) ^ table[(crc ^ c) & 0xff];
    }
    return ~crc;
}

static EMIT void* pak_zcalloc(void* opaque, u32 items, u32 size) { return malloc(items * size); }
static EMIT void pak_zcfree(void* opaque, void* address) { free(address); }

/** Unpacks zlib data into a new buffer, with room for a terminating zero if asked. Null if it is damaged. */
static EMIT char* Inflate(char* packed, u32 packedSize, u32 size, bool terminate) {
    z_stream* stream = new z_stream;
    char* data = new char[terminate ? size + 1 : size];
    memset(stream, 0, sizeof(z_stream));
    stream->zalloc = pak_zcalloc;
    stream->zfree = pak_zcfree;
    stream->opaque = 0;
    /* inflateInit with the version of the zlib that the original was built with. */
    if (inflateInit_(stream, "1.2.8", sizeof(z_stream)) != Z_OK) {
        delete[] data;
        delete stream;
        return 0;
    }
    stream->next_in = (Bytef*)packed;
    stream->avail_in = packedSize;
    stream->next_out = (Bytef*)data;
    stream->avail_out = size;
    /* The original has these lines once for each error. */
    switch (inflate(stream, Z_NO_FLUSH)) {
        case Z_NEED_DICT:
            delete[] data;
            delete stream;
            return 0;
        case Z_DATA_ERROR:
            delete[] data;
            delete stream;
            return 0;
        case Z_MEM_ERROR:
            delete[] data;
            delete stream;
            return 0;
        case Z_STREAM_ERROR:
            delete[] data;
            delete stream;
            return 0;
    }
    inflateEnd(stream);
    delete stream;
    if (terminate)
        data[size] = 0;
    return data;
}

/** A file inside an archive, a file of its own, or data in memory. */
class File {
public:
    union {              /* 0x4 */
        void* handle;    /* a file of its own */
        Archive* archive;  /* inArchive: the archive it is in */
        char* data;      /* inMemory: the data itself */
    };
    void* ownHandle;     /* 0x8: the archive opened a second time for this file only */
    bool unknownC;       /* 0xc */
    bool inArchive;      /* 0xd */
    bool inMemory;       /* 0xe */
    bool ownsMemory;     /* 0xf */
    u32 position;        /* 0x10 */
    u32 start;           /* 0x14: where the file begins in the archive */
    u32 end;             /* 0x18: where it ends; the size for the other kinds */

    File(const char* path, bool binary) : ownHandle(0), inArchive(false), inMemory(false), ownsMemory(false) {
        unknownC = Open(path, binary);
        start = 0;
    }
    File(Archive* source, const char* path, bool separate, bool raw)
        : ownHandle(0) {
        inArchive = true;
        ownsMemory = false;
        inMemory = false;
        handle = 0;
        unknownC = Open(source, path, separate, raw);
    }
    File() : handle(0), ownHandle(0), unknownC(false), inArchive(false), inMemory(false), ownsMemory(false),
             position(0), start(0), end(0) {}
    /** Reads from memory, which stays the caller's. */
    File(char* memory, u32 size) {
        ownHandle = 0;
        ownsMemory = false;
        inMemory = true;
        inArchive = false;
        data = memory;
        unknownC = true;
        position = 0;
        start = 0;
        end = size;
    }
    virtual ~File() { Close(); }
    virtual EMIT bool IsValid() { return handle != 0; }

    virtual EMIT bool Close() {
        if (ownsMemory) {
            delete[] data;
            ownsMemory = false;
            data = 0;
        }
        if (inMemory)
            return true;
        if (ownHandle) {
            Obb_CloseFile(ownHandle);
            ownHandle = 0;
        }
        if (!handle)
            return false;
        if (!inArchive)
            Obb_CloseFile(handle);
        handle = 0;
        return true;
    }

    virtual EMIT u32 Read(void* buffer, u32 size);
    virtual EMIT u32 Tell() {
        if (!handle)
            return 0;
        if (inArchive | inMemory)
            return position;
        return Obb_Tell(handle);
    }

    virtual EMIT bool Eof() {
        if (!handle)
            return false;
        return start + position >= end;
    }

    virtual EMIT int Seek(u32 offset, bool fromEnd);
    virtual EMIT bool Open(const char* path, bool binary);
    virtual EMIT bool Open(Archive* archive, const char* path, bool ownHandle, bool raw);
};

/** The little that Load and LoadRaw need of a file. Its name is not known: it left no functions of its own. */
struct RawFile {
    void* handle;
    u32 size;
    u32 position;

    RawFile(const char* path) : handle(Obb_OpenFile(path)), size(0), position(0) {
        if (handle) {
            Obb_Seek(handle, 0, SEEK_END);
            size = Obb_Tell(handle);
            Obb_Seek(handle, 0, SEEK_SET);
        }
    }

    ~RawFile() {
        if (handle)
            Obb_CloseFile(handle);
    }

    void Seek(u32 offset) {
        if (handle) {
            Obb_Seek(handle, offset, SEEK_SET);
            position = offset;
        }
    }

    void Read(void* buffer, u32 count) {
        if (handle) {
            Obb_Seek(handle, position, SEEK_SET);
            Obb_Read(handle, buffer, 1, count);
        }
    }
};

/** One file in an archive. */
struct Entry {
    u32 hash;            /* StringCrc32 of its name; the name itself is not stored */
    int next;            /* next entry in the same bucket, or -1. Not used by the game. */
    u32 size;
    u32 packedSize;      /* smaller than size if the file is compressed */
    u32 offset;
};

class Archive {
public:
    u32 magic;           /* 'PAK1', or 'PAK0' for the older layout without compression */
    u32 count;
    u32 dataStart;
    int buckets[256];    /* first entry whose hash ends in this byte, or -1. Not used by the game. */
    Entry* entries;      /* 0x40c */
    File* file;          /* 0x410 */
    char path[0x400];    /* 0x414 */
    u8* mask;            /* 0x814: every byte is xored with mask[its offset % maskSize] */
    u32 maskSize;        /* 0x818 */

    EMIT Archive(File* source, u32 seed, u32 size);
    ~Archive() {
        delete[] entries;
        delete[] mask;
    }

    void MakeMask(u32 seed, u32 size) {
        maskSize = size;
        u8* out = new u8[size];
        mask = out;
        MersenneState state;
        state.Seed(seed);
        while (size--)
            *out++ = (u8)GetRand(state);
    }

    int Find(const char* name) const {
        u32 hash = StringCrc32((const u8*)name);
        for (u32 i = 0; i < count; i++)
            if (entries[i].hash == hash)
                return i;
        return -1;
    }

    int FindHash(u32 hash) const {
        for (u32 i = 0; i < count; i++)
            if (entries[i].hash == hash)
                return i;
        return -1;
    }

    /** Size of a file once unpacked, or 0. */
    u32 GetFileSize(const char* name) const {
        int index = FindHash(StringCrc32((const u8*)name));
        return index != -1 ? entries[index].size : 0;
    }

    void Unscramble(u8* data, u32 size, u32 offset) const {
        const u8* key = mask;
        if (key) {
            u32 keySize = maskSize;
            while (size--)
                *data++ ^= key[offset++ % keySize];
        }
    }

    EMIT char* Load(const char* name, u32* outSize) const;
    EMIT char* LoadRaw(const char* name, u32* outSize) const;
    EMIT u32 Read(File* from, void* buffer, u32 size);
};
};

inline bool Pak::File::Open(const char* path, bool binary) {
    position = 0;
    start = 0;
    handle = 0;
    if (!path)
        return false;
    handle = Obb_OpenFile(path);
    if (handle) {
        Obb_Seek(handle, 0, SEEK_END);
        end = Obb_Tell(handle);
        Obb_Seek(handle, 0, SEEK_SET);
    }
    return handle != 0;
}

inline bool Pak::File::Open(Archive* source, const char* path, bool separate, bool raw) {
    archive = 0;
    int index = source->Find(path);
    if (index == -1)
        return false;
    archive = source;
    position = 0;
    start = source->entries[index].offset;
    end = start + source->entries[index].size;
    ownHandle = 0;
    if (source->entries[index].size > source->entries[index].packedSize && !raw) {
        inArchive = false;
        inMemory = true;
        ownsMemory = true;
        start = 0;
        end = source->entries[index].size;
        data = source->Load(path, 0);
        return true;
    }
    if (separate)
        ownHandle = Obb_OpenFile(source->path);
    return true;
}

inline u32 Pak::File::Read(void* buffer, u32 size) {
    if (!handle)
        return 0;
    if (inArchive)
        return archive->Read(this, buffer, size);
    if (inMemory) {
        if (size > end - position)
            size = end - position;
        if (!size)
            return 0;
        memcpy(buffer, data + position, size);
        position += size;
        return size;
    }
    void* source = ownHandle ? ownHandle : handle;
    Obb_Seek(source, position + start, SEEK_SET);
    u32 count = Obb_Read(source, buffer, 1, size);
    position += count;
    return count;
}

inline int Pak::File::Seek(u32 offset, bool fromEnd) {
    if (!handle)
        return 0;
    if (inArchive) {
        if (fromEnd)
            position = end - offset - start;
        else
            position = offset;
        if (ownHandle)
            return Obb_Seek(ownHandle, start + position, fromEnd ? SEEK_END : SEEK_SET);
        return archive->file->Seek(start + position, false);
    }
    if (fromEnd)
        position = end - offset - start;
    else
        position = offset;
    if (inMemory)
        return position;
    return Obb_Seek(handle, offset, fromEnd ? SEEK_END : SEEK_SET);
}

inline Pak::Archive::Archive(File* source, u32 seed, u32 size) {
    memset(this, 0, sizeof(Archive));
    if (seed)
        MakeMask(seed, size);
    source->Read(this, 0x40c);
    entries = new Entry[count];
    if (magic == 'PAK0') {
        for (int i = 0; i < (int)count; i++) {
            struct { u32 hash; int next; u32 size; u32 offset; } old;
            source->Read(&old, sizeof(old));
            entries[i].hash = old.hash;
            entries[i].size = old.size;
            entries[i].packedSize = old.size;
            entries[i].offset = old.offset;
            entries[i].next = old.next;
        }
    } else {
        source->Read(entries, count * sizeof(Entry));
    }
    file = source;
}

/** Reads a whole file and unpacks it if it is compressed. */
inline char* Pak::Archive::Load(const char* name, u32* outSize) const {
    char* data = 0;
    int index = Find(name);
    if (index != -1) {
        u32 size = entries[index].size;
        u32 packedSize = entries[index].packedSize;
        u32 offset = entries[index].offset;
        RawFile source(path);
        source.Seek(offset);
        if (packedSize < size) {
            char* packed = new char[packedSize];
            source.Read(packed, packedSize);
            Unscramble((u8*)packed, packedSize, offset);
            data = Inflate(packed, packedSize, size, true);
            delete[] packed;
        } else {
            data = new char[size + 1];
            source.Read(data, size);
            Unscramble((u8*)data, size, offset);
            data[size] = 0;
        }
        if (outSize)
            *outSize = size;
    }
    return data;
}

/** Reads a whole file without unpacking it. */
inline char* Pak::Archive::LoadRaw(const char* name, u32* outSize) const {
    char* data = 0;
    int index = Find(name);
    if (index != -1) {
        u32 size = entries[index].size;
        u32 packedSize = entries[index].packedSize;
        u32 offset = entries[index].offset;
        RawFile source(path);
        source.Seek(offset);
        if (packedSize < size) {
            data = new char[packedSize];
            source.Read(data, packedSize);
            size = packedSize;
            Unscramble((u8*)data, size, offset);
        } else {
            data = new char[size + 1];
            source.Read(data, size);
            Unscramble((u8*)data, size, offset);
            data[size] = 0;
        }
        if (outSize)
            *outSize = size;
    }
    return data;
}

inline u32 Pak::Archive::Read(File* from, void* buffer, u32 size) {
    u32 position = from->position;
    u32 start = from->start;
    if (from->ownHandle) {
        void* source = from->ownHandle;
        Obb_Seek(source, position + start, SEEK_SET);
        u32 count = Obb_Read(source, buffer, 1, size);
        from->position += count;
        Unscramble((u8*)buffer, size, position + start);
        return count;
    }
    file->Seek(position + start, false);
    from->position += size;
    u32 count = file->Read(buffer, size);
    Unscramble((u8*)buffer, size, position + start);
    return count;
}
