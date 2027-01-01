#include "common.h"
#include "sdk/libgpu.h"
#include "sdk/libgpu_packets.h"
#include "sdk/libgte.h"
#include "shared/audio_commands.h"
#include "shared/dir_step.h"
#include "shared/direction.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "shared/game_work.h"
#include "shared/gpu_packets.h"
#include "shared/object_flags.h"
#include "shared/object_node.h"
#include "shared/record_ptrs.h"
#include "shared/slus_callbacks.h"
#include "shared/sprite_frame_state.h"
#include "shared/sprite_source.h"
#include "engine/graphics/sprite_scratch.h"
#include "engine/scene.h"
#include "dungeon/actor.h"
#include "dungeon/actor/spell_resource_ids_data.h"
#include "dungeon/actor/state.h"
#include "dungeon/effect.h"
#include "dungeon/effect/flight_line.h"
#include "dungeon/effect/projected_quad_scratch.h"
#include "dungeon/effect/sprite.h"
#include "dungeon/effect/sprite/rising_entries.h"
#include "dungeon/level.h"
#include "dungeon/level/movement_limits.h"
#include "dungeon/level/tile_flags.h"
#include "dungeon/player/object.h"
#include "dungeon/effect/sprite/ribbon_entries.h"
#include "sdk/rand.h"
#include "engine/node/registration.h"
#include "dungeon/system.h"
#include "dungeon/system/random.h"
#include "slus.h"

/* The spell Poison: it flies to the target, or up to eight tiles ahead, opens into eight spirals and tries to poison
 * every actor around that tile. The other routines are the spirals and the sparks around them. */

/* spell.phase of the spiral spell. */
enum SpiralSpellPhase {
    SPIRAL_SPELL_BEGIN = 0, /* set colour and direction */
    SPIRAL_SPELL_AT_CASTER = 1, /* stay at the caster until it lets the spell go, then aim at the target or up to eight tiles ahead */
    SPIRAL_SPELL_FLY = 2, /* fly there for 15 ticks, then create the eight spirals */
    SPIRAL_SPELL_GROW = 3, /* let them grow for 33 ticks */
    SPIRAL_SPELL_FADE = 4, /* let them darken for 17 ticks, then take effect around the tile and remove them */
    SPIRAL_SPELL_WAIT_PARTS = 5, /* wait until no part is left, then remove */
};

/* The entry pointer, the first word of the bank. */
void (*const poison_entry)(SpiralEffectController *, ObjectPosition *, SpriteFrameState *) = update_poison_spell;

/* Tries to poison the actors within two tiles of the center that the source can affect, for a time that grows with
 * power. */
static void poison_nearby_actors(s16 center_x, s16 center_y, ActorRecord *source, s32 power) {
    s32 chance;
    s16 base_duration;
    s32 duration;
    s32 distance_x;
    s32 distance_y;
    ActorRecord *target;
    SpriteFrameState *target_sprite;

    target = &dungeon_player_actor->actor;
    base_duration = ((u32)(power & 0xFF) >> 2) + 0x10;
    do {
        if (check_entity_interaction_compatibility(source, target) != 0) {
            target_sprite = NODE_HEADER(target)->sprite;
            distance_x = target_sprite->tile_x - center_x;
            if (distance_x < 0) {
                distance_x = 0 - distance_x;
            }
            if (distance_x < 3) {
                distance_y = target_sprite->tile_y - center_y;
                if (distance_y < 0) {
                    distance_y = 0 - distance_y;
                }
                if (distance_y < 3) {
                    if (check_actor_targetable(target) != 0) {
                        duration = base_duration + (generate_random_value() & 3);
                        chance = POISON_SPIRAL_THRESHOLD;
                        if (current_spell_effect_variant == SPELL_VARIANT_MAGIC_BALL) {
                            chance = POISON_BYPASS_LUCK;
                        }
                        try_apply_poison_effect(target, chance, duration);
                    }
                }
            }
        }
        target = NODE_BODY(target->creature.next_actor_header);
    } while (target != &dungeon_player_actor->actor);
}

/* Raises the spiral controller's active count, grows the sprite and removes the node when its animation ends. */
static void update_growing_sprite_effect(GrowingSparkBody *spark, ObjectPosition *unused_position,
                                         SpriteFrameState *sprite) {
    spark->owner->child_updates++;
    sprite->scale_x = sprite->scale_y = (sprite->scale_y + 0x800);
    advance_sprite_animation_and_textures(sprite);
    if (sprite->flags & SPRITE_ANIM_DONE) {
        NODE_MARK_REMOVE(spark);
    }
}

