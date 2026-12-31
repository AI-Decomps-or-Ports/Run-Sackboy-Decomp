#include "Pak.h"


u32 Pak::File::Read(void* buffer, u32 size) {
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

int Pak::File::Seek(u32 offset, bool fromEnd) {
    if (!handle)
        return 0;
    if (inArchive) {
        if (fromEnd)
            offset = end - offset - start;
        position = offset;
        if (ownHandle)
            return Obb_Seek(ownHandle, start + offset, fromEnd ? SEEK_END : SEEK_SET);
        return archive->file->Seek(start + offset, false);
    }
    position = fromEnd ? end - offset - start : offset;
    if (inMemory)
        return position;
    return Obb_Seek(handle, offset, fromEnd ? SEEK_END : SEEK_SET);
}

bool Pak::File::Open(const char* path, bool binary) {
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

bool Pak::File::Open(Archive* source, const char* path, bool separate, bool raw) {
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

Pak::Archive::Archive(File* source, u32 seed, u32 size) {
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
char* Pak::Archive::Load(const char* name, u32* outSize) const {
    char* data = 0;
    int index = Find(name);
    if (index != -1) {
        u32 size = entries[index].size;
        u32 packedSize = entries[index].packedSize;
        u32 offset = entries[index].offset;
        void* source = Obb_OpenFile(path);
        u32 base = 0;
        if (source) {
            Obb_Seek(source, 0, SEEK_END);
            Obb_Tell(source);
            Obb_Seek(source, 0, SEEK_SET);
            Obb_Seek(source, offset, SEEK_SET);
            base = offset;
        }
        if (packedSize < size) {
            char* packed = new char[packedSize];
            if (source) {
                Obb_Seek(source, base, SEEK_SET);
                Obb_Read(source, packed, 1, packedSize);
            }
            Unscramble((u8*)packed, packedSize, offset);
            data = Inflate(packed, packedSize, size, true);
            delete[] packed;
        } else {
            data = new char[size + 1];
            if (source) {
                Obb_Seek(source, base, SEEK_SET);
                Obb_Read(source, data, 1, size);
            }
            Unscramble((u8*)data, size, offset);
            data[size] = 0;
        }
        if (outSize)
            *outSize = size;
        if (source)
            Obb_CloseFile(source);
    }
    return data;
}

/** Reads a whole file without unpacking it. */
char* Pak::Archive::LoadRaw(const char* name, u32* outSize) const {
    char* data = 0;
    int index = Find(name);
    if (index != -1) {
        u32 size = entries[index].size;
        u32 packedSize = entries[index].packedSize;
        u32 offset = entries[index].offset;
        void* source = Obb_OpenFile(path);
        u32 base = 0;
        if (source) {
            Obb_Seek(source, 0, SEEK_END);
            Obb_Tell(source);
            Obb_Seek(source, 0, SEEK_SET);
            Obb_Seek(source, offset, SEEK_SET);
            base = offset;
        }
        if (packedSize < size) {
            data = new char[packedSize];
            if (source) {
                Obb_Seek(source, base, SEEK_SET);
                Obb_Read(source, data, 1, packedSize);
            }
            size = packedSize;
            Unscramble((u8*)data, size, offset);
        } else {
            data = new char[size + 1];
            if (source) {
                Obb_Seek(source, base, SEEK_SET);
                Obb_Read(source, data, 1, size);
            }
            Unscramble((u8*)data, size, offset);
            data[size] = 0;
        }
        if (outSize)
            *outSize = size;
        if (source)
            Obb_CloseFile(source);
    }
    return data;
}

u32 Pak::Archive::Read(File* from, void* buffer, u32 size) {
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
