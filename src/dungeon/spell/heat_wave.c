#include "shared/audio_commands.h"
/* Three-way target effects, arcing sprites, orbiting particles, and target tint and damage. */
#include "shared/entity.h"
#include "shared/object_node.h"
#include "dungeon/spell/heat_wave.h"
#include "shared/object_flags.h"
#include "shared/actor_status_flags.h"
#include "dungeon/level/movement_limits.h"
#include "shared/sprite_frame_state.h"
#include "shared/vector.h"
#include "dungeon/level.h"
#include "dungeon/item.h"
#include "dungeon/effect/shade.h"
#include "dungeon/effect.h"
#include "shared/dungeon_height_query.h"
#include "shared/dungeon_status.h"
#include "dungeon/level/terrain_surface_height_api.h"

enum {
    HOMING_ARC_REGISTER = 0,
    HOMING_ARC_FOLLOW_SOURCE = 1,
    HOMING_ARC_TRAVEL = 2,
    HOMING_ARC_BRIGHTEN = 3
};

/* Computes two orientation angles from the difference between the supplied positions and sets the
   third angle to zero. */
static void compute_direction_angles_between_points(s16 start_x, s16 start_y, s16 start_z, s16 end_x, s16 end_y,
                                                    s16 end_z, s16 *angles) {
    IntVector3 delta;
    s32 divisor;

    delta.x = end_x - start_x;
    delta.y = end_y - start_y;
    delta.z = end_z - start_z;

    divisor = delta.z;
    if (divisor == 0) {
        divisor = 1;
    }
    angles[0] = -ratan2(delta.y, divisor);

    divisor = SquareRoot0(delta.y * delta.y + delta.z * delta.z);
    if (divisor == 0) {
        divisor = 1;
    }
    angles[1] = ratan2(delta.x, divisor);
    angles[2] = 0;
}

/* Follows the source sprite until released, arcs toward the actor, then expands and brightens before
   removal. */
void update_homing_arc_and_brighten_effect(EffectAndInitializeSpriteBody *effect, ObjectPosition *position,
                                           SpriteFrameState *sprite) {
    SVECTOR offset;
    s32 state;
    SpriteFrameState *source;
    ObjectPosition *target_position;
    u16 scale_2;
    u8 brightness;

    state = effect->phase;
    switch (state) {
    case HOMING_ARC_REGISTER:
        register_node(NODE_HEADER(effect), project_sprite_chain);
        effect->phase++;
                        /* fall through */

    case HOMING_ARC_FOLLOW_SOURCE:
        source = effect->source_node->sprite;
        if ((source->flags & SPRITE_OFFSCREEN) ||
            get_sprite_attachment_offset(source->source, source, &offset, 0) != NULL) {
            ObjectPosition *source_position;
            u16 source_z;

            source_position = effect->source_node->position;
            position->x.w.i = source_position->x.w.i;
            position->y.w.i = source_position->y.w.i;
            source_z = source_position->z.w.i;
            position->z.w.i = source_z;

            if (!(source->flags & SPRITE_OFFSCREEN)) {
                position->x.w.i += offset.vx;
                position->y.w.i += offset.vy;
                position->z.w.i += offset.vz;
            } else {
                position->z.w.i = source_z - 32;
            }
        }

        if (*effect->spell_context & ACTION_SPELL_RELEASED) {
            u16 travel_frames;

            travel_frames = 10;
            effect->phase_ticks_left = travel_frames;
            effect->phase += 1;
        }
        break;

    case HOMING_ARC_TRAVEL:
        sprite->scale_x = sprite->scale_y = (sprite->scale_y + 0x200);
        target_position = effect->target_node->position;
        position->velocity_x.v = target_position->x.v;
        position->velocity_y.v = target_position->y.v;
        position->velocity_z.v = (primary_actor_record->creature.ground_height - 0x50) << 16;

        if (get_sprite_attachment_offset(actor_direction_sprites[VIEW_DIRECTION(primary_actor_record->creature.facing)],
                                         &reference_tile_object, &offset, 0) != NULL) {
            position->velocity_x.v += offset.vx << 16;
            position->velocity_y.v += offset.vy << 16;
            position->velocity_z.v += offset.vz << 16;
        }

        position->x.v +=
            (position->velocity_x.v - position->x.v) /
            effect->phase_ticks_left;
        position->y.v +=
            (position->velocity_y.v - position->y.v) /
            effect->phase_ticks_left;
        position->z.v +=
            (position->velocity_z.v - position->z.v) /
                effect->phase_ticks_left -
            (rsin(effect->phase_ticks_left * 0xAA) << 7);
        effect->phase_ticks_left--;
        if (effect->phase_ticks_left > 0) {
            break;
        }

        position->x.v = position->velocity_x.v;
        position->y.v = position->velocity_y.v;
        position->z.v = position->velocity_z.v;
        effect->phase_ticks_left = state;
        effect->phase += 1;
        break;

    case HOMING_ARC_BRIGHTEN:
        scale_2 = sprite->scale_y + 0x200;
        brightness = sprite->color.c.b + 8;
        sprite->scale_x = sprite->scale_y = scale_2;
        sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = brightness;
        effect->phase_ticks_left--;
        if (effect->phase_ticks_left > 0) {
            break;
        }

        NODE_MARK_REMOVE(effect);
        return;
    }

    effect->elapsed_ticks++;
}

