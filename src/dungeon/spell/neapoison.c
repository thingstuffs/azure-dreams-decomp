/* Neapoison draws a line to a tile, sends sprites out in up to eight directions and tries to poison nearby actors. */
#include "dungeon/effect/projected_quad_scratch.h"
#include "dungeon/effect/flight_line.h"
#include "dungeon/level/tile_flags.h"
#include "shared/audio_commands.h"
#include "dungeon/actor/spell_resource_ids_data.h"
#include "shared/object_node.h"
#include "shared/record_ptrs.h"
#include "shared/entity.h"
#include "dungeon/spell/neapoison.h"
#include "dungeon/effect.h"
#include "sdk/libgpu.h"
#include "sdk/libgpu_packets.h"
#include "shared/object_flags.h"
#include "shared/sprite_frame_state.h"
#include "dungeon/actor.h"
#include "shared/game_work.h"
#include "dungeon/effect/sprite.h"
#include "dungeon/actor/state.h"
#include "shared/dungeon_height_query.h"
#include "dungeon/level/movement_limits.h"
#include "dungeon/data.h"
#include "dungeon/level/terrain_surface_height_api.h"
void (*const neapoison_entry)(LinkedTargetEffectBody *ctrl, ObjectPosition *motion,
                              SpriteFrameState *render_data) = update_neapoison_spell;

/* Attempts a status effect on compatible, eligible actors within two tiles of the supplied center. */
void apply_status_to_nearby_actors(s32 x, s32 y, ActorRecord *caster, s32 variant_or_duration) {
    ActorRecord *actor = &dungeon_player_actor->actor;
    x = (s16)x;
    y = (s16)y;
    variant_or_duration = ((u8)variant_or_duration >> 2) + 0x10;
    do {
        if (check_entity_interaction_compatibility(caster, actor) != 0) {
            SpriteFrameState *sprite = NODE_HEADER(actor)->sprite;
            if (abs(sprite->tile_x - x) < 3 && abs(sprite->tile_y - y) < 3 && check_actor_targetable(actor) != 0) {
                s32 duration = variant_or_duration + (generate_random_value() & 3);
                s32 chance = POISON_AREA_THRESHOLD;
                if (current_spell_effect_variant == SPELL_VARIANT_MAGIC_BALL) chance = POISON_BYPASS_LUCK;
                try_apply_poison_effect(actor, chance, duration);
            }
        }
        actor = NODE_BODY(actor->creature.next_actor_header);
    } while (actor != &dungeon_player_actor->actor);
}

/* Expands and fades a sprite, restarts at frame 4 after its first completed animation, and removes it
   after the second. */
void fade_sprite_and_replay_once(RisingReplaySpriteBody *body, ObjectPosition *unused_position,
                                 SpriteFrameState *sprite) {
    u16 size;
    u8 brightness;

    body->owner->child_updates++;
    size = sprite->scale_y + 0x400;
    brightness = sprite->color.c.b - 4;
    sprite->scale_x = sprite->scale_y = size;
    sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = brightness;
    advance_sprite_animation_and_textures(sprite);

    if (sprite->flags & SPRITE_ANIM_DONE) {
        if (body->replayed != 0) {
            NODE_MARK_REMOVE(body);
            return;
        } else {
            select_record_entry_and_value(sprite, rising_sprite_entries, 4);
            body->replayed = 1;
        }
    }
}