/* Creates a growing spark 32 to 47 units above the source position. */
static void create_random_offset_sprite_effect(SpiralEffectController *owner, ObjectPosition *source_pos) {
    s32 random_offset;
    SpriteFrameState *sprite;
    int color;
    ObjectPosition *effect_pos;
    ObjectNodeHeader *effect;
    GrowingSparkBody *spark;

    effect = alloc_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
    if (effect != NULL) {
        effect->update_callback = update_growing_sprite_effect;
        sprite = effect->sprite;
        spark = NODE_BODY(effect);
        spark->owner = owner;
        color = COLOR_NEUTRAL_LEVEL;
        sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = color;
        select_record_entry_and_value(sprite, rising_sprite_entries, 0);
        sprite->scale_x = sprite->scale_y = ONE * 3 / 2;
        sprite->clut = CLUT_ID(176, EFFECT_PALETTE_ROW_Y);
        sprite->tpage_abr |= BLEND_ADD_QUARTER;
        sprite->flags |= SPRITE_SEMI_TRANS | SPRITE_SET_SEMI_TRANS | SPRITE_OWN_CLUT;
        register_node(effect, project_sprite_chain);
        effect_pos = effect->position;
        rand();
        effect_pos->x.w.i =
            source_pos->x.w.i;
        effect_pos->y.w.i =
            source_pos->y.w.i;
        random_offset = rand();
        effect_pos->z.w.i =
            (((u16)source_pos->z.w.i - 32) -
             (random_offset % 16));
    }
}

/* Moves a sprite out in a spiral that turns faster and faster, and drops a spark once every eight updates. */
static void update_expanding_spiral_motion(ExpandingSpiralBody *motion, ObjectPosition *position,
                                           SpriteFrameState *sprite) {
    s16 next_angle;
    u16 cycle_tick;
    s16 next_tick;
    GameWork *game_work;

    motion->owner->child_updates++;
    game_work = &g_game_work;
    cycle_tick = motion->cycle_tick;
    next_tick = cycle_tick + 1;
    motion->cycle_tick = next_tick;
    if (next_tick >= 8) {
        motion->cycle_tick = cycle_tick - 7;
    }
    if (motion->cycle_tick == motion->cycle_index) {
        create_random_offset_sprite_effect(motion->owner, position);
    }
    if (motion->angle_step < 0xC1) {
        motion->angle_step += 8;
    }
    next_angle = motion->angle + motion->angle_step;
    motion->angle = next_angle;
    motion->angle = next_angle % ANGLE_FULL_TURN;
    motion->radius += 4;
    position->x.w.i = motion->center_x + (((rsin(motion->angle) >> 4) * motion->radius) >> 8);
    position->y.w.i = motion->center_y + (((rcos(motion->angle) >> 4) * motion->radius) >> 8);
    sprite->angle_z = (0 - ((rcos(motion->angle - game_work->view.camera_rotation.parts.viewAngle) >> 4) << 8)) >> 8;
    advance_sprite_animation_and_textures(sprite);
    if (sprite->flags & SPRITE_ANIM_DONE) {
        select_record_entry_and_value(sprite, ribbon_sprite_entries, 0);
    }
}

/* Moves a sprite out in a widening spiral while it darkens, restarting its animation when it ends. */
static void update_expanding_spiral_sprite(ExpandingSpiralBody *body, ObjectPosition *position,
                                           SpriteFrameState *sprite) {
    s16 angle;
    GameWork *game_work;

    body->owner->child_updates++;
    sprite->color.word += 0xFFF7F7F8;

    angle = body->angle + body->angle_step;
    game_work = &g_game_work;
    body->angle = angle;
    body->angle = angle % ANGLE_FULL_TURN;
    body->radius += 4;

    position->x.w.i = body->center_x + (((rsin(body->angle) >> 4) * body->radius) >> 8);
    position->y.w.i = body->center_y + (((rcos(body->angle) >> 4) * body->radius) >> 8);
    sprite->angle_z =
        (0 - ((rcos(body->angle - game_work->view.camera_rotation.parts.viewAngle) >> 4) << 8)) >> 8;

    advance_sprite_animation_and_textures(sprite);
    if (sprite->flags & SPRITE_ANIM_DONE) {
        select_record_entry_and_value(sprite, ribbon_sprite_entries, 0);
    }
}

