/* Initialize and refresh monster status resource cache. */
#include "shared/actor_status_ids.h"
#include "sdk/libgpu_types.h"
#include "town/shop/monster_status_resource_cache_g00636.h"
#include "town/shop.h"
#include "town/shop/state.h"
#include "slus.h"
#include "engine/cd_commands.h"
#include "town/shop/stat_panel_callbacks_api.h"

/* Initialize an entry with a mode-dependent value offset and a fixed data offset. */
void fill_cd_read_descriptor(s32 mode, s32 value_base, MonsterStatusCdDescriptor *descriptor, s32 data_base) {
    s32 entry_value;

    entry_value = value_base + 0x42E6;
    if (mode == 0) {
        entry_value = value_base + 0x42DB;
    }
    descriptor->sector = entry_value;
    descriptor->sectors_and_destination = data_base + 0x80800000;
}

/* Returns a mapped code for the object, or its fallback value when the code is zero. */
s32 get_monster_status_species_code(ActorRecord *actor) {
    s32 code = actor->creature.species;

    if (code != 0) {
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
    DrawSync(0);

    rect.x = (texture->data.texture.u0 >> 2)
    + ((texture->tpage << 6) & 0x3C0);
    rect.y = ((texture->tpage << 4) & 0x100)
    + texture->data.texture.v0;
    rect.w = texture->data.texture.width >> 2;
    rect.h = texture->data.texture.height;

    LoadImage(&rect, clear_data);
    DrawSync(0);
}

/* Invalidates changed cached state and starts the corresponding CD operations. */
s32 queue_monster_status_reload(ShopFirstCallbackObject *status) {
    s32 state_code;
    s16 *cache_row;
    s16 *cached_state;

    status->species_code = get_monster_status_species_code(status->actor);
    state_code = get_actor_element_priority(status->actor);
    status->palette_index = state_code;
    if (state_code == 3) {
        status->palette_index = 0;
    }
    if (release_monster_status_request_handles(status) != 0) {
        display_resource_cache_keys[status->slot_index * 2] = -1;
    }
    cached_state = (status->slot_index * 2) + display_resource_cache_keys;
    if ((cached_state[0] != status->species_code)
        || (cached_state[1] != status->palette_index)) {
        cached_state[0] = -1;
        cache_row = &display_resource_cache_keys[status->slot_index * 2];
        cache_row[1] = -1;
        clear_monster_status_texture(status->texture);
        status->read_descriptor.sector = 0;
        set_monster_status_cd_read_target(status);
        status->read_handle = Control_CD(CdlReadN, &status->read_descriptor, NULL);
        /* The command stores its callback context in a 32-bit payload word. */
        status->completion_handle = Control_CD(CD_QUEUE_CALLBACK, complete_display_transfer, status);
        return 1;
    }
    return 0;
}
