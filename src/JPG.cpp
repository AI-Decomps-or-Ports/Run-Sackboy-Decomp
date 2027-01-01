#include <stddef.h>
#include <stdio.h>

#include "Texture.h"

/* The parts of libjpeg (version 9) that are used here. */
extern "C" {
struct jpeg_error_mgr { char unknown[0x84]; };
typedef unsigned char* JSAMPROW;
typedef JSAMPROW* JSAMPARRAY;
struct jpeg_decompress_struct;
struct jpeg_memory_mgr {
    void* unknown[2];
    JSAMPARRAY (*alloc_sarray)(jpeg_decompress_struct* info, int poolId, u32 samplesPerRow, u32 rowCount);
};
struct jpeg_decompress_struct {
    jpeg_error_mgr* err;     /* 0x0 */
    jpeg_memory_mgr* mem;    /* 0x4 */
    UNKNOWN(0x8, 0x70);
    u32 output_width;        /* 0x70 */
    u32 output_height;       /* 0x74 */
    UNKNOWN(0x78, 0x7c);
    int output_components;   /* 0x7c */
    UNKNOWN(0x80, 0x8c);
    u32 output_scanline;     /* 0x8c */
    UNKNOWN(0x90, 0x1e8);
};
jpeg_error_mgr* jpeg_std_error(jpeg_error_mgr* err);
void jpeg_CreateDecompress(jpeg_decompress_struct* info, int version, size_t structSize);
void jpeg_mem_src(jpeg_decompress_struct* info, unsigned char* data, unsigned long size);
int jpeg_read_header(jpeg_decompress_struct* info, int requireImage);
int jpeg_start_decompress(jpeg_decompress_struct* info);
u32 jpeg_read_scanlines(jpeg_decompress_struct* info, JSAMPARRAY rows, u32 maxLines);
int jpeg_finish_decompress(jpeg_decompress_struct* info);
void jpeg_destroy_decompress(jpeg_decompress_struct* info);
}

/** Unpacks a JPEG picture, upside down. A second one of the same size can give the transparency (its green part). */
JPG::JPG(unsigned char* data, u32 size, unsigned char* alphaData, u32 alphaSize) {
    pixels = NULL;
    succeeded = false;
    width = 0;
    height = 0;
    jpeg_decompress_struct info;
    jpeg_error_mgr error;
    info.err = jpeg_std_error(&error);
    jpeg_CreateDecompress(&info, 90, sizeof(info));
    jpeg_mem_src(&info, data, size);
    if (jpeg_read_header(&info, 1) != 1) {
        jpeg_destroy_decompress(&info);
        return;
    }
    jpeg_start_decompress(&info);
    int rowSize = info.output_width * info.output_components;
    width = info.output_width;
    height = info.output_height;
    pixels = new u32[width * height];
    JSAMPARRAY row = info.mem->alloc_sarray(&info, 1, rowSize, 1);
    while (info.output_scanline < info.output_height) {
        u32* out = &pixels[(height - 1 - info.output_scanline) * width];
        jpeg_read_scanlines(&info, row, 1);
        for (u32 x = 0; x < width; x++) {
            const u8* in = &row[0][x * 3];
            out[x] = in[0] | in[1] << 8 | in[2] << 16 | 0xff000000;
        }
    }
    jpeg_finish_decompress(&info);
    jpeg_destroy_decompress(&info);
    if (alphaData) {
        info.err = jpeg_std_error(&error);
        jpeg_CreateDecompress(&info, 90, sizeof(info));
        jpeg_mem_src(&info, alphaData, alphaSize);
        if (jpeg_read_header(&info, 1) != 1) {
            jpeg_destroy_decompress(&info);
            delete[] pixels;
            pixels = NULL;
            return;
        }
        jpeg_start_decompress(&info);
        if (info.output_width != width || info.output_height != height) {
            jpeg_destroy_decompress(&info);
            delete[] pixels;
            pixels = NULL;
            return;
        }
        rowSize = info.output_width * info.output_components;
        row = info.mem->alloc_sarray(&info, 1, rowSize, 1);
        while (info.output_scanline < info.output_height) {
            u32* out = &pixels[(height - 1 - info.output_scanline) * width];
            jpeg_read_scanlines(&info, row, 1);
            for (u32 x = 0; x < width; x++)
                ((u8*)&out[x])[3] = (row[0] + 1)[x * 3];
        }
        jpeg_finish_decompress(&info);
        jpeg_destroy_decompress(&info);
    }
    succeeded = true;
}

JPG::~JPG() {
    delete[] pixels;
    pixels = NULL;
}
