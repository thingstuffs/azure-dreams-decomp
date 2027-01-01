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

/* Creates a gray effect at the owner's ground level, with random direction and rotation, that flies outward from the
 * given position while rising. */
ObjectNodeHeader *create_randomized_motion_object(ActorRecord *owner, ObjectPosition *origin) {
    s32 color;
    s32 phase_rand;
    s32 biased_phase;
    s32 roll;
    void *body_or_sprite;
    RandomizedMotionObjectBody *body;
    SpriteFrameState *sprite;
    ObjectNodeHeader *object;
    ObjectPosition *position;

    object = alloc_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
    if (object != NULL) {
        object->update_callback = &update_radial_motion_or_complete;
        biased_phase = rand();
        phase_rand = biased_phase;
        body_or_sprite = NODE_BODY(object);
        body = body_or_sprite;
        if (phase_rand < 0) {
            biased_phase = phase_rand + 0xFFF;
        }
        color = 0x606060;
        body->radial_angle = phase_rand - ((biased_phase >> 12) << 12);
        body->radius_growth = 4;
        /* The temporary holds the sprite from here on. */
        body_or_sprite = object->sprite;
        object->sprite->color.word = color;
        sprite = body_or_sprite;
        sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
        sprite->tpage_abr |= BLEND_ADD;
        select_record_entry_and_value(sprite, &secondary_sprite, 0);
        advance_sprite_animation_and_textures(sprite);
        roll = rand();
        sprite->angle_z = roll % 4096;
        sprite->scale_x = sprite->scale_y = ONE;
        register_node(object, project_sprite_chain);

        position = object->position;
        *position = *origin;
        position->velocity_x.v = position->x.v;
        position->velocity_y.v = position->y.v;
        position->z.w.i = owner->creature.ground_height;
        return object;
    }
    return NULL;
}
