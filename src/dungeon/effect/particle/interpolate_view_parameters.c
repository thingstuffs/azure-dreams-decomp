#include "engine/graphics/sprite_animation.h"
#include "shared/audio_commands.h"
#include "dungeon/actor/spell_resource_ids_data.h"
/* Expanding moving sprites and staged attachment, particle emission, and cleanup effects. */
#include "dungeon/effect/particle/interpolate_view_parameters.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "common.h"
#include "shared/object_flags.h"
#include "shared/object_node.h"
#include "shared/dungeon_sprite_data.h"
#include "shared/slus_callbacks.h"
#include "shared/dungeon_status.h"
#include "shared/dir_step.h"
#include "dungeon/effect/particle.h"
#include "dungeon/actor.h"
#include "dungeon/effect/screen.h"
#include "shared/direction.h"
#include "dungeon/system.h"

void (*const dungeon_18e8800_entry)(AttachedProjectileSpellBody *, ObjectPosition *, SpriteFrameState *) = update_attached_effect_motion;
const SpriteDirectionSteps interpolation_direction_offsets = {{{32,0},{32,32},{0,32},{-32,32},{-32,0},{-32,65504},{0,65504},{32,65504}}};

/* Apply the effect offset, update its object, and flag expired or inactive effects. */
#include "dungeon/effect/sprite/directional_entries.h"

/* Moves and animates an expanding sprite, removing it when its lifetime ends or its hidden flag is set. */
void drift_and_grow_particle(ExpandingParticleBody *body, ObjectPosition *position, SpriteFrameState *sprite)
{
    position->x.v += body->x;
    position->y.v += body->y;
    moving_particle_effect_updated = 1;
    position->z.v += body->z;
    advance_sprite_animation_and_textures(sprite);
    sprite->scale_x += 0x80;
    sprite->scale_y += 0x80;
    body->life--;
    if (body->life <= 0) {
        NODE_MARK_REMOVE(body);
    }
    if (sprite->flags & SPRITE_OFFSCREEN) {
        NODE_MARK_REMOVE(body);
    }
}

   /* Advance effect motion and lifetime, updating its object and marking completion. */
void advance_accelerating_particle(AcceleratingParticleBody *effect, ObjectPosition *position, SpriteFrameState *sprite)
{
    effect->x += effect->vx;
    effect->y += effect->vy;
    effect->z += effect->vz;
    position->x.v += effect->x;
    position->y.v += effect->y;
    position->z.v += effect->z;

    moving_particle_effect_updated = 1;
    effect->timer++;
    if (!(effect->timer & 1)) {
        advance_sprite_animation_and_textures(sprite);
    }

    sprite->scale_x += 200;
    sprite->scale_y += 200;

    effect->life--;
    if (effect->life <= 0) {
        NODE_MARK_REMOVE(effect);
    }
    if (sprite->flags & SPRITE_OFFSCREEN) {
        NODE_MARK_REMOVE(effect);
    }
}

   /* The updater takes its effect body directly. */



