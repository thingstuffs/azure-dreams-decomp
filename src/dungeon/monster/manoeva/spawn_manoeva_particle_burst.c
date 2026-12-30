#include "engine/graphics/select_sprite_entry_api.h"
#include "shared/object_node.h"
#include "dungeon/monster/manoeva.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "common.h"
#include "shared/slus_callbacks.h"
#include "shared/dungeon_moving_views.h"
#include "engine/node.h"
#include "sdk/libc.h"




/* Spawns up to sixteen particles with randomized offsets and velocities. */
void spawn_manoeva_particle_burst(ObjectPosition *origin, SpriteFrameState *source_sprite) {
    s32 remaining;
    struct SpriteBundle **animation_resource;
    u16 sprite_flags;
    u16 source_clut;
    ObjectNodeHeader *particle;
    ManoevaParticleBurstBody *body;
    SpriteFrameState *sprite;
    ObjectPosition *motion;

    for (remaining = 0x10; remaining > 0; remaining--) {
        particle = allocate_flagged_object_node(NODE_ANIMATION | NODE_EVICTABLE);
        if (particle != NULL) {
            particle->update_callback = update_manoeva_particle_burst;
            register_node(particle, project_sprite_chain);
            sprite = particle->sprite;
            sprite->scale_x = sprite->scale_y = ONE / 2;
            sprite->color.word = COLOR_NEUTRAL;
            sprite->tpage_abr = BLEND_ADD;
            animation_resource = source_sprite->animation_resource;
            sprite->animation_resource = animation_resource;
            sprite_flags = sprite->flags;
            source_clut = source_sprite->clut;
            sprite->flags = sprite_flags | (SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS);
            sprite->clut = source_clut - CLUT_ROWS(SPRITE_STP_PALETTE_ROWS);
            select_sprite_entry(sprite, MANOEVA_FRAGMENT_GROUP, 0);
            motion = particle->position;
            motion->x.w.i = origin->x.w.i;
            motion->y.w.i = origin->y.w.i;
            motion->z.w.i = origin->z.w.i - (rand() & 0x1F);
            motion->velocity_z.w.i = ((0 - (rand() & 0xF)) - 8) * 2;
            motion->velocity_x.v = ((rand() & 3) - 2) << 0x10;
            motion->velocity_y.v = ((rand() & 3) - 2) << 0x10;
            body = NODE_BODY(particle);
            body->lifetime = 0x10;
        }
    }
}
