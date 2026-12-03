#include "slus.h"
#include "shared/audio_commands.h"
#include "shared/object_node.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "common.h"
#include "shared/object_flags.h"
#include "shared/dungeon_status.h"
#include "shared/dir_step.h"
#include "records/Rec_D_80082E80.h"
#include "dungeon/system.h"
#include "dungeon/effect/particle.h"
#include "engine/graphics.h"
#include "dungeon/effect/particle/entry_play_sound_if_enabled.h"

/* cfail-repair: tf7-phase1-cache-v3 */
extern AttachedParticleSteps attached_particle_points;
#include "dungeon/effect/sprite/directional_entries.h"
#include "dungeon/effect/motion.h"
extern void func_800246DC(void *effect, void *position);

/* Updates an effect through attachment, spawning, tracking, and cleanup. */
void emit_attached_directional_particle_chain(AttachedParticleChainSpellBody *effect, ObjectPosition *position, SpriteFrameState *sprite) {
    SpriteAttachmentVector offset;
    AttachedParticleSteps points;
    AttachedParticleStep *point_base;
    s32 state;
    u16 spawn_tick;
    u16 angle;
    AttachedParticleSteps *point_table;
    ObjectPosition *spawn_position;
    ObjectNodeHeader *node;
    SpriteFrameState *parent_sprite;
    ActorRecord *parent;
    ObjectNodeHeader *parent_node;
    ObjectPosition *parent_position;
    SpriteFrameState *spawn_sprite;

    parent = effect->spell.caster;
    point_table = &attached_particle_points;
    points = *point_table;
    point_base = points.direction;
    state = effect->spell.phase;
    parent_node = NODE_HEADER(parent);
    parent_position = parent_node->position;
    effect->frame_count = (u16) (effect->frame_count + 1);
    switch (state) {
    case 0:
        sprite->color.word = 0x00808080;
        sprite->scale_y = 0x1000;
        sprite->scale_x = 0x1000;
        select_record_entry_and_value(sprite, directional_sprite_entries, 0);
        angle = parent->facing;
        particle_effect_active = 1;
        effect->direction = (angle >> 9) & 7;
        effect->spell.phase++;

    case 1:
        {
            u16 position_z;
            u16 final_z;
            s32 delta_z;

            parent_sprite = parent_node->sprite;
            if ((get_sprite_attachment_vector(parent_sprite->source, parent_sprite, &offset, 0) != 0)
                || (parent_node->sprite->flags & 0x8000)) {
                position->x.w.i = parent_position->x.w.i;
                position->y.w.i = parent_position->y.w.i;
                position_z = parent_position->z.w.i;
                position->z.w.i = position_z;
                if (!(parent_node->sprite->flags & 0x8000)) {
                    position->x.w.i = (u16) (position->x.w.i + offset.x);
                    position->y.w.i = (u16) (position->y.w.i + offset.y);
                    final_z = position->z.w.i;
                    delta_z = (u16)offset.z;
                    final_z += delta_z;
                    position->z.w.i = final_z;
                } else {
                    final_z = position_z - 0x40;
                    position->z.w.i = final_z;
                }
                {
                    s32 coord;
                    s32 coord_2;

                    effect->spawn_x = position->x.v;
                    coord_2 = position->y.v;
                    effect->spawn_y = coord_2;
                    coord = position->z.v;
                    effect->spawn_z = coord;
                }
                if (*effect->spell.context & 0x80) {
                    effect->phase_timer = 0U;
                    effect->spell.phase++;
                    play_sound_if_enabled(AUDIO_PLAY_CD_CUE);
                }
            }
            return;
        }

    case 2:
        spawn_tick = effect->phase_timer + 1;
        effect->phase_timer = spawn_tick;
        if (spawn_tick & 1) {

            node = allocate_flagged_object_node(0x12);
            if (node != NULL) {
                DirectionalParticleChainBody *work;
                SpriteFrameState *map;
                s32 index;

                work = NODE_BODY(node);
                {
                    AttachedParticleStep *entry;

                    index = effect->direction;
                    entry = (AttachedParticleStep *)((u8 *)point_base + index * sizeof(*point_base));
                    work->velocity_x = (s32)entry->x << 16;
                }
                {
                    AttachedParticleStep *entry;

                    index = effect->direction;
                    entry = (AttachedParticleStep *)((u8 *)point_base + index * sizeof(*point_base));
                    work->velocity_y = (s32)entry->y << 16;
                }
                work->unk_2C = parent;
                work->unk_30 = parent->target;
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

                        duration = (s16)work->timer;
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
                spawn_sprite->color.c.b = 0x80;
                spawn_sprite->color.c.g = 0x80;
                spawn_sprite->color.c.r = 0x80;
                spawn_sprite->scale_y = 0x1000;
                spawn_sprite->scale_x = 0x1000;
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
            if (node->flags & 0x8000) {
                effect->lead_marker = 0;
            } else {
                position->x.v = spawn_position->x.v;
                position->y.v = spawn_position->y.v;
                position->z.v = spawn_position->z.v;
            }
        }
        if (effect->phase_timer >= 0xB) {
            u16 old_state;

            old_state = effect->spell.phase;
            effect->phase_timer = 0;
            old_state++;
            effect->spell.phase = old_state;
        }
        return;

    case 3:
        if (effect->lead_marker == 0x63) {

            node = effect->lead_node;
            spawn_position = effect->lead_position;
            if (node->flags & 0x8000) {
                effect->lead_marker = 0;
            } else {
                position->x.v = spawn_position->x.v;
                position->y.v = spawn_position->y.v;
                position->z.v = spawn_position->z.v;
            }
        }
        {
            u16 old_counter = effect->phase_timer;
            s16 new_counter = old_counter + 1;

            effect->phase_timer = new_counter;
            if (effect->end_time < new_counter) {
                s32 global_state = particle_effect_active;

                effect->phase_timer = old_counter;
                if (global_state == 0) {
                    g_dungeon_status.active_actor = 0;
                    NODE_HEADER(effect)->flags |= 0x8000;
                    object_flag_block.flags |= OBJECT_REMOVE_PENDING;
                } else {
                    particle_effect_active = 0;
                }
            }
        }

    }
}