/* Updates a moving effect, spawns particles, and advances its timed phases. */
void update_particle_spawning_effect(ParticleSpawningEffectBody *effect, ObjectPosition *position) {
    s32 effect_mode;
    s32 effect_value;
    SpriteFrameState *sprite;
    ObjectPosition *target_position;
    ObjectPosition *particle_pos;
    AcceleratingParticleBody *particle_state;
    ExpandingParticleBody *expanding_state;
    ActorRecord *source;
    ObjectNodeHeader *particle;

    moving_particle_effect_updated = 1;
    source = effect->source;
    if (effect->phase == 0) {
        particle = allocate_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
        particle_state = NODE_BODY(particle);
        if (particle != NULL) {
            particle_state->life = 0x1A;
            particle->update_callback = advance_accelerating_particle;
            register_node(particle, project_sprite_chain);
            sprite = particle->sprite;
            sprite->tpage_abr = BLEND_ADD_QUARTER;
            sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
            particle_pos = particle->position;
            particle_pos->x.w.i = position->x.w.i + ((rand() & 0xF) - 8);
            particle_pos->y.w.i = position->y.w.i + ((rand() & 0xF) - 8);
            particle_pos->z.w.i = position->z.w.i + ((rand() & 7) - 4);
            particle_state->z = rand() - 0x20000;
            sprite = particle->sprite;
            sprite->scale_x = ONE;
            sprite->scale_y = ONE;
            sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = COLOR_NEUTRAL_LEVEL;
            sprite->clut = CLUT_ID(240, 503);
            sprite->flags |= SPRITE_OWN_CLUT;
            select_record_entry_and_value(sprite, effect_sprite_sources, 0);
        }
        effect->ticks--;
        if (effect->ticks <= 0) {
            if (effect->has_target != 0) {
                effect->phase = 1;
                effect->ticks = 0;
                play_sound_if_enabled(AUDIO_PLAY_CD_CUE);
            } else {
                NODE_MARK_REMOVE(effect);
            }
        }
        if (check_adjacent_tile_height_clearance(position->x.w.i, position->y.w.i, position->z.w.i, effect->target) == 0) {
            position->x.v += effect->step_x;
            position->y.v += effect->step_y;
            position->z.v += effect->step_z;
        } else {
            NODE_MARK_REMOVE(effect);
            return;
        }
    }
    if (effect->phase == 1) {
        effect->ticks++;
        if ((effect->ticks & 3) == 1) {
            particle = allocate_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
            particle_state = NODE_BODY(particle);
            if (particle != NULL) {
                particle_state->life = 0x1A;
                particle->update_callback = advance_accelerating_particle;
                register_node(particle, project_sprite_chain);
                sprite = particle->sprite;
                sprite->tpage_abr = BLEND_ADD_QUARTER;
                sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
                particle_pos = particle->position;
                target_position = NODE_HEADER(effect->target)->position;
                particle_pos->x.w.i = target_position->x.w.i + ((rand() & 0x1F) - 0x10);
                particle_pos->y.w.i = target_position->y.w.i + ((rand() & 0x1F) - 0x10);
                particle_pos->z.w.i = target_position->z.w.i - (u8)((rand() & 0x1F) + 0x10);
                particle_state->x = rand() - 0x8000;
                particle_state->y = rand() - 0x8000;
                particle_state->z = (rand() - 0x40000) * 2;
                sprite = particle->sprite;
                sprite->scale_x = ONE;
                sprite->scale_y = ONE;
                sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = COLOR_NEUTRAL_LEVEL;
                sprite->clut = CLUT_ID(240, 503);
                sprite->flags |= SPRITE_OWN_CLUT;
                select_record_entry_and_value(sprite, effect_sprite_sources, 0);
            }
        }
        if ((effect->ticks & 3) == 2) {
            particle = allocate_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
            expanding_state = NODE_BODY(particle);
            if (particle != NULL) {
                expanding_state->life = 0x14;
                particle->update_callback = drift_and_grow_particle;
                register_node(particle, project_sprite_chain);
                sprite = particle->sprite;
                sprite->tpage_abr = 0;
                sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
                particle_pos = particle->position;
                target_position = NODE_HEADER(effect->target)->position;
                particle_pos->x.w.i = target_position->x.w.i + ((rand() & 0x1F) - 0x10);
                particle_pos->y.w.i = target_position->y.w.i + ((rand() & 0x1F) - 0x10);
                particle_pos->z.w.i = target_position->z.w.i - (u8)((rand() & 0x3F) + 0x20);
                sprite = particle->sprite;
                sprite->scale_x = ONE / 2;
                sprite->scale_y = ONE / 2;
                expanding_state->z = rand() - 0x20000;
                sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = COLOR_NEUTRAL_LEVEL;
                sprite->clut = CLUT_ID(0, 503);
                sprite->flags |= SPRITE_OWN_CLUT;
                select_record_entry_and_value(sprite, directional_sprite_entries, 0);
            }
        }
        if (effect->ticks >= 0x29) {
            effect->phase = 2;
            effect->ticks = 0;
            if (try_trigger_target_record_effect(source->target, 1, source) == 0) {
                s16 random_bonus = (generate_random_value() & 3) + 2;

                effect_value = (effect->variant >> 2) + random_bonus;
                effect_mode = current_spell_effect_variant == 0xFF ? 0xFF : 0x10;
                try_apply_confusion_status(effect->target, effect_mode, effect_value);
            }
        }
    }
    if (effect->phase == 2) {
        effect->ticks++;
        if (effect->ticks >= 0x15) {
            NODE_MARK_REMOVE(effect);
        }
    }
}