/* Creates a gray sprite at the source's horizontal coordinates with a randomized vertical offset. */
void spawn_expanding_sprite_above_source(LinkedTargetEffectBody *owner, ObjectPosition *origin) {
    s32 roll;
    /* The sprite and position share one address temporary across the calls. */
    void *sprite_or_position;
    SpriteFrameState *render;
    ObjectPosition *position;
    int neutral_level;
    ObjectNodeHeader *obj;
    RisingReplaySpriteBody *body;

    obj = alloc_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
    if (obj != NULL) {
        body = NODE_BODY(obj);
        body->owner = owner;
        obj->update_callback = fade_sprite_and_replay_once;
        sprite_or_position = obj->sprite;
        render = sprite_or_position;
        body->replayed = 0;
        neutral_level = COLOR_NEUTRAL_LEVEL;
        render->color.c.r = render->color.c.g = render->color.c.b = neutral_level;
        select_record_entry_and_value(render, rising_sprite_entries, 0);
        render->scale_x = render->scale_y = ONE;
        render->clut = CLUT_ID(176, EFFECT_PALETTE_ROW_Y);
        render->tpage_abr |= BLEND_ADD_QUARTER;
        render->flags |= SPRITE_SEMI_TRANS | SPRITE_SET_SEMI_TRANS | SPRITE_OWN_CLUT;
        register_node(obj, project_sprite_chain);
        sprite_or_position = obj->position;
        rand();
        position = sprite_or_position;
        position->x.w.i = origin->x.w.i;
        position->y.w.i = origin->y.w.i;
        roll = rand();
        position->z.w.i = ((u16)origin->z.w.i - 64) - (roll % 16);
    }
}

/* Advances sprite animation, spawns a child at update 10, and removes the effect when its animation
   finishes. */
void animate_and_spawn_expanding_sprite(RadiusDirectionalEffectsBody *body, ObjectPosition *position,
                                        SpriteFrameState *sprite) {
    LinkedTargetEffectBody *linked_object;

    linked_object = body->owner;
    linked_object->child_updates++;
    advance_sprite_animation_and_textures(sprite);
    body->update_count++;
    if (body->update_count == 0xA) {
        spawn_expanding_sprite_above_source(body->owner, position);
    }
    if (sprite->flags & SPRITE_ANIM_DONE) {
        NODE_MARK_REMOVE(body);
    }
}

/* LinkedTargetEffectBody.slots records which directions can still emit Neapoison sprites. */
enum PoisonRayState {
    POISON_RAY_OPEN = 0, /* Check the tile at the next radius and emit a sprite if the floor is clear */
    POISON_RAY_BLOCKED = 1, /* Skip this direction at all larger radii */
};

/* Creates a center sprite or sprites along eight radial tile directions, stopping each direction at
   blocked terrain. */
void create_radius_directional_effects(LinkedTargetEffectBody *owner, ObjectPosition *origin, s16 radius_arg,
                                       u8 *blocked_dirs) {
    s16 target_y;
    s16 target_x;
    s32 source_y;
    s32 source_x;
    s32 direction;
    SpriteFrameState *sprite;
    RadiusDirectionalEffectsBody *body;
    ObjectPosition *position;
    ObjectNodeHeader *effect;
    s16 tile_x;
    s16 tile_y;
    s16 origin_z;

    if (radius_arg == 0) {
        effect = alloc_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
        if (effect != NULL) {
            sprite = effect->sprite;
            effect->update_callback = animate_and_spawn_expanding_sprite;
            body = NODE_BODY(effect);
            body->owner = owner;
            body->update_count = 0;
            sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = COLOR_NEUTRAL_LEVEL;
            select_record_entry_and_value(sprite, countdown_sprite_entries, 0);
            sprite->scale_x = ONE;
            sprite->scale_y = ONE * 3;
            sprite->clut = CLUT_ID(176, EFFECT_PALETTE_ROW_Y);
            sprite->tpage_abr |= BLEND_ADD;
            sprite->flags |= SPRITE_SEMI_TRANS | SPRITE_SET_SEMI_TRANS | SPRITE_OWN_CLUT;
            register_node(effect, project_sprite_chain);
            position = effect->position;
            position->x.w.i = origin->x.w.i;
            position->y.w.i = origin->y.w.i;
            position->z.w.i = origin->z.w.i;
        }
    } else {
        for (direction = 0; direction < DIRECTION_COUNT; direction++) {
            if (blocked_dirs[direction] == POISON_RAY_OPEN) {
                source_x = origin->x.w.i;
                tile_x = (source_x / TILE_SIZE) + (dir_step_x[direction] * radius_arg);
                source_y = origin->y.w.i;
                tile_y = (source_y / TILE_SIZE) + dir_step_y[direction] * radius_arg;
                origin_z = origin->z.w.i;
                target_x = tile_center(tile_x);
                target_y = tile_center(tile_y);
                if (is_position_blocked_or_without_floor(target_x & HALF_TILE_COORD_MASK,
                                                         target_y & HALF_TILE_COORD_MASK, origin_z) != 0) {
                    blocked_dirs[direction] = POISON_RAY_BLOCKED;
                    continue;
                }
                effect = alloc_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
                if (effect != NULL) {
                    sprite = effect->sprite;
                    effect->update_callback = animate_and_spawn_expanding_sprite;
                    body = NODE_BODY(effect);
                    body->owner = owner;
                    body->update_count = 0;
                    sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = 0x40;
                    select_record_entry_and_value(sprite, countdown_sprite_entries, 0);
                    sprite->scale_x = ONE;
                    sprite->scale_y = ONE * 3 / 2;
                    sprite->clut = CLUT_ID(176, EFFECT_PALETTE_ROW_Y);
                    sprite->tpage_abr |= BLEND_ADD;
                    sprite->flags |= SPRITE_SEMI_TRANS | SPRITE_SET_SEMI_TRANS | SPRITE_OWN_CLUT;
                    register_node(effect, project_sprite_chain);
                    position = effect->position;
                    position->x.w.i = target_x;
                    position->y.w.i = target_y;
                    position->z.w.i = origin->z.w.i;
                    position->z.w.i = get_surface_height_at_record(position);
                }
            }
        }
    }
}

