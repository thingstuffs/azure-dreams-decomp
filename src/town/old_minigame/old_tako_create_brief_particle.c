#include "common.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_node.h"
#include "town/scene/effect.h"
#include "town/scene/object.h"
#include "town/scene/score_sprite_data.h"
#include "town/devkit/old_minigame_imports.h"
#include "town/scene/motion.h"


/* Spawn a short-lived semi-transparent particle scattered within 20 units of the source on each axis, with a random
 * vertical speed. */
void old_tako_create_brief_particle(ObjectPosition *source_motion) {
    SpriteFrameState *sprite;
    ObjectPosition *motion;
    ObjectNodeHeader *slot;
    ScatteredSeedEffectBody *effect;

    slot = allocate_flagged_object_node_800373DC(NODE_WITH_ANIMATION | NODE_TOWN_OBJECT);
    if (slot != 0) {
        slot->update_callback = old_tako_advance_particle_until_timeout;
        register_node_8003BC18(slot, project_sprite_chain_8003C558);
        motion = slot->position;
        sprite = slot->sprite;
        motion->x.w.i =
            (source_motion->x.w.i + (rand_80071494() % 40)) - 0x14;
        motion->y.w.i =
            (source_motion->y.w.i + (rand_80071494() % 40)) - 0x14;
        motion->z.w.i =
            (source_motion->z.w.i + (rand_80071494() % 40)) - 0x14;
        motion->velocity_x.v = source_motion->velocity_x.v;
        motion->velocity_z.v =
            ((rand_80071494() & 0x1FF) - 0x100) * 0x400;
        effect = NODE_BODY(slot);
        effect->ticks = 3;
        sprite->scale_x = sprite->scale_y = ONE;
        sprite->source = old_tako_projectile_sprite_source;
        sprite->frame_index = 0;
        sprite->frame_ticks = 0;
        sprite->color.word = COLOR_NEUTRAL;
        sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
    }
}