/* Creates an effect at an indexed radial offset from the supplied position. */
static ObjectNodeHeader *create_expanding_spiral_effect(SpiralEffectController *owner, ObjectPosition *position,
                                                        s16 effect_index) {
    s16 phase_index;
    s32 phase_step;
    SpriteFrameState *sprite;
    ObjectPosition *effect_position;
    ExpandingSpiralBody *spiral;
    ObjectNodeHeader *effect;

    effect = alloc_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
    if (effect != NULL) {
        phase_step = effect_index * 3;
        spiral = NODE_BODY(effect);
        spiral->owner = owner;
        effect->update_callback = update_expanding_spiral_motion;
        phase_index = phase_step % 8;
        spiral->angle = phase_index << 9;
        spiral->radius = 32;
        spiral->angle_step = 0;
        spiral->cycle_tick = -8;
        spiral->cycle_index = phase_index;
        spiral->center_x = position->x.w.i;
        spiral->center_y = position->y.w.i;
        spiral->center_z = position->z.w.i;
        sprite = effect->sprite;
        sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = COLOR_NEUTRAL_LEVEL;
        select_record_entry_and_value(sprite, ribbon_sprite_entries, 0);
        sprite->scale_x = sprite->scale_y = ONE * 3 / 2;
        sprite->clut = CLUT_ID(176, EFFECT_PALETTE_ROW_Y);
        sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
        sprite->tpage_abr |= BLEND_ADD;
        sprite->flags |= SPRITE_OWN_CLUT;
        register_node(effect, project_sprite_chain);
        effect_position = effect->position;
        effect_position->x.w.i = spiral->center_x + ((rsin(spiral->angle) >> 4) * spiral->radius >> 8);
        effect_position->y.w.i = spiral->center_y + ((rcos(spiral->angle) >> 4) * spiral->radius >> 8);
        effect_position->z.w.i = spiral->center_z - 8;
        return effect;
    }
    return NULL;
}

/* Draw Poison's eight lines, which end on a circle around the target. All tips travel there together, then the
 * tails follow. */
static s32 draw_animated_shaded_lines(SpiralEffectController *effect, SpriteFrameState *unused_sprite) {
    GameWork *work = &g_game_work;
    ProjectedQuadScratch *scratch = PROJECTED_QUAD_SCRATCH;
    LINE_G2 *packet;
    Fixed1616 delta;
    s32 angle;
    s32 timer;
    s32 i;

    scratch->ordering_table = &work->draw_buffer->orderTag[GPU_ORDER_DEPTH_BASE];
    for (i = DIRECTION_COUNT - 1; i >= 0; i--) {
        /* Reserve the packet even if its depth later keeps it out of the ordering table. */
        packet = work->draw_buffer->packetCursor;
        work->draw_buffer->packetCursor = packet + 1;
        setlen(packet, GPU_LINE_G2_LENGTH);
        packet->code = GPU_LINE_G2;

        scratch->vertices[LINE_TAIL].vx = effect->saved.x.w.i;
        scratch->vertices[LINE_TAIL].vy = effect->saved.y.w.i;
        scratch->vertices[LINE_TAIL].vz = effect->saved.z.w.i;
        angle = (i * 3 % DIRECTION_COUNT) << DIRECTION_SHIFT;
        scratch->vertices[LINE_TIP].vx = effect->target.x.w.i + ((rsin(angle) * 2) >> 8);
        scratch->vertices[LINE_TIP].vy = effect->target.y.w.i + ((rcos(angle) * 2) >> 8);
        scratch->vertices[LINE_TIP].vz = effect->target.z.w.i;

        timer = effect->timer;
        switch (timer) {
        case FLIGHT_LINE_EXTEND_FIRST ... FLIGHT_LINE_EXTEND_LAST:
            /* Hold the gray tail at the release point while the tip advances. */
            ADVANCE_LINE_ENDPOINT(scratch->vertices, LINE_TIP, effect->timer, delta);
            shade_moving_tip(packet, effect->timer);
            break;

        case FLIGHT_LINE_FULL:
            set_gray_tail(packet);
            set_violet_tip(packet, LINE_VIOLET_RED);
            break;

        case FLIGHT_LINE_RETRACT_FIRST ... FLIGHT_LINE_RETRACT_LAST:
            /* Hold the violet tip in its place until the tail catches up. */
            ADVANCE_LINE_ENDPOINT(scratch->vertices, LINE_TAIL, effect->timer, delta);
            shade_moving_tail(packet, effect->timer, LINE_VIOLET_RED);
            break;
        }

        queue_flight_line(scratch, packet);
    }
    return 0;
}