/* Creates a gray sprite with the supplied image and installs the callback that follows its source and
   arcs to the actor. */
void create_homing_arc_sprite(ObjectNodeHeader *source_node, u16 *spell_context, SpritePartCommand *sprite_source) {
    int color;
    ObjectNodeHeader *effect;
    EffectAndInitializeSpriteBody *body;
    SpriteFrameState *sprite;
    effect = alloc_list_node(NODE_WITH_SPRITE, &scene_object_list_anchor.next);
    if (effect != NULL) {
        effect->update_callback = &update_homing_arc_and_brighten_effect;
        color = COLOR_NEUTRAL_LEVEL;
        body = NODE_BODY(effect);
        body->phase = 0;
        body->creation_clear = 0;
        body->source_node = source_node;
        body->target_node = &scene_object_list_anchor;
        body->spell_context = spell_context;
        sprite = effect->sprite;
        sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = color;
        sprite->scale_x = sprite->scale_y = ONE;
        sprite->clut = CLUT_ID(EFFECT_PALETTE_BASE_X, EFFECT_PALETTE_ROW_Y);
        sprite->source = sprite_source;
        sprite->tpage_abr |= BLEND_ADD;
        sprite->flags |= SPRITE_SEMI_TRANS | SPRITE_SET_SEMI_TRANS | SPRITE_OWN_CLUT;
    }
}

/* Orbits a sprite around its saved position through a transform while rotating, shrinking, and fading
   it to removal. */
void update_circling_offset_effect(TexturedOffsetObjectBody *effect, ObjectPosition *position,
                                   SpriteFrameState *sprite) {
    SVECTOR local_offset;
    SVECTOR rotated_offset;
    s32 y_product;
    u16 scale;
    u8 brightness;
    PlacedEffectSpellBody *counter_state;

    counter_state = effect->owner;
    counter_state->child_updates++;
    effect->angle += 0x100;
    position->x.v = position->velocity_x.v;
    position->y.v = position->velocity_y.v;
    position->z.v = position->velocity_z.v;
    local_offset.vx = ((rsin(effect->angle) >> 4) * effect->radius) >> 8;
    y_product = (rcos(effect->angle) >> 4) * effect->radius;
    local_offset.vz = 0;
    local_offset.vy = y_product >> 8;
    PushMatrix();
    ApplyMatrixSV(&effect->transform, &local_offset, &rotated_offset);
    PopMatrix();
    position->x.w.i += rotated_offset.vx;
    position->y.w.i += rotated_offset.vy;
    position->z.w.i += rotated_offset.vz;
    if (effect->first_update != 0) {
        effect->first_update = 0;
    }
    brightness = sprite->color.c.b - 8;
    sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = brightness;
    if (!brightness || (scale = sprite->scale_y - 0x100,
                        sprite->scale_y = scale, sprite->scale_x = scale,
                        sprite->angle_z = effect->angle, advance_sprite_animation_and_textures(sprite),
                        ((sprite->flags & SPRITE_ANIM_DONE) != 0))) {
        (NODE_HEADER(effect)->flags) = NODE_HEADER(effect)->flags | NODE_REMOVE;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
    }
}

