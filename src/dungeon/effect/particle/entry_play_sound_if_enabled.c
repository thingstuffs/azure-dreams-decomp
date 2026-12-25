#include "slus.h"
#include "shared/audio_commands.h"
#include "shared/object_node.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "common.h"
#include "shared/object_flags.h"
#include "shared/dungeon_status.h"
#include "shared/dir_step.h"
#include "dungeon/system.h"
#include "dungeon/effect/particle.h"
#include "engine/graphics.h"
#include "dungeon/effect/particle/entry_play_sound_if_enabled.h"


#include "dungeon/effect/sprite/directional_entries.h"
#include "dungeon/effect/motion.h"
#include "shared/direction.h"

/* spell.phase of the spell. */
enum ParticleChainSpellPhase {
    PARTICLE_CHAIN_BEGIN = 0, /* set up */
    PARTICLE_CHAIN_AT_CASTER = 1, /* stay at the caster until it lets the spell go */
    PARTICLE_CHAIN_LAUNCH = 2, /* send off a particle in every second tick */
    PARTICLE_CHAIN_FOLLOW = 3, /* follow the first one, remove when none is left */
};

/* Updates an effect through attachment, spawning, tracking, and cleanup. */
void emit_attached_directional_particle_chain(AttachedParticleChainSpellBody *effect, ObjectPosition *position, SpriteFrameState *sprite) {
    SVECTOR offset;
    SpriteDirectionSteps points;
    OctantStep *point_base;
    s32 state;
    u16 angle;
    SpriteDirectionSteps *point_table;
    ObjectPosition *spawn_position;
    ObjectNodeHeader *node;
    SpriteFrameState *parent_sprite;
    ActorRecord *parent;
    ObjectNodeHeader *parent_node;
    ObjectPosition *parent_position;
    SpriteFrameState *spawn_sprite;
    u16 old_counter;
    s16 new_counter;

    parent = effect->spell.caster;
    point_table = &attached_particle_points;
    points = *point_table;
    point_base = points.entries;
    state = effect->spell.phase;
    parent_node = NODE_HEADER(parent);
    parent_position = parent_node->position;
    effect->frame_count++;
    switch (state) {
    case PARTICLE_CHAIN_BEGIN:
        sprite->color.word = COLOR_NEUTRAL;
        sprite->scale_x = sprite->scale_y = ONE;
        select_record_entry_and_value(sprite, directional_sprite_entries, 0);
        angle = parent->facing;
        particle_effect_active = 1;
        effect->direction = FACING_DIRECTION(angle);
        effect->spell.phase++;

    /* fallthrough */
    case PARTICLE_CHAIN_AT_CASTER:
        {
            u16 position_z;
            u16 final_z;
            s32 delta_z;

            parent_sprite = parent_node->sprite;
            if ((get_sprite_attachment_vector(parent_sprite->source, parent_sprite, &offset, 0) != 0)
                || (parent_node->sprite->flags & SPRITE_OFFSCREEN)) {
                s32 spawn_z;
                s32 spawn_y;

                position->x.w.i = parent_position->x.w.i;
                position->y.w.i = parent_position->y.w.i;
                position_z = parent_position->z.w.i;
                position->z.w.i = position_z;
                if (!(parent_node->sprite->flags & SPRITE_OFFSCREEN)) {
                    position->x.w.i += offset.vx;
                    position->y.w.i += offset.vy;
                    final_z = position->z.w.i;
                    delta_z = (u16)offset.vz;
                    final_z += delta_z;
                    position->z.w.i = final_z;
                } else {
                    final_z = position_z - 0x40;
                    position->z.w.i = final_z;
                }

                effect->spawn_x = position->x.v;
                spawn_y = position->y.v;
                effect->spawn_y = spawn_y;
                spawn_z = position->z.v;
                effect->spawn_z = spawn_z;
                if (*effect->spell.context & 0x80) {
                    effect->phase_timer = 0;
                    effect->spell.phase++;
                    play_sound_if_enabled(AUDIO_PLAY_CD_CUE);
                }
            }
            return;
        }

    case PARTICLE_CHAIN_LAUNCH:
        effect->phase_timer++;
        if (effect->phase_timer & 1) {

            node = allocate_flagged_object_node(NODE_WITH_SPRITE);
            if (node != NULL) {
                OctantStep *x_step;
                OctantStep *y_step;
                DirectionalParticleChainBody *work;
                SpriteFrameState *map;
                s32 index;

                work = NODE_BODY(node);

                index = effect->direction;
                x_step = &point_base[index];
                work->velocity_x = x_step->x << 16;

                index = effect->direction;
                y_step = &point_base[index];
                work->velocity_y = y_step->y << 16;
                work->caster = parent;
                work->target = parent->target;
                work->chain_index =
                    (effect->phase_timer - 1) / 2;
                work->spell_variant = effect->spell.variant;
                work->direction = effect->direction;

                map = NODE_HEADER(parent)->sprite;
                effect->front_tile_x = map->tile_x + dir_step_x[effect->direction];
                effect->front_tile_y = map->tile_y + dir_step_y[effect->direction];

                if (parent->target != NULL) {
                    s32 tile_distance;
                    s32 compare_one;
                    ObjectPosition *motion;
                    s32 z_step;
                    s32 other_z;

                    work->has_target = 1;
                    if (parent->target_tile_x != map->tile_x) {
                        tile_distance = __builtin_abs(parent->target_tile_x - map->tile_x);
                        work->timer = tile_distance * 2;
                    } else {
                        tile_distance = __builtin_abs(parent->target_tile_y - map->tile_y);
                        work->timer = tile_distance * 2;
                    }

                    compare_one = 1;
                    motion = NODE_HEADER(parent->target)->position;
                    if (effect->phase_timer == compare_one) {
                        s32 duration;

                        duration = work->timer;
                        if (duration != 0) {
                            z_step = motion->z.v;
                            other_z = position->z.v;
                            z_step -= other_z;
                            z_step -= 0x200000;
                            other_z = duration - 1;
                            z_step /= other_z;
                            work->velocity_z = z_step;
                            position->velocity_z.v = z_step;
                        }
                    } else {
                        work->velocity_z = position->velocity_z.v;
                    }
                } else {
                    work->timer = 8;
                    work->has_target = 0;
                }
                if (effect->phase_timer == 9) {
                    if (parent->target != NULL) {
                        u16 end_time;

                        end_time = work->timer;
                        end_time += 0x28;
                        effect->end_time = end_time;
                    } else {
                        effect->end_time = 0x1E;
                    }
                }
                spawn_position = node->position;
                node->update_callback = &func_800246DC;
                spawn_position->x.v = effect->spawn_x;
                spawn_position->y.v = effect->spawn_y;
                spawn_position->z.v = effect->spawn_z;
                spawn_sprite = node->sprite;
                spawn_sprite->color.c.r = spawn_sprite->color.c.g = spawn_sprite->color.c.b = COLOR_NEUTRAL_LEVEL;
                spawn_sprite->scale_x = spawn_sprite->scale_y = ONE;
                if (effect->phase_timer == 1) {
                    effect->lead_node = node;
                    effect->lead_position = spawn_position;
                    effect->lead_marker = 0x63;
                }
            }
        }
        if (effect->lead_marker == 0x63) {

            node = effect->lead_node;
            spawn_position = effect->lead_position;
            if (node->flags & NODE_REMOVE) {
                effect->lead_marker = 0;
            } else {
                position->x.v = spawn_position->x.v;
                position->y.v = spawn_position->y.v;
                position->z.v = spawn_position->z.v;
            }
        }
        if (effect->phase_timer >= 0xB) {

            effect->phase_timer = 0; effect->spell.phase++;
        }
        return;

    case PARTICLE_CHAIN_FOLLOW:
        if (effect->lead_marker == 0x63) {

            node = effect->lead_node;
            spawn_position = effect->lead_position;
            if (node->flags & NODE_REMOVE) {
                effect->lead_marker = 0;
            } else {
                position->x.v = spawn_position->x.v;
                position->y.v = spawn_position->y.v;
                position->z.v = spawn_position->z.v;
            }
        }
        old_counter = effect->phase_timer;
        new_counter = old_counter + 1;

        effect->phase_timer = new_counter;
        if (effect->end_time < new_counter) {
            s32 global_state = particle_effect_active;

            effect->phase_timer = old_counter;
            if (global_state == 0) {
                g_dungeon_status.active_actor = 0;
                NODE_MARK_REMOVE(effect);
            } else {
                particle_effect_active = 0;
            }
        }

    }
}

