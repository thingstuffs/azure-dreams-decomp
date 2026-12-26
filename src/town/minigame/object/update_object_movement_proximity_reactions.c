#include "shared/object_node.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "common.h"
#include "shared/tile_object.h"
#include "shared/entity_objects.h"
#include "shared/slus_callbacks.h"
#include "shared/object_flags.h"
#include "slus.h"
#include "sdk/libc.h"
#include "engine/node.h"
#include "town/minigame/effect.h"
#include "town/minigame/object.h"
#include "town/minigame.h"
#include "town/minigame/tako_child_body.h"


/* Updates object movement, proximity reactions, and particle effects through each phase. */
void update_object_movement_proximity_reactions(TakoProjectileBody *projectile, ObjectPosition *position, SpriteFrameState *sprite)
{
    TakoChildBody *object;
    TakoMinigameState *owner;
    s32 remaining;
    s32 next_x;
    s32 particle_x;
    s32 rebound_x;
    s32 burst_x;
    s32 y_distance;
    s32 x_jitter;
    s32 burst_velocity;
    u16 type_index;
    ObjectNodeHeader *effect;
    TakoHitSparkBody *effect_state;
    ObjectPosition *effect_position;
    SpriteFrameState *effect_sprite;
    SpriteFrameState *color_state;

    object = projectile->target;
    object->flags |= TAKO_TARGET_SHOT_ALIVE;
    owner = object->parent;

    if (object->deflect_count == 9 && projectile->phase == TAKO_SHOT_FLIGHT && position->x.v <= 0x4DFFFFF) {
        switch (object->column_index) {
        case 0:
            sprite->color.c.r = 0xFF;
            remaining = 3;
loop_0:
            create_randomized_trail_particle(position);
            remaining--;
            if (remaining >= 0)
                goto loop_0;
            break;
        case 1:
            sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
            for (remaining = 2; remaining >= 0; remaining--) {
                create_brief_randomized_particle(position);
            }
            break;
        case 2:
            sprite->scale_y += ONE / 8;
            sprite->scale_x = sprite->scale_y;
            break;
        }
    }

    switch (projectile->phase) {
    case TAKO_SHOT_WIND_UP:
        if (projectile->timer == 0x10) {
            object->flags |= TAKO_TARGET_THROWING;
        } else {
            object->flags &= 0xFFFF & ~TAKO_TARGET_THROWING;
        }
        projectile->timer--;
        if (projectile->timer > 0) {
            break;
        }
        SD_Call(0x518);
        object->parent->field_12++;
        projectile->phase = TAKO_SHOT_FLIGHT;
        sprite->flags &= ~SPRITE_HIDDEN;
        break;

    case TAKO_SHOT_FLIGHT:
        projectile->velocity_x += projectile->acceleration_x;
        next_x = position->x.v + projectile->velocity_x;
        position->x.v = next_x;
        if (next_x <= 0x427FFFF) {
            projectile->timer = 6;
            color_state = &reference_tile_object;
            if (color_state->color.c.r >= 9) {
                color_state->color.word -= 0x80808;
            }
            sprite->flags |= SPRITE_HIDDEN;
            SD_Call(AUDIO_REFUSED);
            projectile->phase = TAKO_SHOT_BURST;
            break;
        }
        y_distance = view_reference_entity.y.v - position->y.v;
        y_distance = abs(y_distance);
        if (y_distance > 0x200000 || next_x > 0x43FFFFF || (projectile->flags & TAKO_SHOT_ANSWERED)) {
            break;
        }
        type_index = owner->counter - 3;
        if (type_index < 3) {
            SD_Call(0x513);
            projectile->velocity_x = 0x180000;
            projectile->phase = TAKO_SHOT_DEFLECTED;
            projectile->flags |= TAKO_SHOT_ANSWERED;
            object->deflect_count++;
            object->parent->threshold += 2;
            if (object->deflect_count == 10) {
                object->parent->threshold += 10;
            }
            break;
        }
        if (type_index >= 7) {
            break;
        }

        SD_Call(0x510);
        remaining = 1;
        projectile->flags |= TAKO_SHOT_ANSWERED;
        object->parent->threshold++;
        do {
            effect = allocate_flagged_object_node(NODE_WITH_ANIMATION | NODE_TOWN_OBJECT);
            if (effect != 0) {
                effect_state = NODE_BODY(effect);
                effect->update_callback = drift_and_shrink_reaction_effect;
                register_node(effect, project_sprite_chain);
                effect_position = effect->position;
                effect_sprite = effect->sprite;
                effect_position->x.v = position->x.v;
                effect_position->y.v = position->y.v;
                effect_position->z.v = position->z.v;
                effect_state->drift_x = projectile->velocity_x;
                effect_state->target = object;
                effect_sprite->scale_x = effect_sprite->scale_y = ONE;
                if (remaining != 0) {
                    effect_sprite->source = proximity_reaction_positive_y_sprite_source;
                    effect_position->velocity_y.v = WORLD_UNITS(8);
                } else {
                    effect_sprite->source = proximity_reaction_negative_y_sprite_source;
                    effect_position->velocity_y.v = WORLD_UNITS(-8);
                }
                effect_sprite->frame_index = 0;
                effect_sprite->frame_ticks = 0;
                effect_sprite->color.word = COLOR_NEUTRAL;
            }
            remaining--;
        } while (remaining >= 0);
        projectile->phase = TAKO_SHOT_REMOVE;
        break;

    case TAKO_SHOT_BURST:
        for (remaining = 7; remaining >= 0; remaining--) {
            x_jitter = (rand() & 0xFF) - 0x80;
            particle_x = position->x.v + (x_jitter << 14);
            create_tinted_animated_particle(0, particle_x, position->y.v + 0x80000,
                ((rand() % 80) << 16) - (80 << 16));
        }
        goto common_countdown;

    case TAKO_SHOT_DEFLECTED:
        object->flags |= TAKO_TARGET_DARKEN;
        rebound_x = position->x.v + projectile->velocity_x;
        position->x.v = rebound_x;
        if (rebound_x > 0x55FFFFF) {
            projectile->timer = 5;
            SD_Call(AUDIO_PUT_DOWN);
            projectile->phase = TAKO_SHOT_DEFLECTED_BURST;
        }
        break;

    case TAKO_SHOT_DEFLECTED_BURST:
        object->flags |= TAKO_TARGET_DARKEN;
        for (remaining = 7; remaining >= 0; remaining--) {
            burst_x = (((rand() & 0xFF) - 0x80) << 14) + 0x5600000;
            burst_velocity = ((rand() & 0x3F) << 16) - (64 << 16);
            create_tinted_animated_particle(0, burst_x, position->y.v + 0x80000, burst_velocity);
        }
common_countdown:
        projectile->timer--;
        if (projectile->timer <= 0) {
            projectile->phase = TAKO_SHOT_REMOVE;
        }
        break;

    case TAKO_SHOT_REMOVE:
        object->flags &= 0xFFFF & ~TAKO_TARGET_SHOT_ALIVE;
        NODE_MARK_REMOVE(projectile);
        break;
    }
}