/* Draw Neapoison's line. The tip travels to the target, then the tail follows. */
s32 project_and_queue_shaded_line(LinkedTargetEffectBody *line, SpriteFrameState *unused_sprite) {
    ProjectedQuadScratch *scratch = PROJECTED_QUAD_SCRATCH;
    GpuContext *render_ctx = g_game_work.draw_buffer;
    LINE_G2 *packet;
    s32 timer;
    Fixed1616 coord_delta;

    /* Reserve the packet even if its depth later keeps it out of the ordering table. */
    scratch->ordering_table = &render_ctx->orderTag[GPU_ORDER_DEPTH_BASE];
    packet = render_ctx->packetCursor;
    render_ctx->packetCursor = packet + 1;
    setlen(packet, GPU_LINE_G2_LENGTH);
    packet->code = GPU_LINE_G2;

    /* Rebuild the full path from the saved release point and the chosen target. */
    scratch->vertices[LINE_TAIL].vx = line->saved.x.w.i;
    scratch->vertices[LINE_TAIL].vy = line->saved.y.w.i;
    scratch->vertices[LINE_TAIL].vz = line->saved.z.w.i;
    scratch->vertices[LINE_TIP].vx = line->target.x.w.i;
    scratch->vertices[LINE_TIP].vy = line->target.y.w.i;
    scratch->vertices[LINE_TIP].vz = line->target.z.w.i;

    /* The caller advances the spell over 15 ticks. Each end follows its own seven-tick pass. */
    timer = line->timer;
    /* Ticks outside 1 through 15 leave both colors untouched and still project the full path. */
    switch (timer) {
    case FLIGHT_LINE_EXTEND_FIRST ... FLIGHT_LINE_EXTEND_LAST:
        /* Hold the gray tail at the release point while the tip advances. */
        ADVANCE_LINE_ENDPOINT(scratch->vertices, LINE_TIP, line->timer, coord_delta);
        shade_moving_tip(packet, line->timer);
        break;

    case FLIGHT_LINE_FULL:
        /* The tip reached the target on tick 7. Now it turns violet. */
        set_gray_tail(packet);
        set_violet_tip(packet, LINE_VIOLET_RED);
        break;

    case FLIGHT_LINE_RETRACT_FIRST ... FLIGHT_LINE_RETRACT_LAST:
        /* Hold the violet tip at the target until the tail catches up. */
        ADVANCE_LINE_ENDPOINT(scratch->vertices, LINE_TAIL, line->timer, coord_delta);
        shade_moving_tail(packet, line->timer, LINE_VIOLET_RED);
        break;
    }

    queue_flight_line(scratch, packet);
    return 0;
}

