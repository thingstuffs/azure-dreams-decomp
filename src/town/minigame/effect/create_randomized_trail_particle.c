#include "shared/object_node.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "shared/sprite_source.h"
#include "common.h"
#include "shared/slus_callbacks.h"
#include "sdk/libc.h"
#include "town/minigame/effect.h"



#include "engine/node/registration.h"


/* Creates a sprite effect offset from the source with randomized motion. */
void create_randomized_trail_particle(ObjectPosition *source_motion) {
    SpriteFrameState *sprite;
    ObjectPosition *motion;
    ObjectNodeHeader *effect;

    effect = allocate_flagged_object_node(NODE_WITH_ANIMATION | NODE_TOWN_OBJECT);
    if (effect != NULL) {
        effect->update_callback = move_particle_until_animation_ends;
        register_node(effect, project_sprite_chain);
        motion = effect->position;
        sprite = effect->sprite;
        motion->x.v = source_motion->x.v + (-0x70000);
        motion->y.v = source_motion->y.v + (-0x30000);
        motion->z.v = source_motion->z.v;
        motion->velocity_x.v = source_motion->velocity_x.v >> 1;
        motion->velocity_z.v = ((rand() & 0x1FF) - 0x100) << 10;
        sprite->scale_x = sprite->scale_y = ONE / 2;
        sprite->tpage_abr = BLEND_ADD_QUARTER;
        sprite->frame_entry = randomized_trail_particle_frames;
        sprite->flags |= SPRITE_FLIP_X | SPRITE_SEMI_TRANS | SPRITE_SET_SEMI_TRANS;
        sprite->source = randomized_trail_particle_frames->source;
        sprite->frame_index = 0;
        sprite->frame_ticks = 0;
        sprite->color.word = 0x8080F0;
    }
}
