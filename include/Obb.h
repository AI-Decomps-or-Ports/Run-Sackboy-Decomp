#pragma once
#include "types.h"

/* Files of the phone, through C functions. Their types are not known: the names of C functions don't tell. */
struct ObbFile;

extern "C" {
ObbFile* Obb_OpenFile(const char* path);
int Obb_CloseFile(ObbFile* obb);
int Obb_Seek(ObbFile* obb, long offset, int origin);
long Obb_Tell(ObbFile* obb);
u32 Obb_Read(ObbFile* obb, void* buffer, u32 size, u32 count);
}
