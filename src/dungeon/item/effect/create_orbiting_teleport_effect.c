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
#include "shared/actor_property_flags.h"
#include "shared/audio_commands.h"


/* Creates the teleport effect on the owner and holds the owner still; familiar_slot sets the start angle, effect_mode the
 * delay and how it ends. Returns the node.
 */
void *create_orbiting_teleport_effect(ActorRecord *owner, s16 hue, s16 familiar_slot, s16 effect_mode)
{
    ObjectNodeHeader *object;
    SpriteFrameState *display;
    ObjectPosition *source;
    ObjectPosition *target;
    OrbitingTeleportEffectBody *body;
    s16 start_ticks;
    s32 slot_fixed;
    SpriteFrameState *parent;

    object = allocate_flagged_object_node(NODE_WITH_SPRITE);
    if (object != NULL) {
        object->update_callback = update_orbiting_teleport_effect;
        register_node(object, draw_linked_mesh_chain);

        display = object->sprite;
        display->color.word = COLOR_NEUTRAL;
        display->source = &orbiting_teleport_mesh;
        display->depth_bias = 0xC;

        source = NODE_HEADER(owner)->position;
        target = object->position;
        target->x.w.i = source->x.w.i;
        target->y.w.i = source->y.w.i;
        body = NODE_BODY(object);
        target->z.w.i = source->z.w.i;

        body->hue = hue;
        slot_fixed = familiar_slot << 0x10;
        body->owner_position = source;
        parent = NODE_HEADER(owner)->sprite;
        body->orbit_angle = slot_fixed >> 5;
        body->owner = owner;
        body->owner_sprite = parent;
        display->offset_x = 0x2000;
        body->shade_offset = 0x400;
        body->orbit_offset_phase = rand();

        if (effect_mode == TELEPORT_ARRIVE) {
            body->phase_ticks = 0;
        } else {
            if (effect_mode == TELEPORT_HOLD_ORBIT) {
                play_sound_if_enabled(AUDIO_LIFT_OFF);
                start_ticks = 0x10;
            } else {
                play_sound_if_enabled(AUDIO_LIFT_OFF);
                start_ticks = 0x20;
            }
            body->phase_ticks = start_ticks;
        }

        body->exit_mode = effect_mode;
        owner->creature.property_flags |= ACTOR_MOTION_HELD;
    }
    return object;
}
