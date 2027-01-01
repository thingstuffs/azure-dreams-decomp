/* Load the dungeon or town sprite bundle and upload its palettes before relocating the frame data. */
#include "common.h"
#include "engine/cd.h"
#include "engine/graphics.h"
#include "engine/texture.h"
#include "sdk/libgpu.h"
#include "slus.h"
#include "slus/data.h"
#include "engine/cd_commands.h"

/* Loads a sprite bundle from disc, uploads its palettes without caching them and returns its table slot. */
SpriteBundle **load_indexed_sprite_bundle(s32 resource_id) {
    void *payload;
    IndexedSpriteBundleEntry *entry;
    SpriteBundle **resource_slot;
    SpriteBundle *resource;

    entry = &indexed_sprite_bundle_records[resource_id];
    Control_CD(CdlReadN, entry->command, NULL);
    drain_cd_command_queue();
    resource = entry->resource;
    payload = (u8 *)resource + resource->palette_offset;
    upload_vram_row_and_cache(payload, CLUT_ID(0, 488), resource->width_blocks, PALETTES_NOT_KEPT);
    DrawSync(GPU_SYNC_WAIT);
    set_palette_stp_bits(payload, 1, 1);
    upload_vram_row_and_cache(payload, CLUT_ID(0, 486), resource->width_blocks, PALETTES_NOT_KEPT);
    relocate_sprite_metadata_pointers(resource);
    resource_slot = &entry->resource;
    set_sprite_parts_texture_page(&resource->parts);
    movie_overlay_loaded = 0;
    return resource_slot;
}

/* Load dungeon sprite bundle 0, upload its palettes and return the slot that points to it. */
SpriteBundle **load_dungeon_sprite_bundle(void) {
    return load_indexed_sprite_bundle(0);
}

/* Load town sprite bundle 1, upload its palettes and return the slot that points to it. */
SpriteBundle **load_town_sprite_bundle(void) {
    return load_indexed_sprite_bundle(1);
}

/* Load the alternate town sprite bundle 2, upload its palettes and return the slot that points to it. */
SpriteBundle **load_alternate_town_sprite_bundle(void) {
    return load_indexed_sprite_bundle(2);
}
