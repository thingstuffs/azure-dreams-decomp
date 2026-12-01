#include "engine/graphics/texture_decode.h"
#include "common.h"

/* The tile entry stores the page, coordinates and dimensions for the upload. */
typedef struct {
    u8 pad0[4];
    u16 unk4;
    u8 pad1[2];
    u8 unk8;
    u8 unk9;
    u8 unkA;
    u8 unkB;
} S_80048870_hdr;

/* Second argument: a small record whose field at 0xC is a base pointer that
 * gets offset by data_offset to form the image-data pointer for the decode call. */
typedef struct {
    u8 pad0[0xC];
    void *unkC;
} S_80048870_rec;


/* Builds a scaled tile header and passes it with the image data to decode_compressed_image_to_vram. */
void upload_tile_texture(S_80048870_hdr *tile, S_80048870_rec *image, s32 data_offset)
{
    RECT tile_header;

    tile_header.w = (s16)((tile->unkA + 1) >> 1);
    tile_header.h = (s16)(tile->unkB + 1);
    tile_header.x = (s16)(((u32)tile->unk8 >> 1) + ((tile->unk4 << 6) & 0x3C0));
    tile_header.y = (s16)(tile->unk9 + ((tile->unk4 << 4) & 0x100));
    decode_compressed_image_to_vram(((u8 *)image->unkC + data_offset), &tile_header);
}