/* Creates a gray sprite at a rotated radial offset using the source's saved position and transform. */
void create_textured_offset_object(EffectWithEndpointsBody *source_object) {
    SVECTOR local_offset;
    SVECTOR world_offset;
    s16 angle_component;
    s32 word_x;
    s32 word_y;
    s32 word_z;
    u16 offset_length;
    u16 offset_angle;
    void (*callback)();
    ObjectNodeHeader *object;
    TexturedOffsetObjectBody *body;
    SpriteFrameState *sprite_state;
    ObjectPosition *position;
    s32 frame_index;
    s32 angle_z;

    object = alloc_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
    if (object != NULL) {
        callback = update_circling_offset_effect;
        object->update_callback = callback;
        body = NODE_BODY(object);
        body->owner = source_object->owner;
        body->transform = source_object->transform;

        offset_length = source_object->radius;
        frame_index = 0;
        body->radius = offset_length;
        offset_angle = source_object->initial_orbit_angle;
        body->first_update = 1;
        body->angle = offset_angle;

        sprite_state = object->sprite;
        sprite_state->color.c.r = sprite_state->color.c.g = sprite_state->color.c.b = 0x40;
        select_record_entry_and_value(sprite_state, spark_sprite_entries, frame_index);

        sprite_state->scale_x = sprite_state->scale_y = ONE * 2;
        angle_component = body->angle_x_raw;
        sprite_state->angle_x = angle_component >> 12;
        angle_component = body->angle_y_raw;
        sprite_state->angle_y = angle_component >> 12;
        angle_z = (u16)body->angle;
        sprite_state->tpage_abr |= BLEND_ADD;
        sprite_state->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
        sprite_state->angle_z = angle_z;
        register_node(object, project_sprite_chain);

        position = object->position;
        word_x = source_object->pos_x;
        position->velocity_x.v = word_x;
        position->x.v = word_x;
        word_y = source_object->pos_y;
        position->velocity_y.v = word_y;
        position->y.v = word_y;
        word_z = source_object->pos_z;
        position->velocity_z.v = word_z;
        position->z.v = word_z;

        local_offset.vx = ((rsin(body->angle) >> 4) * body->radius) >> 8;
        local_offset.vy = ((rcos(body->angle) >> 4) * body->radius) >> 8;
        local_offset.vz = 0;
        PushMatrix();
        ApplyMatrixSV(&body->transform, &local_offset, &world_offset);
        PopMatrix();

        position->x.w.i += world_offset.vx;
        position->y.w.i += world_offset.vy;
        position->z.w.i += world_offset.vz;
    }
}

/* Advances an effect along its saved travel steps and emits textured orbiting sprites until its step
   counter reaches nine. */
void move_emitter_and_spawn_orbit_sprites(EffectWithEndpointsBody *body) {
    s32 velocity_y;
    s32 velocity_z;
    s32 position_y;

    body->owner->child_updates++;
    body->radius = ((u32)rsin(body->ticks << 8)) >> 6;
    velocity_y = body->step_y;
    body->pos_x += body->step_x;
    position_y = body->pos_y;
    velocity_z = body->step_z;
    body->pos_y = position_y + velocity_y;
    body->pos_z += velocity_z;
    create_textured_offset_object(body);
    body->ticks++;
    if (body->ticks >= 9) {
        (NODE_HEADER(body)->flags) |= NODE_REMOVE;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
    }
}

