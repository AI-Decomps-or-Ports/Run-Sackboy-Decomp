#include "Pak.h"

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
