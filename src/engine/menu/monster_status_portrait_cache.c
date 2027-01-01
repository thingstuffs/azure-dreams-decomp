/* Initialize and refresh monster status resource cache. */
#include "shared/actor_status_ids.h"
#include "shared/monster_ids.h"
#include "sdk/libgpu_types.h"
#include "engine/menu/monster_status_portrait_cache.h"
#include "town/shop.h"
#include "town/shop/state.h"
#include "slus.h"
#include "engine/cd_commands.h"
#include "town/shop/stat_panel_callbacks_api.h"

/* fill_cd_read_descriptor adds a bias to the cached address of the status picture. */
/* Cancel the RAM segment bit and set the one-sector count above the destination */
#define STATUS_PICTURE_ONE_SECTOR_BIAS 0x80800000

/* Set up a one-sector picture read into the supplied buffer. Add the species code to sector 0x42DB for mode 0 or
 * 0x42E6 otherwise. */
void fill_cd_read_descriptor(s32 mode, s32 species_code, CdReadCommand *descriptor, s32 data_base) {
    s32 sector;

    sector = species_code + 0x42E6;
    if (mode == CACHED_STATUS_PLAYER_SLOT) {
        sector = species_code + 0x42DB;
    }
    descriptor->location = sector;
    descriptor->sectors_and_destination = data_base + STATUS_PICTURE_ONE_SECTOR_BIAS;
}

/* For species zero use the actor's status effects. Otherwise return 47 for frog form or the species code with
 * first-visit Kewne mapped to Kewne. */
s32 get_monster_status_species_code(ActorRecord *actor) {
    s32 code = actor->creature.species;

    if (code != MONSTER_PLAYER) {
        if (get_entity_effect_value(&actor->creature, STATUS_FROG) != 0) {
            code = 47;
        } else {
            code = normalize_monster_status_species_code(code);
        }
        return code;
    }
    return select_mapped_object_status_code(actor);
}

/* Points the monster status's CD read at the fixed buffer, with the sector for its slot and species. */
void set_monster_status_cd_read_target(ShopFirstCallbackObject *status) {
    status->image_buffer = (u32 *)STATUS_PICTURE_ADDRESS;
    fill_cd_read_descriptor(status->slot_index, status->species_code,
                            &status->read_descriptor, STATUS_PICTURE_ADDRESS);
}

/* Clear the texture's rectangle with zeroed image data. */
void clear_monster_status_texture(SpritePartCommand *texture) {
    RECT rect;
    void *clear_data;

    clear_data = alloc_gpu_scratch_ring(0x200);
    bzero(clear_data, 0x200);
    DrawSync(GPU_SYNC_WAIT);

    rect.x = (texture->data.texture.u0 >> 2) + ((texture->tpage << 6) & TPAGE_VRAM_X_MASK);
    rect.y = ((texture->tpage << 4) & TPAGE_VRAM_Y_MASK) + texture->data.texture.v0;
    rect.w = texture->data.texture.width >> 2;
    rect.h = texture->data.texture.height;

    LoadImage(&rect, clear_data);
    DrawSync(GPU_SYNC_WAIT);
}

/* Invalidates changed cached state and starts the corresponding CD operations. */
s32 queue_monster_status_reload(ShopFirstCallbackObject *status) {
    s32 element_priority;
    s16 *cache_row;
    s16 *cached_state;

    status->species_code = get_monster_status_species_code(status->actor);
    element_priority = get_actor_element_priority(status->actor);
    status->palette_index = element_priority;
    if (element_priority == 3) {
        status->palette_index = 0;
    }
    if (release_monster_status_request_handles(status) != 0) {
        display_resource_cache_keys[status->slot_index * STATUS_KEY_STRIDE] = -1;
    }
    cached_state = (status->slot_index * STATUS_KEY_STRIDE) + display_resource_cache_keys;
    if ((cached_state[STATUS_KEY_SPECIES] != status->species_code) ||
        (cached_state[STATUS_KEY_PALETTE] != status->palette_index)) {
        cached_state[STATUS_KEY_SPECIES] = -1;
        cache_row = &display_resource_cache_keys[status->slot_index * STATUS_KEY_STRIDE];
        cache_row[STATUS_KEY_PALETTE] = -1;
        clear_monster_status_texture(status->texture);
        status->read_descriptor.location = 0;
        set_monster_status_cd_read_target(status);
        status->read_handle = Control_CD(CdlReadN, &status->read_descriptor, NULL);
        /* The command stores its callback context in a 32-bit payload word. */
        status->completion_handle = Control_CD(CD_QUEUE_CALLBACK, complete_display_transfer, status);
        return 1;
    }
    return 0;
}
