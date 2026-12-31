#include <stdio.h>

#include "types.h"

/** An open file of the expansion data. */
struct ObbFile {
    FILE* file;
};

extern "C" {
int Obb_CloseFile(ObbFile* obb) { return fclose(obb->file); }
int Obb_Seek(ObbFile* obb, long offset, int origin) { return fseek(obb->file, offset, origin); }
long Obb_Tell(ObbFile* obb) { return ftell(obb->file); }
u32 Obb_Read(ObbFile* obb, void* buffer, u32 size, u32 count) { return fread(buffer, size, count, obb->file); }
}