/* Runs a spiral spell: it flies to the target or up to 8 tiles ahead, opens eight spirals and tries a status on foes
 * around that tile. */
void update_poison_spell(SpiralEffectController *ctrl, ObjectPosition *position, SpriteFrameState *sprite) {
    ActorRecord *caster;
    ObjectNodeHeader *root_node;
    SpriteFrameState *target_sprite;
    SpriteFrameState *root_sprite;
    ObjectPosition *root_motion;
    ActorRecord *target_actor;
    SVECTOR delta;
    u16 target_cell_x;
    u16 target_cell_y[1];
    long index;
    void *target_position;
    s32 ground_height;
    void (*child_update)(struct ExpandingSpiralBody *, ObjectPosition *, SpriteFrameState *);
    s32 origin_coord;
    s16 floor_height;
    s16 cell_x;
    s16 cell_y;
    u16 origin_z;
    s32 state;

    state = ctrl->spell.phase;
    caster = ctrl->spell.caster;
    ctrl->timer++;
    switch (state) {
    case SPIRAL_SPELL_BEGIN:
        ctrl->timer = 0;
        ctrl->spell.phase++;
        ctrl->direction = FACING_DIRECTION(caster->creature.facing);
        for (index = 7; index >= 0; index--) {
            ctrl->children[index] = NULL;
        }
        sprite->color.word = COLOR_NEUTRAL;

    /* fallthrough */
    case SPIRAL_SPELL_AT_CASTER:
        root_node = NODE_HEADER(caster);
        if (get_sprite_attachment_offset(root_node->sprite->source, root_node->sprite, &delta, 0) == NULL) {
            if (!(root_node->sprite->flags & SPRITE_OFFSCREEN)) {
                break;
            }
        }

        root_motion = root_node->position;
        position->x.w.i = root_motion->x.w.i;
        position->y.w.i = root_motion->y.w.i;
        origin_z = root_motion->z.w.i;
        position->z.w.i = origin_z;
        if (!(root_node->sprite->flags & SPRITE_OFFSCREEN)) {
            position->x.w.i += delta.vx;
            position->y.w.i += delta.vy;
            position->z.w.i += delta.vz;
        } else {
            position->z.w.i = origin_z - 64;
        }
        if (!(*ctrl->spell.context & ACTION_SPELL_RELEASED)) {
            break;
        }

        ctrl->saved = *position;
        target_actor = caster->creature.target;
        if (target_actor != NULL) {
            ObjectPosition *target_motion;

            target_position = NODE_HEADER(target_actor)->position;
            target_motion = target_position;

            origin_coord = position->x.w.i;
            delta.vx = __builtin_abs(target_motion->x.w.i - origin_coord);

            delta.vy = __builtin_abs(target_motion->y.w.i - position->y.w.i);

            target_actor = caster->creature.target;
            origin_coord = position->z.w.i;
            delta.vz = __builtin_abs(target_actor->creature.ground_height - origin_coord);

            target_actor = caster->creature.target;
            target_sprite = NODE_HEADER(target_actor)->sprite;
            ctrl->cell_x = target_sprite->tile_x;
            ctrl->cell_y = target_sprite->tile_y;

            ctrl->target.x.v = target_motion->x.v;
            ctrl->target.y.v = target_motion->y.v;
            target_actor = caster->creature.target;
            ground_height = (u16)target_actor->creature.ground_height;
            ctrl->target.z.w.frac = 0;
            ctrl->target.z.w.i = ground_height;

            position->velocity_x.v = (ctrl->target.x.v - position->x.v) / FLIGHT_LINE_TICKS;
            position->velocity_y.v = (ctrl->target.y.v - position->y.v) / FLIGHT_LINE_TICKS;
            position->velocity_z.v = (ctrl->target.z.v - position->z.v) / FLIGHT_LINE_TICKS;
        } else {
            FixedVector3 *destination_xyz;

            index = 0;
            root_sprite = root_node->sprite;
            cell_x = root_sprite->tile_x;
            cell_y = root_sprite->tile_y;
            target_cell_x = cell_x;
            target_cell_y[0] = cell_y;

            do {
                s32 direction;
                s32 direction_2;

                if (is_next_tile_blocked_or_without_floor(tile_origin(cell_x), tile_origin(cell_y),
                                                          caster->creature.ground_height,
                                                          ctrl->direction << DIRECTION_SHIFT) != 0) {
                    break;
                }

                direction = ctrl->direction;
                floor_height = sample_terrain_surface_height(tile_center(cell_x + dir_step_x[direction]),
                                                             tile_center(cell_y + dir_step_y[direction]),
                                                             caster->creature.ground_height - HEIGHT_STEP);
                if (floor_height > TERRAIN_NO_FLOOR) {
                    break;
                }
                if ((s16)(floor_height - caster->creature.ground_height) < -SPELL_ASTRAY_MAX_RISE) {
                    break;
                }

                direction_2 = ctrl->direction;
                index++;
                cell_x += dir_step_x[direction_2];
                cell_y += dir_step_y[direction_2];
                target_cell_x = cell_x;
                target_cell_y[0] = cell_y;
            } while (index < SPELL_ASTRAY_TILE_LIMIT);

            target_position = &ctrl->target;
            destination_xyz = target_position;
            destination_xyz->z.v = 0;
            destination_xyz->y.v = 0;
            ctrl->target.x.v = 0;
            destination_xyz->x.w.i = ((target_cell_x << 16) >> 10) + TILE_SIZE / 2;
            destination_xyz->y.w.i = ((target_cell_y[0] << 16) >> 10) + TILE_SIZE / 2;
            destination_xyz->z.w.i = TERRAIN_FROM_TOP;
            destination_xyz->z.w.i = sample_terrain_surface_height(
                destination_xyz->x.w.i, destination_xyz->y.w.i, TERRAIN_FROM_TOP);
            if (destination_xyz->z.w.i > TERRAIN_NO_FLOOR) {
                destination_xyz->z.w.i = position->z.w.i + 32;
            }

            position->velocity_x.v = (ctrl->target.x.v - position->x.v) / FLIGHT_LINE_TICKS;
            position->velocity_y.v = (ctrl->target.y.v - position->y.v) / FLIGHT_LINE_TICKS;
            position->velocity_z.v = (ctrl->target.z.v - position->z.v) / FLIGHT_LINE_TICKS;
            ctrl->cell_x = target_cell_x;
            ctrl->cell_y = target_cell_y[0];
        }
        ctrl->timer = 0;
        ctrl->spell.phase++;
        break;

    case SPIRAL_SPELL_FLY:
        position->x.v += position->velocity_x.v;
        position->y.v += position->velocity_y.v;
        position->z.v += position->velocity_z.v;
        draw_animated_shaded_lines(ctrl, sprite);
        if (ctrl->timer < FLIGHT_LINE_TICKS) {
            break;
        }
        ctrl->timer = 0;
        ctrl->spell.phase++;
        for (index = 7; index >= 0; index--) {
            ctrl->children[index] = create_expanding_spiral_effect(ctrl, position, index);
        }
        play_sound_if_enabled(AUDIO_PLAY_CD_CUE);
        break;

    case SPIRAL_SPELL_GROW:
        index = 7;
        if (ctrl->timer < 33) {
            break;
        }
        child_update = update_expanding_spiral_sprite;
        ctrl->timer = 0;
        ctrl->spell.phase++;
        for (; index >= 0; index--) {
            if (ctrl->children[index] != NULL) {
                ctrl->children[index]->update_callback = child_update;
            }
        }
        break;

    case SPIRAL_SPELL_FADE:
        if (ctrl->timer < 17) {
            break;
        }
        poison_nearby_actors(ctrl->cell_x, ctrl->cell_y, caster, ctrl->spell.variant);
        ctrl->timer = 0;
        ctrl->spell.phase++;

        for (index = 7; index >= 0; index--) {
            if (ctrl->children[index] != NULL) {
                ctrl->children[index]->flags |= NODE_REMOVE;
                object_removal_flags |= OBJECT_REMOVE_PENDING; /* the first word of object_flag_block, see object_flags.h */
                ctrl->children[index] = NULL;
            }
        }
        break;

    case SPIRAL_SPELL_WAIT_PARTS:
        if (ctrl->child_updates == 0) {
            g_dungeon_status.active_actor = NULL;
            NODE_MARK_REMOVE(ctrl);
        }

    /* fallthrough */
    default:
        break;
    }

    ctrl->child_updates = 0;
}
