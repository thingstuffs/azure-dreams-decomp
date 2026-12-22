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


#include "dungeon/effect/sprite/directional_entries.h"


/* Spawns effect entries and marks the controller finished after two delays. */
void update_effect_controller(RotatingEffectBody *controller) {
    OrbitingEffectParticleBody *entry_data;
    s32 spawn_index;
    void *resource_word;
    SpriteFrameState *sub_data;
    ObjectNodeHeader *entry;

    switch (controller->phase) {
    case 0:
        controller->ticks = 0x3C;
        controller->phase++;
        play_sound_if_enabled(0x600);
        for (spawn_index = 0x96; spawn_index >= 0; spawn_index--) {
            entry = allocate_list_node(0x312, &scene_object_list_anchor.next);
            if (entry != NULL) {
                entry_data = NODE_BODY(entry);
                entry->update_callback = update_orbiting_effect_particle;
                register_node(entry, project_sprite_chain);
                sub_data = entry->sprite;
                entry->position->x.w.i = controller->center.x;
                entry->position->y.w.i = controller->center.y;
                entry->position->z.w.i = controller->center.z;
                sub_data->scale_x = sub_data->scale_y = 0x400;
                sub_data->tpage_abr = 0x20;
                sub_data->frame_entry = directional_sprite_entries;
                sub_data->flags = sub_data->flags | (SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS);
                resource_word = directional_sprite_entries[0].source;
                sub_data->frame_index = 0;
                sub_data->frame_ticks = 0;
                sub_data->color.word = 0;
                sub_data->source = resource_word;
                __builtin_memcpy(&entry_data->origin, &controller->center, sizeof(controller->center));
                entry_data->turn_direction = (spawn_index & 1) ? 1 : -1;
                entry->position->z.w.i = controller->center.z;
            }
        }
    /* fallthrough */
    case 1:
        controller->ticks--;
        if ((s16)controller->ticks <= 0) {
            controller->ticks = 8;
            controller->phase = 0xFF;
        }
        return;
    case 0xFF:
        controller->ticks--;
        if ((s16)controller->ticks <= 0) {
            g_dungeon_status.activity_counts.parts.pending_action_count--;
            NODE_HEADER(controller)->flags |= NODE_REMOVE;
            object_flag_block.flags |= OBJECT_REMOVE_PENDING;
        }

        return;
    }
}
