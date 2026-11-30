#include "shared/entity.h"
#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"
#include "common.h"
#include "shared/dungeon_moving_views.h"
#include "dungeon/item/effect.h"
#include "dungeon/system.h"
#include "engine/node.h"
#include "sdk/libc.h"
#include "dungeon/effect/mesh_callbacks_api.h"

#ifndef NULL
#define NULL 0
#endif

/*
 * Links the teleport effect to its owner and initializes its orbit and phase from the requested
 * direction and mode.
 */
void *create_orbiting_teleport_effect(ActorRecord *owner, s16 hue, s16 direction, s16 effect_mode)
{
    ObjectNodeHeader *object;
    SpriteFrameState *display;
    ObjectPosition *source;
    ObjectPosition *target;
    OrbitingTeleportEffectBody *record;
    s16 saved_mode;
    s16 initial_state;
    s32 direction_fixed;
    SpriteFrameState *parent;

    object = allocate_flagged_object_node(0x12);
    saved_mode = effect_mode;
    if (object != NULL) {
        object->update_callback = update_orbiting_teleport_effect;
        register_node(object, draw_linked_mesh_chain);

        display = object->sprite;
        display->color.word = 0x808080;
        display->source = &orbiting_teleport_mesh;
        display->depth_bias = 0xC;

        source = NODE_HEADER(owner)->position;
        target = object->position;
        target->x.w.i = source->x.unsigned_parts.integer;
        target->y.w.i = source->y.unsigned_parts.integer;
        record = NODE_BODY(object);
        target->z.w.i = source->z.unsigned_parts.integer;

        record->hue = hue;
        direction_fixed = direction << 0x10;
        record->owner_position = source;
        parent = NODE_HEADER(owner)->sprite;
        record->orbit_angle = (s16)(direction_fixed >> 5);
        record->owner = owner;
        record->owner_sprite = parent;
        display->offset_x = 0x2000;
        record->shade_offset = 0x400;
        record->orbit_offset_phase = rand();

        if (effect_mode == 1) {
            record->phase_ticks = 0;
        } else {
            if (effect_mode == 0) {
                play_sound_if_enabled(0x802);
                initial_state = 0x10;
            } else {
                play_sound_if_enabled(0x802);
                initial_state = 0x20;
            }
            record->phase_ticks = initial_state;
        }

        record->exit_mode = saved_mode;
        owner->flags14 |= 0x100000;
    }
    return object;
}
