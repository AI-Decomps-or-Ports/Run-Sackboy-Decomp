#include <stdio.h>
#include <string.h>

#include "types.h"

/** An open file of the expansion data. */
struct ObbFile {
    FILE* file;
    int unknown4;   /* 0x4 and 0x8 are always 0; probably for data inside the APK */
    int unknown8;

    ObbFile() : file(0), unknown4(0) {}
};

extern "C" {
void* Obb_OpenFile(const char* path) {
    char name[256];
    memcpy(name, path, strlen(path) + 1);
    FILE* file = fopen(name, "rb");
    if (!file)
        return 0;
    ObbFile* obb = new ObbFile();
    obb->file = file;
    obb->unknown4 = 0;
    obb->unknown8 = 0;
    return obb;
}

int Obb_CloseFile(ObbFile* obb) { return fclose(obb->file); }
int Obb_Seek(ObbFile* obb, long offset, int origin) { return fseek(obb->file, offset, origin); }
long Obb_Tell(ObbFile* obb) { return ftell(obb->file); }
u32 Obb_Read(ObbFile* obb, void* buffer, u32 size, u32 count) { return fread(buffer, size, count, obb->file); }
}