/* Creates an effect with saved endpoints, one-eighth travel steps, a phase setting, and copied
   transform data. */
void create_effect_with_endpoints(PlacedEffectSpellBody *owner, ObjectPosition *start_pos, ObjectPosition *end_pos,
                                  s16 phase, MATRIX transform, SVECTOR direction) {
    s32 start_x;
    s32 start_y;
    s32 start_z;
    EffectWithEndpointsBody *body;
    ObjectNodeHeader *object;

    object = alloc_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
    if (object != NULL) {
        body = NODE_BODY(object);
        object->update_callback = &move_emitter_and_spawn_orbit_sprites;
        body->owner = owner;
        body->ticks = 0;
        body->initial_orbit_angle = phase;
        start_x = start_pos->x.v;
        body->start_x = start_x;
        body->pos_x = start_x;
        start_y = start_pos->y.v;
        body->start_y = start_y;
        body->pos_y = start_y;
        start_z = start_pos->z.v;
        body->start_z = start_z;
        body->pos_z = start_z;
        body->end_x = end_pos->x.v;
        body->end_y = end_pos->y.v;
        body->end_z = end_pos->z.v;
        body->step_x = (end_pos->x.v - start_pos->x.v) >>
                       3;
        body->step_y = (end_pos->y.v - start_pos->y.v) >>
                       3;
        body->step_z = (end_pos->z.v - start_pos->z.v) >>
                       3;
        body->transform = transform;
        body->direction = direction;
    }
}

/* spell.phase of the spell. */
enum ThreeWaySpellPhase {
    THREE_WAY_SPELL_BEGIN = 0, /* create the effect at the caster */
    THREE_WAY_SPELL_WAIT_RELEASE = 1, /* wait until the caster lets the spell go */
    THREE_WAY_SPELL_AIM = 2, /* wait ten ticks, then find the target or the end of the path and create the three effects */
    THREE_WAY_SPELL_TINT_TARGET = 3, /* tint the target for 25 ticks, then do the damage; at once with the player off screen */
    THREE_WAY_SPELL_WAIT_PARTS = 4, /* wait until no part is left, then remove */
};

/* Limits on the target sprite color during Heat Wave. */
enum HeatWaveTint {
    HEAT_WAVE_GREEN_BLUE_MIN = 0x20, /* Clamp green and blue here as the target turns red */
    HEAT_WAVE_RED_MAX = 0xE0, /* Cap red while the target heats up */
};

/* The target scan and fallback path share a range in tiles. */
#define HEAT_WAVE_RANGE_TILES 8 /* Look ahead this far for an actor or walk the fallback point up to this far */

