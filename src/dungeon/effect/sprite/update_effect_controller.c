#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_node.h"
#include "shared/slus_callbacks.h"
#include "shared/object_flags.h"
#include "shared/dungeon_status.h"
#include "shared/dungeon_moving_views.h"
#include "engine/node/allocation.h"
#include "dungeon/effect/sprite.h"
#include "engine/node.h"
#include "dungeon/system.h"
#include "dungeon/effect/sprite_callbacks_api.h"

#ifndef NULL
#define NULL 0
#endif

#include "dungeon/effect/sprite/directional_entries.h"


/* Spawns effect entries and marks the controller finished after two delays. */
void update_effect_controller(RotatingEffectBody *controller) {
    OrbitingEffectParticleBody *entry_data;
    s16 state;
    s32 spawn_index;
    u16 finish_timer;
    u16 effect_timer;
    void *resource_word;
    SpriteFrameState *sub_data;
    ObjectNodeHeader *entry;

    state = controller->phase;
    switch (state) {
    case 0:
        controller->ticks = 0x3C;
        controller->phase++;
        play_sound_if_enabled(0x600);
        spawn_index = 0x96;
        do {
            entry = allocate_list_node(0x312, &scene_object_list_anchor.next);
            if (entry != NULL) {
                entry_data = NODE_BODY(entry);
                entry->update_callback = update_orbiting_effect_particle;
                register_node(entry, project_sprite_chain);
                sub_data = entry->sprite;
                entry->position->x.unsigned_parts.integer = controller->center.x;
                entry->position->y.unsigned_parts.integer = controller->center.y;
                entry->position->z.unsigned_parts.integer = controller->center.z;
                sub_data->scale_y = 0x400;
                sub_data->scale_x = 0x400;
                sub_data->tpage_abr = 0x20;
                sub_data->frame_entry = directional_sprite_entries;
                sub_data->flags = (u16)(sub_data->flags | 0xC);
                resource_word = directional_sprite_entries[0].source;
                sub_data->unk_04 = 0;
                sub_data->frame_ticks = 0;
                sub_data->color.word = 0;
                sub_data->source = resource_word;
                __builtin_memcpy(&entry_data->origin, &controller->center, sizeof(controller->center));
                entry_data->turn_direction = (spawn_index & 1) ? 1 : -1;
                entry->position->z.unsigned_parts.integer = controller->center.z;
            }
            spawn_index -= 1;
        } while (spawn_index >= 0);
    case 1:
        effect_timer = (u16)(controller->ticks - 1);
        controller->ticks = effect_timer;
        if ((effect_timer << 0x10) <= 0) {
            controller->ticks = 8U;
            controller->phase = (s16)0xFF;
        }
        return;
    case 0xFF:
        finish_timer = (u16)(controller->ticks - 1);
        controller->ticks = finish_timer;
        if ((finish_timer << 0x10) <= 0) {
            g_dungeon_status.activity_counts.parts.pending_action_count = (u16)(((u16)g_dungeon_status.activity_counts.parts.pending_action_count) - 1);
            NODE_HEADER(controller)->flags |= NODE_REMOVE;
            object_flag_block.flags =
                object_flag_block.flags | 0x8000;
        }

        return;
    }
}
