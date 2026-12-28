#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"
#include "common.h"
#include "shared/dungeon_sprite_data.h"
#include "shared/entity.h"
#include "shared/slus_callbacks.h"
#include "sdk/libc.h"
#include "engine/node.h"
#include "dungeon/monster/cyclone.h"
#include "slus.h"

/* Creates an object with randomized phase and rotation and copies its initial state. */
/* Creates a gray effect at the owner's height with randomized rotation and phase, preserving the initial
 * motion origin. */
void * create_randomized_motion_object(ActorRecord *owner, ObjectPosition *origin) {
    s32 color;
    s32 phase_rand;
    s32 biased_phase;
    s32 biased_rotation;
    void *part;
    RandomizedMotionObjectBody *body;
    SpriteFrameState *sprite;
    ObjectNodeHeader *object;
    ObjectPosition *state;

    object = allocate_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
    if (object != 0) {
        object->update_callback = &update_radial_motion_or_complete;
        biased_phase = rand();
        phase_rand = biased_phase;
        part = NODE_BODY(object);
        body = part;
        if (phase_rand < 0) {
            biased_phase = phase_rand + 0xFFF;
        }
        color = 0x606060;
        body->phase = phase_rand - ((biased_phase >> 0xC) << 0xC);
        body->radius_growth = 4;
        /* The temporary holds the sprite from here on. */
        part = object->sprite;
        object->sprite->color.word = color;
        sprite = part;
        sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
        sprite->tpage_abr |= BLEND_ADD;
        select_record_entry_and_value(sprite, &secondary_sprite, 0);
        advance_sprite_animation_and_textures(sprite);
        biased_rotation = rand();
        sprite->angle_z = biased_rotation % 4096;
        sprite->scale_x = sprite->scale_y = ONE;
        register_node(object, project_sprite_chain);

        state = object->position;
        *state = *origin;
        state->velocity_x.v = state->x.v;
        state->velocity_y.v = state->y.v;
        state->z.w.i = owner->creature.ground_height;
        return object;
    }
    return 0;
}

