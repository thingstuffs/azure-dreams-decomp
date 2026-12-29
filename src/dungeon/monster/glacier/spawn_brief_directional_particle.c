#include "dungeon/effect/sprite/fading_entries.h"
#include "shared/entity.h"
#include "dungeon/monster/glacier.h"
#include "dungeon/data.h"
#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"
#include "shared/sprite_source.h"
#include "common.h"
#include "shared/slus_callbacks.h"
#include "dungeon/monster/glacier/advance_particle_with_collision.h"
#include "shared/dungeon_moving_views.h"
#include "engine/node.h"
#include "sdk/libc.h"
#include "shared/direction.h"
#include "dungeon/effect.h"


/* Spawn an effect with randomized position and velocity based on the source direction. */
void spawn_brief_directional_particle(GlacierIceBody *ice, ObjectPosition *origin, SpriteFrameState *unused_sprite)
{
    ObjectNodeHeader *effect;
    DirectionalEffectBody *motion;
    SpriteFrameState *sprite;
    ObjectPosition *position;

    effect = allocate_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
    if (effect != 0) {
        motion = NODE_BODY(effect);
        motion->remaining_ticks = 0x4;
        effect->update_callback = advance_particle_with_collision;
        register_node(effect, project_sprite_chain);

        sprite = effect->sprite;
        sprite->tpage_abr = BLEND_ADD;
        sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
        sprite->angle_z = (rand() & DIRECTION_MASK) << DIRECTION_SHIFT;
        sprite->depth_bias = 0;

        position = effect->position;
        position->x.w.i = origin->x.w.i;
        position->y.w.i = origin->y.w.i;
        position->z.w.i = origin->z.w.i;
        position->x.w.i = (u16)position->x.w.i + ((rand() & 0x3F) - 0x20);
        position->y.w.i = (u16)position->y.w.i + ((rand() & 0x3F) - 0x20);
        position->z.w.i = (u16)position->z.w.i + ((rand() & 0x3F) - 0x40);

        motion->velocity_z = -0x60000;
        motion->acceleration_z = 0x20000;
        motion->velocity_x = glacier_direction_offsets[ice->direction].x << 18;
        motion->velocity_y = glacier_direction_offsets[ice->direction].y << 18;

        motion->velocity_x = motion->velocity_x + (((rand() & 0x3FFF) << 6) - 0x80000);
        motion->velocity_y = motion->velocity_y + (((rand() & 0x3FFF) << 6) - 0x80000);
        motion->velocity_z = motion->velocity_z + (((rand() & 0x3FFF) << 6) - 0x80000);

        sprite = effect->sprite;
        sprite->scale_x = sprite->scale_y = ONE;
        sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = COLOR_NEUTRAL_LEVEL;
        sprite->flags |= SPRITE_OWN_CLUT;
        sprite->clut = CLUT_ID(DUNGEON_PARTICLE_CLUT_X, DUNGEON_EFFECT_CLUT_Y);
        select_record_entry_and_value(sprite, fading_sprite_entries, 0);
    }
}