/* spell.phase of the spell that gives a status to the actors around a tile. */
enum AreaStatusSpellPhase {
    AREA_STATUS_BEGIN = 0, /* set the ticks */
    AREA_STATUS_AT_CASTER = 1, /* stay at the caster until it lets the spell go, then choose the tile */
    AREA_STATUS_FLY = 2, /* fly to the tile for 15 ticks and draw a line */
    AREA_STATUS_RINGS = 3, /* create rings of effects for 24 ticks */
    AREA_STATUS_APPLY = 4, /* wait 36 ticks, then try to poison the actors around the tile */
    AREA_STATUS_WAIT_PARTS = 5, /* wait until no part was updated, then remove */
};

/* Flies a line to the caster's target or up to 8 tiles ahead, sends out rings there, then tries to poison the actors
 * around that tile. */
void update_neapoison_spell(LinkedTargetEffectBody *ctrl, ObjectPosition *position, SpriteFrameState *sprite) {
    ActorRecord *root;
    s16 effect_tick;
    ObjectPosition *endpoint; /* where the target stands, or the point ahead of the caster */
    ObjectNodeHeader *caster_node;
    SpriteFrameState *found_sprite;
    SpriteFrameState *source_sprite;
    ObjectPosition *caster_motion;

    ActorRecord *target_actor;
    SVECTOR delta;
    s16 final_x;
    s16 final_y;
    s32 step;
    s32 ground_height;
    s16 floor_height;
    s16 cell_x;
    s16 cell_y;
    u16 start_z;
    s32 state;

    state = ctrl->spell.phase;
    root = ctrl->spell.caster;
    ctrl->timer++;
    switch (state) {
    case AREA_STATUS_BEGIN:
        ctrl->timer = 0;
        ctrl->spell.phase++;
        ctrl->direction = FACING_DIRECTION(root->creature.facing);
        for (step = 0; step < DIRECTION_COUNT; step++) {
            ctrl->slots[step] = POISON_RAY_OPEN;
        }
        sprite->color.word = COLOR_NEUTRAL;

    /* fallthrough */
    case AREA_STATUS_AT_CASTER:
        caster_node = NODE_HEADER(root);
        if (get_sprite_attachment_offset(caster_node->sprite->source,
                                         caster_node->sprite, &delta, 0) == NULL &&
            !(caster_node->sprite->flags & SPRITE_OFFSCREEN)) {
            break;
        }

        caster_motion = caster_node->position;
        position->x.w.i = caster_motion->x.w.i;
        position->y.w.i = caster_motion->y.w.i;
        start_z = caster_motion->z.w.i;
        position->z.w.i = start_z;
        if (!(caster_node->sprite->flags & SPRITE_OFFSCREEN)) {
            position->x.w.i += delta.vx;
            position->y.w.i += delta.vy;
            position->z.w.i += delta.vz;
        } else {
            position->z.w.i = start_z - 64;
        }
        if (!(*ctrl->spell.context & ACTION_SPELL_RELEASED)) {
            break;
        }

        ctrl->saved = *position;
        target_actor = root->creature.target;
        if (target_actor != NULL) {
            endpoint = NODE_HEADER(target_actor)->position;

            /* The orbit spells use this range for timing. This spell always takes 15 ticks. */
            delta.vx = abs(endpoint->x.w.i - position->x.w.i);
            delta.vy = abs(endpoint->y.w.i - position->y.w.i);
            target_actor = root->creature.target;
            delta.vz = abs(target_actor->creature.ground_height - position->z.w.i);

            target_actor = root->creature.target;
            found_sprite = NODE_HEADER(target_actor)->sprite;
            ctrl->cell_x = found_sprite->tile_x;
            ctrl->cell_y = found_sprite->tile_y;

            ctrl->target.x.v = endpoint->x.v;
            ctrl->target.y.v = endpoint->y.v;
            target_actor = root->creature.target;
            ground_height = (u16)target_actor->creature.ground_height;
            ctrl->target.z.w.frac = 0;
            ctrl->target.z.w.i = ground_height;

            position->velocity_x.v = (ctrl->target.x.v - position->x.v) / FLIGHT_LINE_TICKS;
            position->velocity_y.v = (ctrl->target.y.v - position->y.v) / FLIGHT_LINE_TICKS;
            position->velocity_z.v = (ctrl->target.z.v - position->z.v) / FLIGHT_LINE_TICKS;
        } else {
            step = 0;
            source_sprite = caster_node->sprite;
            cell_x = source_sprite->tile_x;
            cell_y = source_sprite->tile_y;
            final_x = cell_x;
            final_y = cell_y;

            do {
                s32 direction;
                s32 direction_2;

                if (is_next_tile_blocked_or_without_floor(tile_origin(cell_x), tile_origin(cell_y),
                                                          root->creature.ground_height,
                                                          ctrl->direction << DIRECTION_SHIFT) != 0) {
                    break;
                }

                direction = ctrl->direction;
                floor_height = sample_terrain_surface_height(tile_center(cell_x + dir_step_x[direction]),
                                                             tile_center(cell_y + dir_step_y[direction]),
                                                             root->creature.ground_height - HEIGHT_STEP);
                if (floor_height > TERRAIN_NO_FLOOR) {
                    break;
                }
                if ((s16)(floor_height - root->creature.ground_height) < -SPELL_ASTRAY_MAX_RISE) {
                    break;
                }

                direction_2 = ctrl->direction;
                step++;
                cell_x += dir_step_x[direction_2];
                cell_y += dir_step_y[direction_2];
                final_x = cell_x;
                final_y = cell_y;
            } while (step < SPELL_ASTRAY_TILE_LIMIT);

            endpoint = &ctrl->target;

            endpoint->z.v = 0;
            endpoint->y.v = 0;
            endpoint->x.v = 0;
            endpoint->x.w.i = tile_center(final_x);
            endpoint->y.w.i = tile_center(final_y);
            endpoint->z.w.i = TERRAIN_FROM_TOP;
            endpoint->z.w.i = sample_terrain_surface_height(endpoint->x.w.i, endpoint->y.w.i, TERRAIN_FROM_TOP);
            if (endpoint->z.w.i > TERRAIN_NO_FLOOR) {
                endpoint->z.w.i = position->z.w.i + 32;
            }

            position->velocity_x.v = (ctrl->target.x.v - position->x.v) / FLIGHT_LINE_TICKS;
            position->velocity_y.v = (ctrl->target.y.v - position->y.v) / FLIGHT_LINE_TICKS;
            position->velocity_z.v = (ctrl->target.z.v - position->z.v) / FLIGHT_LINE_TICKS;
            ctrl->cell_x = final_x;
            ctrl->cell_y = final_y;
        }
        ctrl->timer = 0;
        ctrl->spell.phase++;
        play_sound_if_enabled(AUDIO_PLAY_CD_CUE);
        break;

    case AREA_STATUS_FLY:
        position->x.v += position->velocity_x.v;
        position->y.v += position->velocity_y.v;
        position->z.v += position->velocity_z.v;
        project_and_queue_shaded_line(ctrl, sprite);
        if (ctrl->timer < FLIGHT_LINE_TICKS) {
            break;
        }
        ctrl->timer = 0;
        ctrl->spell.phase++;
        create_radius_directional_effects(ctrl, position, 0, &ctrl->slots[0]);
        break;

    case AREA_STATUS_RINGS:
        effect_tick = (u16)ctrl->timer;
        if ((effect_tick & 7) == 0) {
            create_radius_directional_effects(ctrl, position, effect_tick >> 3, &ctrl->slots[0]);
        }
        if (ctrl->timer < 24) {
            break;
        }
        ctrl->timer = 0;
        ctrl->spell.phase++;
        break;

    case AREA_STATUS_APPLY:
        if (ctrl->timer < 36) {
            break;
        }
        apply_status_to_nearby_actors(ctrl->cell_x, ctrl->cell_y, root, ctrl->spell.variant);
        ctrl->timer = 0;
        ctrl->spell.phase++;
        break;

    case AREA_STATUS_WAIT_PARTS:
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
