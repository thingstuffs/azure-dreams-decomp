#include "engine/graphics/sprite_animation.h"
#include "engine/node/registration.h"
/* Spawns scattered particles and randomized radial bursts. */
#include "dungeon/effect/radial_ground_bursts.h"
#include "dungeon/effect.h"
#include "shared/entity.h"
#include "shared/object_node.h"
#include "dungeon/effect/state.h"
#include "dungeon/level.h"
#include "shared/direction.h"

/* Emits scattered effects at evenly spaced angles, or a randomized burst when the source tile is flagged. */
void spawn_ground_burst_for_tile(ObjectPosition *origin) {
    ObjectPosition source_motion;
    u16 flags;
    s32 tile_x;
    s32 tile_y;
    s32 angle;
    s32 effect_count;
    s32 angle_step;
    s32 emitted;
    u16 origin_z;

    tile_x = origin->x.w.i / TILE_SIZE - 1;
    tile_y = origin->y.w.i / TILE_SIZE;
    get_offset_map_cell_value_and_flags(tile_x, tile_y, MAP_DIR_POS_X, &flags);
    if (flags & TILE_HOVER_ONLY) {
        spawn_randomized_radial_burst(origin);
        return;
    }

    effect_count = (rand() & 7) | 4;
    angle_step = ANGLE_FULL_TURN / effect_count;
    angle = rand();
    origin_z = origin->z.w.i;
    source_motion.velocity_z.w.i = -4;
    source_motion.z.w.i = origin_z;
    for (emitted = 0; emitted < effect_count; emitted++) {
        s16 effect_angle;

        source_motion.x.w.i = origin->x.w.i +
                              (rand() & 0x1F) - 0x10;
        source_motion.y.w.i = origin->y.w.i +
                              (rand() & 0x1F) - 0x10;
        source_motion.velocity_x.v = rcos(angle) << 5;
        source_motion.velocity_y.v = rsin(angle) << 5;
        effect_angle = angle;
        spawn_opposite_offset_effect(&source_motion, effect_angle);
        angle += angle_step;
    }
}

/* Throws 8 to 15 small particles outward in a ring from the origin; they start upward and fade out. */
void spawn_randomized_radial_burst(ObjectPosition *origin) {
    s32 particle_count;
    s32 angle_step;
    s32 angle;
    s32 particle_index;
    s32 velocity_y;
    ObjectPosition *motion;
    ObjectNodeHeader *particle;
    SpriteFrameState *sprite;
    OppositeOffsetEffectBody *effect_state;

    particle_count = (rand() & 0xF) | 8;
    angle_step = ANGLE_FULL_TURN / particle_count;
    particle_index = 0;
    angle = rand();
    if ((u16)particle_count != 0) {
        do {
            particle = alloc_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);

            if (particle != NULL) {
                motion = particle->position;
                sprite = particle->sprite;
                particle->update_callback = update_accelerating_fading_sprite;
                register_node(particle, project_sprite_chain);
                motion->x.w.i =
                    origin->x.w.i + (rcos(angle) >> 11);
                motion->y.w.i =
                    origin->y.w.i + (rsin(angle) >> 11);
                motion->z.w.i = origin->z.w.i;
                motion->velocity_x.v = rcos(angle) << 6;
                motion->velocity_y.v = rsin(angle) << 6;
                motion->velocity_z.v = WORLD_UNITS(-3);
                effect_state = NODE_BODY(particle);
                effect_state->acceleration_x = -motion->velocity_x.v >> 6;
                velocity_y = motion->velocity_y.v;
                effect_state->acceleration_z = 0x2000;
                effect_state->acceleration_y = -velocity_y >> 6;
                select_record_entry_and_value(sprite, directional_sprite_entries, 0);
                sprite->color.word = COLOR_NEUTRAL;
                sprite->scale_x = sprite->scale_y = ONE / 4;
                sprite->tpage_abr = BLEND_ADD_QUARTER;
                sprite->clut = CLUT_ID(0, 506);
                sprite->flags |= SPRITE_SEMI_TRANS | SPRITE_SET_SEMI_TRANS | SPRITE_OWN_CLUT;
                effect_state->lifetime = (rand() & 3) | 0x10;
                effect_state->red_step = effect_state->green_step = 0x10;
                effect_state->blue_step = 8;
            }
            particle_index++;
            angle += angle_step;
        } while (particle_index < particle_count);
    }
}