/* Sends three effects toward a monster or forward tile, tints and attacks the target, then waits for cleanup. */
void update_heat_wave_spell(PlacedEffectSpellBody *effect_arg, ObjectPosition *position) {
    ObjectPosition fallback_pos;
    SVECTOR direction;
    MATRIX transform;
    SVECTOR offset;
    ObjectPosition *target_pos;
    SpriteFrameState *reference_sprite;
    ObjectPosition *origin;

    s16 phase;
    s32 step_count;
    u32 blue_component;
    s32 blocked;
    s32 shifted_height;
    s16 ground_height;
    s16 near_height;
    u16 launch_facing;
    s32 forward_dx;
    s32 forward_dy;
    s32 backtrack_dx;
    s32 backtrack_dy;
    ActorRecord *aim_actor;
    ActorRecord *tinted_actor;
    SpriteFrameState *target_sprite;
    ActorRecord *target;
    ActorRecord *primary_actor;
    ActorRecord *target_actor;

    effect_arg->counter++;
    switch (effect_arg->spell.phase) {
    case THREE_WAY_SPELL_BEGIN:
        effect_arg->counter = 0;
        effect_arg->spell.phase++;
        ((PlayerRecord *)primary_actor_record)->trail_sprite_source = NULL;
        create_homing_arc_sprite(NODE_HEADER(effect_arg->spell.caster), effect_arg->spell.context,
                                 three_way_target_effect_sprite_source);
    /* fallthrough */
    case THREE_WAY_SPELL_WAIT_RELEASE:
        if (*effect_arg->spell.context & ACTION_SPELL_RELEASED) {
            effect_arg->timer = 10;
            primary_actor_record->action_data.halves.high--;
            primary_actor_record->tail.player.attack_spell_id = effect_arg->spell.spell_id;
            launch_facing = primary_actor_record->creature.facing;
            effect_arg->spell.phase++;
            effect_arg->angle = launch_facing;
            if (read_sound_mode_blocking_status(SOUND_KIND_STREAM) != SOUND_STATUS_PAUSED) {
                play_sound_if_enabled(AUDIO_PLAY_CD_CUE);
                effect_arg->child_updates = 0;
                return;
            }
            play_sound_if_enabled(AUDIO_RESUME_CD);
            effect_arg->child_updates = 0;
            return;
        }
        break;
    case THREE_WAY_SPELL_AIM:
        effect_arg->timer--;
        if (effect_arg->timer > 0) {
            break;
        }
        phase = rand() % ANGLE_FULL_TURN;
        origin = &view_reference_entity;
        position->x.v = origin->x.v;
        position->y.v = origin->y.v;
        primary_actor = primary_actor_record;
        reference_sprite = &reference_tile_object;
        shifted_height = (primary_actor->creature.ground_height - 80) << 16;
        position->z.v = shifted_height;
        if (get_sprite_attachment_offset(
                actor_direction_sprites[VIEW_DIRECTION(primary_actor->creature.facing)],
                reference_sprite, &offset, 0) != NULL) {
            position->x.v += offset.vx << 16;
            position->y.v += offset.vy << 16;
            position->z.v += offset.vz << 16;
        }
        aim_actor = primary_actor_record;
        target = scan_actor_along_heading(primary_actor_record, reference_sprite->tile_x,
                                          reference_sprite->tile_y, aim_actor->creature.facing, HEAT_WAVE_RANGE_TILES);
        effect_arg->target = target;
        if (target != NULL) {
            target_pos = NODE_HEADER(target)->position;
        } else {
            target_pos = &fallback_pos;
            target_pos->x.w.i = tile_center(reference_sprite->tile_x);
            target_pos->y.w.i = tile_center(reference_sprite->tile_y);
            for (step_count = 0; step_count < HEAT_WAVE_RANGE_TILES; step_count++) {
                aim_actor = primary_actor_record;
                forward_dx = dir_step_x[FACING_DIRECTION(aim_actor->creature.facing)];
                target_pos->x.w.i += forward_dx << TILE_SHIFT;
                forward_dy = dir_step_y[FACING_DIRECTION(aim_actor->creature.facing)];
                target_pos->y.w.i += forward_dy << TILE_SHIFT;
                target_pos->z.w.i = aim_actor->creature.ground_height;
                ground_height = get_surface_height_at_record(target_pos);
                target_pos->z.w.i = ground_height;
                if (ground_height > TERRAIN_NO_FLOOR) {
                    target_pos->z.w.i =
                        primary_actor_record->creature.ground_height;
                }
                blocked = is_position_blocked_or_without_floor(target_pos->x.w.i, target_pos->y.w.i,
                                                               target_pos->z.w.i);
                if (blocked != 0) {
                    aim_actor = primary_actor_record;
                    backtrack_dx = dir_step_x[FACING_DIRECTION(aim_actor->creature.facing)];
                    target_pos->x.w.i -= backtrack_dx << 5;
                    backtrack_dy = dir_step_y[FACING_DIRECTION(aim_actor->creature.facing)];
                    target_pos->y.w.i -= backtrack_dy << 5;
                    target_pos->z.w.i = aim_actor->creature.ground_height;
                    near_height = get_surface_height_at_record(target_pos);
                    target_pos->z.w.i = near_height;
                    if (near_height > TERRAIN_NO_FLOOR) {
                        target_pos->z.w.i =
                            primary_actor_record->creature.ground_height;
                    }
                    break;
                }
            }
        }
        compute_direction_angles_between_points(position->x.w.i, position->y.w.i,
                                                position->z.w.i, target_pos->x.w.i,
                                                target_pos->y.w.i, target_pos->z.w.i, &direction.vx);
        RotMatrix(&direction, &transform);
        create_effect_with_endpoints(effect_arg, position, target_pos, phase, transform, direction);
        create_effect_with_endpoints(effect_arg, position, target_pos, phase + 0x555, transform, direction);
        create_effect_with_endpoints(effect_arg, position, target_pos, phase + 0xAAA, transform, direction);
        effect_arg->timer = 24;
        effect_arg->spell.phase++;
        break;
    case THREE_WAY_SPELL_TINT_TARGET:
        tinted_actor = effect_arg->target;
        if (tinted_actor != NULL) {
            tinted_actor->creature.state_flags |= ACTOR_NO_STATUS_TINT;
            target_sprite = NODE_HEADER(effect_arg->target)->sprite;
            if (effect_arg->timer >= 12) {
                target_sprite->color.c.r += 8;
                target_sprite->color.c.g -= 8;
                target_sprite->color.c.b -= 8;
                if (target_sprite->color.c.r >= 0xE1) {
                    target_sprite->color.c.r = HEAT_WAVE_RED_MAX;
                }
                if (target_sprite->color.c.g < HEAT_WAVE_GREEN_BLUE_MIN) {
                    target_sprite->color.c.g = HEAT_WAVE_GREEN_BLUE_MIN;
                }
                if (target_sprite->color.c.b < HEAT_WAVE_GREEN_BLUE_MIN) {
                    target_sprite->color.c.b = HEAT_WAVE_GREEN_BLUE_MIN;
                }
            } else {
                target_sprite->color.c.r -= 8;
                target_sprite->color.c.g += 8;
                target_sprite->color.c.b += 8;
                if (target_sprite->color.c.r < COLOR_NEUTRAL_LEVEL) {
                    target_sprite->color.c.r = COLOR_NEUTRAL_LEVEL;
                }
                if (target_sprite->color.c.g >= 0x81) {
                    target_sprite->color.c.g = COLOR_NEUTRAL_LEVEL;
                }
                blue_component = target_sprite->color.c.b;
                if (blue_component >= 0x81U) {
                    target_sprite->color.c.b = COLOR_NEUTRAL_LEVEL;
                }
            }
        } else {
        }
        if (!(reference_tile_object.flags & SPRITE_OFFSCREEN)) {
            effect_arg->timer--;
            if (effect_arg->timer >= 0) {
                break;
            }
        }
        if (effect_arg->target != NULL) {
            apply_attack_power_and_element_effects(
                effect_arg->target, 0xA, effect_arg->spell.variant, ACTOR_ELEMENT_FIRE | HIT_NOT_REFLECTED,
                (effect_arg->angle << DIRECTION_SHIFT) + ANGLE_HALF_TURN, effect_arg->spell.caster, 1);
            target_actor = effect_arg->target;
            target_actor->creature.state_flags &= ~ACTOR_NO_STATUS_TINT;
            target_sprite = NODE_HEADER(target_actor)->sprite;
            target_sprite->color.word = COLOR_NEUTRAL;
        }
        if (effect_arg->child_updates != 0) {
            effect_arg->spell.phase++;
            break;
        }
    /* fallthrough */
    case THREE_WAY_SPELL_WAIT_PARTS:
        if (effect_arg->child_updates != 0) {
            break;
        }
        g_dungeon_status.active_actor = NULL;
        g_dungeon_status.activity_counts.parts.pending_action_count--;
        NODE_MARK_REMOVE(effect_arg);
        return;
    default:
        break;
    }
    effect_arg->child_updates = 0;
}
