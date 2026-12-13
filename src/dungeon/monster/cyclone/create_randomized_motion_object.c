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
void * create_randomized_motion_object(ActorRecord *owner, ObjectPosition *initial_state) {
    s32 color;
    s32 four;
    s32 phase_rand;
    s32 rotation_rand;
    s32 biased_phase;
    s32 biased_rotation;
    void *part;
    RandomizedMotionObjectBody *body;
    SpriteFrameState *sprite;
    ObjectNodeHeader *object;
    ObjectPosition *state;
    u16 height;

    object = allocate_flagged_object_node(0x212);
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
        body->phase = (s16) (phase_rand - ((biased_phase >> 0xC) << 0xC));
        four = 4;
        body->radius_growth = four;
        /* The temporary holds the sprite from here on. */
        part = object->sprite;
        object->sprite->color.word = color;
        sprite = part;
        sprite->flags |= 0xC;
        sprite->tpage_abr |= 0x20;
        select_record_entry_and_value(sprite, &secondary_sprite, 0);
        advance_sprite_animation_and_textures(sprite);
        biased_rotation = rand();
        rotation_rand = biased_rotation;
        sprite->angle_z = (s16) (rotation_rand % 4096);
        sprite->scale_y = 0x1000;
        sprite->scale_x = 0x1000;
        register_node(object, project_sprite_chain);
        {
            s32 copy_word_1;

            state = object->position;
            *state = *initial_state;
            copy_word_1 = state->y.v;
            state->velocity_x.v = state->x.v;
            state->velocity_y.v = copy_word_1;
        }
        height = owner->ground_height;
        state->z.w.i = height;
        return object;
    }
    return 0;
}

