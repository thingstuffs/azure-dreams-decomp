#include "common.h"
#include "dungeon/effect/sprite.h"
#include "shared/sprite_frame_state.h"
#include "shared/dungeon_sprite_data.h"
#include "shared/object_node.h"
#include "shared/tile_object.h"
#include "shared/entity_objects.h"
#include "shared/slus_callbacks.h"
#include "shared/object_flags.h"
#include "shared/dungeon_status.h"
#include "engine/node.h"
#include "engine/scene.h"
#include "dungeon/system.h"

#ifndef NULL
#define NULL 0
#endif

/* Updates the effect position, spawns eight objects per tick, and expires after a delay. */
void update_radial_effect(RadialEffectState *effect) {
    SVECTOR position_offset;

    {
        SpriteFrameState *position_table = &reference_tile_object;
        if (resolve_record_orientation_or_fallback(position_table->source, position_table, &position_offset, 0) != 0) {
            effect->center.x = ((u16)view_reference_entity.x.w.i) + position_offset.vx;
            effect->center.y = ((u16)view_reference_entity.y.w.i) + position_offset.vy;
            effect->center.z = ((u16)view_reference_entity.z.w.i) + position_offset.vz + 0x20;
        }
    }

    switch (effect->state) {
    case 0:
        play_sound_if_enabled(0x600);
        effect->timer = 0x3C;
        effect->state += 1;

    case 1:
    {
        s32 spawn_index = 7;
        void (*update)(RadialEffectBody *, ObjectPosition *, SpriteFrameState *) = update_spiral_effect;
        DungeonGlobalStatus *object_counter = &g_dungeon_status;
        SpriteSourceEntry *object_template = &secondary_sprite;

        do {
            ObjectNodeHeader *object = allocate_list_node(0x312, &scene_object_list_anchor.next);
            if (object != NULL) {
                object->update_callback = update;
                object_counter->activity_counts.parts.pending_action_count += 1;
                register_node(object, project_sprite_chain);
                {
                    SpriteFrameState *object_inner = object->sprite;
                    RadialEffectBody *spiral = NODE_BODY(object);
                    u16 saved_flags;

                    object->position->velocity_z.v = 0xFFFC0000;
                    saved_flags = object_inner->flags;
                    object_inner->scale_y = 0x600;
                    object_inner->scale_x = 0x600;
                    object_inner->tpage_abr = 0x20;
                    object_inner->frame_entry = object_template;
                    object_inner->flags = saved_flags | 0xC;
                    object_inner->source = object_template->source;
                    object_inner->frame_index = 0;
                    object_inner->frame_ticks = 0;
                    object_inner->color.word = effect->color;
                    spiral->center = effect->center;
                    object->position->z.w.i = effect->center.z;
                    spiral->angle = (s16)((spawn_index << 9) + ((s16)effect->timer * 0x28));
                    spiral->radius.v = 0x180000 - ((0x3C - (s16)effect->timer) << 0xD);
                    spiral->radius_speed.w.i = 6;
                    spiral->radius_accel = ((s16)effect->timer - 0x3C) << 0xC;
                }
            }
            spawn_index -= 1;
        } while (spawn_index >= 0);
    }

        {
            u16 ticks_left = effect->timer - 1;
            effect->timer = ticks_left;
            if ((s16)ticks_left <= 0) {
                effect->timer = 8;
                effect->state = 0xFF;
            }
        }
        return;
    case 0xFF:
    {
        u16 ticks_left = effect->timer - 1;
        effect->timer = ticks_left;
        if ((s16)ticks_left <= 0) {
            g_dungeon_status.activity_counts.parts.pending_action_count -= 1;
            NODE_HEADER(effect)->flags |= NODE_REMOVE;
            object_flag_block.flags |= OBJECT_REMOVE_PENDING;
        }
    }
        return;
    }
}