/* spell.phase of the spell. */
enum AttachedMotionSpellPhase {
    ATTACHED_MOTION_BEGIN = 0, /* set up */
    ATTACHED_MOTION_AT_CASTER = 1, /* stay at the caster until it lets the spell go */
    ATTACHED_MOTION_LAUNCH = 2, /* send off the particle */
    ATTACHED_MOTION_FOLLOW = 3, /* follow it; when the ticks are over and no particle was updated, remove */
};

/* Updates an effect through attachment, motion, and timed cleanup. */
void update_attached_effect_motion(AttachedProjectileSpellBody *body, ObjectPosition *output_pos, SpriteFrameState *part)
{
    u16 old_timer;
    s16 next_timer;
    SVECTOR delta;
    s32 mode;
    u16 angle;
    u16 frame_count;
    SpriteDirectionSteps offsets;
    ActorRecord *object;
    ObjectNodeHeader *owner_node;
    ObjectPosition *owner_pos;
    ObjectNodeHeader *effect_node;
    ObjectPosition *effect_pos;
    SpriteDirectionSteps *offset_table;
    const SpriteDirectionSteps *offset_source = &interpolation_direction_offsets;

    object = body->spell.caster;
    offsets = *offset_source;
    offset_table = &offsets;
    frame_count = body->frame_count;
    mode = body->spell.phase;
    owner_node = NODE_HEADER(object);
    owner_pos = owner_node->position;
    frame_count++;
    body->frame_count = frame_count;

    switch (mode) {
    case ATTACHED_MOTION_BEGIN:
        part->color.word = COLOR_NEUTRAL;
        part->scale_x = part->scale_y = ONE;
        select_record_entry_and_value(part, directional_sprite_entries, 0);
        angle = object->facing;
        moving_particle_effect_updated = 1;
        body->direction = FACING_DIRECTION(angle);
        body->spell.phase++;
    /* fallthrough */
    case ATTACHED_MOTION_AT_CASTER:
        {
            SpriteFrameState *owner_part;
            u16 position_z;
            u16 final_z;
            u16 delta_z;

            owner_part = owner_node->sprite;

            if ((get_sprite_attachment_vector(owner_part->source, owner_part, &delta, 0) != 0) ||
                (owner_node->sprite->flags & SPRITE_OFFSCREEN)) {
                output_pos->x.w.i = owner_pos->x.w.i;
                output_pos->y.w.i = owner_pos->y.w.i;
                position_z = owner_pos->z.w.i;
                output_pos->z.w.i = position_z;

                if (!(owner_node->sprite->flags & SPRITE_OFFSCREEN)) {
                    output_pos->x.w.i += delta.vx;
                    output_pos->y.w.i += delta.vy;
                    final_z = output_pos->z.w.i;
                    delta_z = delta.vz;
                    final_z += delta_z;
                    output_pos->z.w.i = final_z;
                } else {
                    final_z = position_z - 0x40;
                    output_pos->z.w.i = final_z;
                }

                if (body->spell.context[0] & ACTION_SPELL_RELEASED) {
                    body->timer = 0;
                    body->spell.phase++;
                    return;
                }
            }
            return;
        }
    case ATTACHED_MOTION_LAUNCH:
        {

            effect_node = allocate_flagged_object_node(NODE_WITH_SPRITE);

            if (effect_node != 0) {
                SpriteFrameState *effect_part;
                ParticleSpawningEffectBody *effect;
                s32 direction_index;
                SpriteFrameState *tile;

                effect = NODE_BODY(effect_node);

                direction_index = body->direction;
                effect->step_x = offset_table->entries[direction_index].x << 16;
                direction_index = body->direction;
                effect->step_y = offset_table->entries[direction_index].y << 16;
                effect->source = object;
                effect->target = object->target;
                effect->chain_index = (body->timer - 1) / 2;
                effect->variant = body->spell.variant;
                effect->direction = body->direction;

                direction_index = body->direction * 2;
                tile = NODE_HEADER(object)->sprite;
                body->tile_x =
                    tile->tile_x + dir_step_x[direction_index >> 1];
                direction_index = body->direction * 2;
                body->tile_y =
                    tile->tile_y + dir_step_y[direction_index >> 1];

                if (object->target != 0) {
                    s32 tile_distance;
                    s32 duration;
                    ObjectPosition *target_pos;
                    u16 end_time;
                    u32 tile_coord;

                    effect->has_target = 1;
                    tile_distance = object->target_tile_x;
                    tile_coord = tile->tile_x;
                    if (tile_distance != tile_coord) {
                        tile_distance -= tile_coord;
                    } else {
                        tile_distance = object->target_tile_y;
                        tile_coord = tile->tile_y;
                        tile_distance -= tile_coord;
                    }
                    if (tile_distance < 0) {
                        tile_distance = -tile_distance;
                        effect->ticks = tile_distance * 2;
                    } else {
                        effect->ticks = tile_distance * 2;
                    }

                    target_pos = NODE_HEADER(object->target)->position;
                    duration = effect->ticks;
                    if (duration != 0) {
                        effect->step_z =
                            (target_pos->z.v - output_pos->z.v - 0x200000) /
                            (duration - 1);
                    }
                    end_time = effect->ticks;
                    end_time += 0x3C;
                    body->end_time = end_time;
                } else {
                    effect->ticks = 0x20;
                    effect->has_target = 0;
                    body->end_time = effect->ticks + 0x1E;
                }

                effect_node->update_callback = update_particle_spawning_effect;
                effect_pos = effect_node->position;

                effect_pos->x.v = output_pos->x.v;
                effect_pos->y.v = output_pos->y.v;
                effect_pos->z.v = output_pos->z.v;
                effect_part = effect_node->sprite;

                effect_part->color.c.r = effect_part->color.c.g = effect_part->color.c.b = COLOR_NEUTRAL_LEVEL;
                effect_part->scale_x = effect_part->scale_y = ONE;
                body->child = effect_node;
                body->child_position = effect_pos;
                body->tracking_state = 0x63;
            }
            body->spell.phase++;
            return;
        }
    case ATTACHED_MOTION_FOLLOW:
        if (body->tracking_state == 0x63) {
            effect_node = body->child;
            effect_pos = body->child_position;

            if (effect_node->flags & NODE_REMOVE) {
                body->tracking_state = 0;
            } else {
                output_pos->x.v = effect_pos->x.v;
                output_pos->y.v = effect_pos->y.v;
                output_pos->z.v = effect_pos->z.v;
            }
        }
        break;
    default:
        return;
    }

    old_timer = body->timer;
    next_timer = old_timer + 1;

    body->timer = next_timer;
    if (body->end_time < next_timer) {
        s32 active_flag = moving_particle_effect_updated;

        body->timer = old_timer;
        if (active_flag == 0) {
            g_dungeon_status.active_actor = 0;
            NODE_MARK_REMOVE(body);
            return;
        } else {
            moving_particle_effect_updated = 0;
        }
    }
}
