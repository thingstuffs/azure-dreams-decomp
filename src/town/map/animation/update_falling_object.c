#include "common.h"
#include "town/map/animation.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_node.h"
#include "shared/slus_callbacks.h"
#include "shared/object_flags.h"
#include "engine/node.h"
#include "town/map/state.h"
#include "town/data.h"


/* Moves the object through its animation states, spawns an effect, and marks completion. */
void update_falling_object(TownMapFallingObject *object)
{
    s32 state;
    ObjectNodeHeader *effect;
    SpriteFrameState *effect_sprite;

    state = object->state;
    object->timer--;
    switch (state) {
    case TOWN_STREAK_BEGIN:
        object->timer = 3;
        object->motion.fixed.velocity_x.w.i = -4;
        object->motion.fixed.velocity_z.w.i = 0x14;
        object->state++;

    /* fallthrough */
    case TOWN_STREAK_GROW:
        object->motion.fixed.x.v += object->motion.fixed.velocity_x.v;
        object->motion.fixed.z.v += object->motion.fixed.velocity_z.v;
        if (object->timer > 0) {
            return;
        }
        object->state++;
        return;

    case TOWN_STREAK_FALL:
        object->tail.vx = (object->tail.vx
            + ((object->motion.fixed.velocity_x.w.i * 3) >> 2));
        object->tail.vz = (object->tail.vz
            + ((object->motion.fixed.velocity_z.w.i * 3) >> 2));
        object->motion.fixed.z.v += object->motion.fixed.velocity_z.v;
        object->motion.fixed.x.v += object->motion.fixed.velocity_x.v;
        if (object->motion.fixed.z.w.i <= 0) {
            return;
        }
        object->motion.fixed.z.w.i = 0;
        effect = allocate_list_node(NODE_WITH_ANIMATION | NODE_EVICTABLE, &scene_object_list_anchor.next);
        if (effect != 0) {
            effect->update_callback = fade_sprite_until_animation_ends;
            register_node(effect, project_sprite_chain);
            effect_sprite = effect->sprite;
            effect->position->x.v = object->motion.fixed.x.v;
            effect->position->y.v = object->motion.fixed.y.v;
            effect->position->z.v = object->motion.fixed.z.v;
            effect_sprite->scale_x = effect_sprite->scale_y = ONE * 3 / 4;
            effect_sprite->tpage_abr = BLEND_ADD_QUARTER;
            effect_sprite->color.word = 0xA0A0A0;
            effect_sprite->frame_entry = map_animation_sprite_entries;
            effect_sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
            effect_sprite->source = map_animation_sprite_entries[0].source;
            effect_sprite->frame_index = 0;
            effect_sprite->frame_ticks = 0;
        }
        object->timer = 4;
        object->state++;
        return;

    case TOWN_STREAK_LAND:
        object->tail.vx = (object->tail.vx
            + ((object->motion.fixed.velocity_x.w.i * 3) >> 2));
        object->tail.vz = (object->tail.vz
            + ((object->motion.fixed.velocity_z.w.i * 3) >> 2));
        if (object->timer > 0) {
            return;
        }
        object->state = TOWN_STREAK_END;
        return;

    case TOWN_STREAK_END:
        NODE_MARK_REMOVE(object);

        return;
    default:
        return;
    }
}
