#include "slus.h"
#include "dungeon/effect/screen.h"
#include "shared/object_node.h"
#include "dungeon/effect/particle.h"
#include "shared/sprite_frame_state.h"
#include "common.h"
#include "shared/dungeon_sprite_data.h"
#include "shared/slus_callbacks.h"
#include "shared/object_flags.h"
#include "dungeon/spell/breath/update_breath_spell.h"
#include "sdk/libc.h"
#include "engine/node.h"
#include "dungeon/actor.h"
#include "dungeon/data.h"
#include "shared/actor_status_flags.h"
#include "shared/direction.h"

/* Linked copy of spawn_falling_capture_point. */
void spawn_rising_fire_point(ObjectNodeHeader *parent, s16 field_34, s32 field_28, s16 field_52, s16 offset_x,
                             s16 offset_y, s16 offset_z);

enum BreathChainPhase {
    BREATH_CHAIN_FLY = 0,
    BREATH_CHAIN_FINISH_DELAY = 1
};

/* Moves one link of the spark chain and leaves particles behind. At the target it bursts; link 4 also hits with a
 * fire attack and darkens the target for a while. */
void update_fire_attack_spark_chain(DirectionalParticleChainBody *effect, ObjectPosition *position) {
    s16 state;
    s32 effect_index;
    ActorRecord *target;
    SpriteFrameState *target_sprite;
    SpriteFrameState *sprite;
    ObjectPosition *spark_position;
    SparkMotionBody *spark;
    ObjectPosition *target_position;
    ObjectNodeHeader *particle;

    if (effect->state == BREATH_CHAIN_FLY) {
        if (!(effect->chain_index & 1)) {
            spawn_rising_fire_point(NODE_HEADER(effect), rand() & 7, 0xF0, (rand() & 0xFF) | 0x80, 0, 0,
                                    -0x20 - (rand() & 0x1F));
        }
        particle = alloc_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
        if (particle != NULL) {

            spark = NODE_BODY(particle);
            spark->remaining_ticks = 9;
            particle->update_callback = accumulate_effect_motion;
            register_node(particle, project_sprite_chain);
            sprite = particle->sprite;
            sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
            spark_position = particle->position;
            spark_position->x.w.i = position->x.w.i + ((rand() & 0x1F) - 0x10);
            spark_position->y.w.i = position->y.w.i + ((rand() & 0x1F) - 0x10);
            spark_position->z.w.i = position->z.w.i + ((rand() & 7) - 4);
            sprite = particle->sprite;
            sprite->scale_x = ONE * 2;
            sprite->scale_y = ONE;
            sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = COLOR_NEUTRAL_LEVEL;
            select_record_entry_and_value(sprite, spark_sprite_entries, 0);
            advance_sprite_animation_and_textures(sprite);
            advance_sprite_animation_and_textures(sprite);
        }
        effect->timer--;
        if (effect->timer <= 0) {
            if (effect->has_target != 0) {
                for (effect_index = 0; effect_index < 4; effect_index++) {
                    spawn_rising_fire_point(NODE_HEADER(effect), rand() & 7, 0xF0, (rand() & 0xFF) | 0x80, 0, 0,
                                            -0x20 - (rand() & 0x1F));
                }
                for (effect_index = 0; effect_index < 2; effect_index++) {
                    particle = alloc_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
                    spark = NODE_BODY(particle);
                    if (particle != NULL) {

                        spark->remaining_ticks = 13;
                        target_position = NODE_HEADER(effect->target)->position;
                        particle->update_callback = accumulate_effect_motion;
                        register_node(particle, project_sprite_chain);
                        sprite = particle->sprite;
                        sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
                        spark->velocity_x = ((rand() & 0x7FFF) << 5) - 0x80000;
                        spark->velocity_y = ((rand() & 0x7FFF) << 5) - 0x80000;
                        spark->velocity_z = ((rand() & 0x3FFF) << 5) - 0x80000;
                        spark_position = particle->position;
                        spark_position->x.w.i = target_position->x.w.i + ((rand() & 0xF) - 8);
                        spark_position->y.w.i = target_position->y.w.i + ((rand() & 1) - 1);
                        spark_position->z.w.i = (target_position->z.w.i - 32);
                        sprite = particle->sprite;
                        sprite->scale_x = sprite->scale_y = ONE;
                        sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = COLOR_NEUTRAL_LEVEL;
                        select_record_entry_and_value(sprite, effect_sprite_sources, EFFECT_SPRITE_DEFAULT);
                    }
                }
                for (effect_index = 0; effect_index < 2; effect_index++) {
                    particle = alloc_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
                    if (particle != NULL) {

                        spark = NODE_BODY(particle);
                        spark->remaining_ticks = 11;
                        target_position = NODE_HEADER(effect->target)->position;
                        particle->update_callback = accumulate_effect_motion;
                        register_node(particle, project_sprite_chain);
                        sprite = particle->sprite;
                        sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
                        spark_position = particle->position;
                        spark_position->x.w.i = target_position->x.w.i + ((rand() & 0xF) - 8);
                        spark_position->y.w.i = target_position->y.w.i + ((rand() & 1) - 1);
                        spark_position->z.w.i = target_position->z.w.i;
                        sprite = particle->sprite;
                        sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = COLOR_NEUTRAL_LEVEL;
                        sprite->depth_bias = 7;
                        if (effect_index == 0) {
                            sprite->scale_x = ONE;
                            sprite->scale_y = ONE * 2;
                            spark_position->z.w.i -= 20;
                        } else {
                            sprite->scale_x = ONE * 2;
                            sprite->scale_y = ONE;
                        }
                        select_record_entry_and_value(sprite, spark_sprite_entries, 0);
                    }
                }
                if (effect->chain_index == 4) {
                    apply_attack_power_and_element_effects(effect->target, 0x10, effect->spell_variant,
                                                           ACTOR_ELEMENT_FIRE, (effect->direction << DIRECTION_SHIFT),
                                                           effect->caster, 2);
                    if (effect->chain_index == 4) {
                        effect->state = BREATH_CHAIN_FINISH_DELAY;
                        target = effect->target;
                        target_sprite = NODE_HEADER(target)->sprite;
                        target->creature.state_flags |= ACTOR_NO_STATUS_TINT;
                        target_sprite->color.c.r = target_sprite->color.c.g = target_sprite->color.c.b = 0x30;
                        effect->timer = 0;
                    } else {
                        NODE_MARK_REMOVE(effect);
                        return;
                    }
                } else {
                    NODE_MARK_REMOVE(effect);
                    return;
                }
            } else {
                effect->state = BREATH_CHAIN_FINISH_DELAY;
            }
        }

        if (is_over_floor_gap_without_target(position->x.w.i, position->y.w.i, position->z.w.i,
                                             effect->target) == 0) {
            position->x.v += effect->velocity_x;
            position->y.v += effect->velocity_y;
            position->z.v += effect->velocity_z;
        } else {
            NODE_MARK_REMOVE(effect);
            return;
        }
    }
    state = effect->state;
    if (state == BREATH_CHAIN_FINISH_DELAY) {
        effect->timer++;
        if (effect->timer >= 21) {
            if ((effect->chain_index == 4) && (effect->has_target == state)) {
                effect->target->creature.state_flags &= ~ACTOR_NO_STATUS_TINT;
                target_sprite = NODE_HEADER(effect->target)->sprite;
                target_sprite->color.c.r = target_sprite->color.c.g = target_sprite->color.c.b = COLOR_NEUTRAL_LEVEL;
            }
            NODE_MARK_REMOVE(effect);
        }
    }
}
