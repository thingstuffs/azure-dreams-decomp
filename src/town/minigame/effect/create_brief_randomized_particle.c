#include "shared/object_node.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "common.h"
#include "shared/slus_callbacks.h"
#include "sdk/libc.h"
#include "engine/node.h"
#include "town/minigame/effect.h"
#include "town/minigame/brief_random_particle_body.h"
#include "town/data.h"



/* Spawns a gray sprite effect at a randomized offset from the origin. */
void create_brief_randomized_particle(ObjectPosition *origin)
{
    s32 spawn_x;
    s32 spawn_y;
    s32 spawn_z;
    s32 random_delta;
    s32 color;
    SpriteFrameState *sprite;
    ObjectPosition *transform;
    BriefRandomParticleBody *effect_state;
    ObjectNodeHeader *effect;

    effect = allocate_flagged_object_node(NODE_WITH_ANIMATION | NODE_TOWN_OBJECT);
    if (effect != NULL) {
        effect->update_callback = advance_particle_until_timeout;
        register_node(effect, project_sprite_chain);
        transform = effect->position;
        sprite = effect->sprite;
        effect_state = NODE_BODY(effect);
        spawn_x = ((u16)origin->x.w.i + (rand() % 40)) - 0x14;
        transform->x.w.i = spawn_x;
        spawn_y = ((u16)origin->y.w.i + (rand() % 40)) - 0x14;
        transform->y.w.i = spawn_y;
        spawn_z = ((u16)origin->z.w.i + (rand() % 40)) - 0x14;
        transform->z.w.i = spawn_z;
        transform->velocity_x.v = origin->velocity_x.v;
        random_delta = rand();
        color = COLOR_NEUTRAL;
        random_delta = ((random_delta & 0x1FF) - 0x100) << 0xA;
        transform->velocity_z.v = random_delta;
        effect_state->ticks_left = 3;
        sprite->scale_x = sprite->scale_y = ONE;
        sprite->source = tako_particle_sprite_data;
        sprite->frame_index = 0;
        sprite->frame_ticks = 0;
        sprite->color.word = color;
        sprite->flags = sprite->flags | (SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS);
    }
}
