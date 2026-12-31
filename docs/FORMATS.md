# Data formats

Layouts of the game's own files, for porters. Everything is little-endian. Each section says how it was confirmed.

## The two archives (`main.25...obb`, `patch.42...obb`)

Code: `include/Pak.h`, `src/Pak.cpp`. Confirmed: all 1,609 + 106 files unpack to exactly the size their entry says.

| Offset | Type | Meaning |
| --- | --- | --- |
| 0x0 | u32 | Magic `0x50414B31` (`PAK1`; the bytes read `1KAP`) |
| 0x4 | u32 | Number of files |
| 0x8 | u32 | Offset of the first file's data |
| 0xc | s32[256] | First entry whose name hash ends in this byte, or -1. The game doesn't use it. |
| 0x40c | entry[] | One 20-byte entry per file |

| Entry | Type | Meaning |
| --- | --- | --- |
| +0x0 | u32 | Hash of the file name. The names themselves are not stored. |
| +0x4 | s32 | Next entry in the same bucket, or -1. The game doesn't use it. |
| +0x8 | u32 | Size |
| +0xc | u32 | Stored size. If it is smaller than the size, the data is zlib-compressed. |
| +0x10 | u32 | Offset in the archive |

**Scrambling.** File data (not the header or the entries) is xored with a 773-byte mask: byte `n` of the *archive* with
`mask[n % 773]`. The mask is the low byte of the first 773 outputs of a standard Mersenne Twister (MT19937) seeded with
`0x0BAFF1ED`.

**Name hash.** `Pak::StringCrc32`: lower case, `\` as `/`, then CRC-32 with the usual polynomial (`0xEDB88320`), start value
and final inversion. ORIGINAL BEHAVIOR: the lookup table is built with *signed* shifts, so the results differ from standard
CRC-32.

**Names** are `<folder>/<name>.<extension>`. When a season is active the game first sets a search folder that goes in front of
the name, such as `Season/Xmas/`. Models end in `.adrenomodel`, textures in `.atc`, level pieces in `.pfb`.

**Which archive.** A file in the patch archive replaces the one with the same name in the main archive.

## Textures (`.atc`)

In spite of the name, the pixels are not ATC. Confirmed: all 361 textures decode to correct pictures.

| Offset | Type | Meaning |
| --- | --- | --- |
| 0x0 | u32 | Magic `0x00C0FF33` |
| 0x4 | u32 | Header size, always 0x24 |
| 0x8 | u32 | Size of the pixel data |
| 0xc | u32 | Format: 0 = RGBA, 8 bits per channel; 3 = ETC1 |
| 0x10 | u32 | Width |
| 0x14 | u32 | Height |
| 0x18 | u32[3] | Always 0 in the files seen |

The rows are stored bottom to top, as OpenGL expects them.

## Not described yet

Models (`GEOM`), level pieces (`PFAB` and an older kind without a magic) and animations. Tuning values, particle effects,
themes, texture atlases, shaders and the translations are plain text.
