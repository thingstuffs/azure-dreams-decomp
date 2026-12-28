#include "engine/graphics/sprite_animation.h"
#include "dungeon/level/monster_spawn.h"
#include "dungeon/effect.h"
#include "dungeon/effect/screen.h"
#include "dungeon/data.h"
#include "shared/dungeon_height_query.h"
#include "dungeon/effect_callbacks_api.h"
#include "shared/gpu_packets.h"
#include "dungeon/actor.h"
#include "shared/actor_property_flags.h"
#include "sdk/libgte.h"
#include "shared/actor_status_ids.h"
#include "shared/actor_status_flags.h"
#include "dungeon/actor/state_ids.h"
#include "shared/item_ids.h"
#include "dungeon/effect/trap.h"
#include "dungeon/effect/screen/menu.h"
#include "modules/trap_effects_candidate.h"
#include "shared/object_node.h"
#include "common.h"
#include "dungeon/level/experience_data.h"
#include "dungeon/entity_spawn_variant_data.h"
#include "dungeon/item/monster_resource_slots_g00325.h"
#include "shared/slus_callbacks.h"
#include "shared/dungeon_status.h"
#include "dungeon/item.h"
#include "dungeon/player.h"
#include "dungeon/system.h"
#include "engine/audio.h"
#include "engine/scene.h"
#include "dungeon/actor/effect.h"
#include "dungeon/menu.h"
#include "dungeon/system/random_range.h"
#include "dungeon/player/object.h"
#include "engine/graphics.h"
#include "dungeon/level.h"
#include "dungeon/actor/object.h"
#include "dungeon/actor/state.h"
#include "sdk/libc.h"
#include "engine/entity.h"
#include "dungeon/item/message.h"
#include "shared/dungeon_image_buffer.h"
#include "slus.h"
#include "shared/entity.h"
#include "shared/record_ptrs.h"
#include "shared/game_work.h"
#include "shared/object_flags.h"
#include "dungeon/actor/status.h"
#include "dungeon/actor/movement_overlap_wait_g00334.h"
#include "shared/dungeon_item_entries.h"
#include "dungeon/level/generation_cell.h"
#include "dungeon/level/tile.h"
#include "shared/entity_height_offsets.h"
#include "shared/dir_step.h"
#include "shared/dungeon_floor.h"
#include "shared/tile_object.h"
#include "dungeon/level/floor_flags.h"
#include "dungeon/level/movement_limits.h"
#include "shared/monster_ids.h"
#include "engine/node.h"
#include "dungeon/level/terrain_surface_height_api.h"
#include "dungeon/system/random.h"

struct Dst;
struct Elem;




/* Creates the Go Up trap effect at the tile center, holds its owner still and counts a pending action. Returns NULL
 * if none is free. */
ObjectNodeHeader *create_go_up_trap_effect(s16 tile_x, u16 tile_y, s16 height, struct ActorRecord *owner) {
    u16 saved_tile_x = tile_x;
    SpriteFrameState *sprite;
    ObjectNodeHeader *effect;
    TrapOwnedTimedEffectBody *body;
    ObjectPosition *position;
    u32 tile_x_low;
    u32 tile_y_low;

    effect = allocate_flagged_object_node(NODE_SPRITE);
    if (effect != 0) {
        effect->update_callback = advance_go_up_trap_sequence;
        register_node(effect, project_sprite_chain);
        position = effect->position;
        tile_x_low = saved_tile_x;
        position->x.w.i = tile_center(tile_x_low);
        tile_y_low = tile_y & 0xFFFFU;
        position->y.w.i = tile_center(tile_y_low);
        position->z.w.i = height;
        sprite = effect->sprite;
        sprite->color.word = COLOR_NEUTRAL;
        sprite->scale_x = sprite->scale_y = ONE;
        select_record_entry_and_value(sprite, owned_tile_center_sprite_sources, 0);
        body = NODE_BODY(effect);
        body->owner = owner;
        owner->creature.property_flags |= ACTOR_MOTION_HELD;
        play_sound_if_enabled(0x614);
        g_dungeon_status.activity_counts.parts.pending_action_count++;
    }
    return effect;
}


/* Springs the Go Up trap on the player or a monster by a luck roll; other party members are spared. Returns 0 if no
 * effect was free. */
s32 spring_go_up_trap(ActorRecord *entity)
{
    SpriteFrameState *parent;
    ObjectNodeHeader *action_result;
    s32 roll;
    s32 divisor;
    s32 random_value;

    if (entity->creature.species != 0) {
        if (entity->creature.property_flags & ACTOR_PARTY_MEMBER) {
            roll = 1;
            return roll;
        }
    }
    if (trap_always_works == 0) {
        random_value = (u16)generate_random_value();
        if (entity->creature.luck != 0) {
            divisor = random_value % entity->creature.luck;
            goto value_ready2;
        }
    }
    roll = 0;
    goto value_ready;
value_ready2:
    roll = divisor;
value_ready:

    if (roll < 0x30) {
        parent = NODE_HEADER(entity)->sprite;
        action_result = create_go_up_trap_effect(parent->tile_x,
                               parent->tile_y,
                               entity->creature.ground_height, entity);
        if (action_result != 0) {
            if (entity->creature.species == 0) {
                clear_player_linked_action_flags();
                display_message_after_actor_name(entity, go_up_trap_text);
            }
        }
    } else {
        if (entity->creature.species == 0) {
            display_trap_did_not_work_message();
        }
        return 1;
    }
    return action_result != 0;
}


/* Turns the view upside down for the reversal trap and turns it back once the player has acted and reversal has worn
 * off. */
void advance_reversal_trap_view(s16 *transition) {
    GameView *state = &g_game_work.view;
    s16 phase = transition[1];

    switch (phase) {
    case 0:
        state->view_rotation_offset.vz = state->view_rotation_offset.vz + (0x800 - state->view_rotation_offset.vz) / transition[2];
        {
            u16 frames_left = transition[2] - 1;
            transition[2] = frames_left;
            if ((s16)frames_left > 0) {
                return;
            }
            transition[1]++;
            state->view_rotation_offset.vz = -0x800;
            g_dungeon_status.activity_counts.parts.pending_action_count--;
            display_formatted_context_message(z_transition_flip_text);
        }
        return;

    case 1:
        if ((g_dungeon_status.flags & TURN_PLAYER_ACTED) &&
            (get_entity_effect_value(&dungeon_player_actor->creature, STATUS_REVERSAL) == 0)) {
            transition[2] = 0x10;
            transition[1]++;
            g_dungeon_status.activity_counts.parts.pending_action_count++;
            start_camera_shake(0x10, 8);
            play_sound_if_enabled(AUDIO_VIEW_SHAKE);
        }
        return;

    case 2:
        state->view_rotation_offset.vz = state->view_rotation_offset.vz + (0 - state->view_rotation_offset.vz) / transition[2];
        {
            u16 frames_left = transition[2] - 1;
            transition[2] = frames_left;
            if ((s16)frames_left <= 0) {
                DungeonGlobalStatus *settings = &g_dungeon_status;
                u8 *message = z_transition_end_text;
                settings->activity_counts.parts.pending_action_count--;
                state->view_rotation_offset.vz = 0;
                display_formatted_context_message(message);
                NODE_HEADER(transition)->flags |= NODE_REMOVE;
                object_flag_block.flags = object_flag_block.flags | OBJECT_REMOVE_PENDING;
            }
        }

        break;
    }
}


/* Springs the Reversal trap: only the player gets the status, with a view shake, or a message that it is already
 * active. */
s32 spring_reversal_trap(ActorRecord *entity)
{
    ObjectNodeHeader *effect;
    s16 status;
    s32 effect_id;

    if (entity == dungeon_player_actor) {
        if (has_enough_available_nodes(1) == 0) {
            return 0;
        }
        status = get_entity_effect_value(&entity->creature, STATUS_REVERSAL);
        if (status == 0) {
            if (set_or_clear_actor_status_slot(entity, STATUS_REVERSAL, 0x10) >= 0) {
                s16 *transition;

                effect = allocate_flagged_object_node(NODE_SPRITE);
                effect_id = 0x10;
                effect->update_callback = advance_reversal_trap_view;
                transition = NODE_BODY(effect);
                transition[2] = effect_id;
                g_dungeon_status.activity_counts.parts.pending_action_count++;
                start_camera_shake(effect_id, 8);
                play_sound_if_enabled(AUDIO_VIEW_SHAKE);
                return 1;
            }
        } else {
            display_formatted_context_message(&z_transition_already_active_text);
        }
    }
    return 1;
}

/* Springs the slow trap: by a luck roll lowers the actor's speed, with a burst and sound if it is on screen. Returns
 * 1. */
s32 spring_slow_trap(ActorRecord *entity)
{
    u8 notify_failure = 0;
    s32 random_value;
    s16 roll_or_failure;
    SpriteFrameState *parent;
    u8 *luck = &entity->creature.luck;

    if (!trap_always_works &&
        (random_value = generate_random_value() & 0xffff,
         *luck)) {
        s32 remainder;

        remainder = random_value % luck[0];
        roll_or_failure = remainder;
    } else {
        roll_or_failure = 0;
    }
    if (roll_or_failure < 0x30 && set_or_clear_actor_status_slot(entity, STATUS_SPEED, -0x10) >= 0) {
        parent = NODE_HEADER(entity)->sprite;
        if (!(parent->flags & SPRITE_OFFSCREEN)) {
            spawn_randomized_particle_burst(tile_origin(parent->tile_x) | TILE_SIZE / 2,
                          tile_origin(parent->tile_y) | TILE_SIZE / 2,
                          entity->creature.ground_height, 0x202020, BLEND_SUBTRACT, 0);
            play_sound_if_enabled(AUDIO_HARM);
        }
        if (entity->creature.property_flags & ACTOR_PARTY_MEMBER) {
            display_message_after_actor_name(entity, slow_trap_text);
        }
    } else {
        roll_or_failure = entity->creature.species == 0;
        notify_failure = roll_or_failure;
    }
    roll_or_failure = notify_failure;
    if (roll_or_failure) {
        display_trap_did_not_work_message();
    }
    return 1;
}


/* Warps the actor at random unless its luck saves it. Returns -1 after a warp, 0 after a forced one and 1 if it
 * failed. */
s32 spring_warp_trap(ActorRecord *entity) {
    s16 roll;
    s32 random_value;
    s32 remainder;
    s16 outcome;
    s32 feedback_kind;
    s32 feedback_or_result;

    outcome = 0;
    if (trap_always_works == 0) {
        random_value = generate_random_value() & 0xFFFF;
        if (entity->creature.luck != 0) {
            roll = entity->creature.luck;
            remainder = random_value % roll;
            roll = remainder;
        } else {
            roll = 0;
        }
    } else {
        roll = 0;
    }
    if (roll < 0x40) {
        begin_actor_random_warp(entity, NODE_HEADER(entity)->position,
            NODE_HEADER(entity)->sprite, entity);
        play_sound_if_enabled(AUDIO_TELEPORT);
        if (trap_always_works != 0) {
            outcome = -1;
        }
        feedback_kind = entity->creature.species == 0;
    } else {
        outcome = 1;
        feedback_kind = (entity->creature.species == 0) * 2;
    }
    feedback_or_result = feedback_kind;
    if (feedback_or_result != 0) {
        if (feedback_or_result == 1) {
            display_message_after_actor_name(entity, warp_trap_text);
        } else {
            display_trap_did_not_work_message();
        }
    }
    if (outcome < 0) {
        return 0;
    }
    if (outcome != 0) {
        feedback_or_result = 1;
    } else {
        feedback_or_result = -1;
    }
    return feedback_or_result;
}

/* Springs the chaos trap: tries to confuse the actor for 16 status updates, with a better chance while
 * trap_always_works is set, and shows a burst with a sound on a visible success. */
s32 spring_chaos_trap(ActorRecord *actor) {
    s32 amount = 0x40;
    SpriteFrameState *entry;

    if (trap_always_works != 0) {
        amount = 0x400;
    }
    if (try_apply_confusion_status(actor, amount, 0x10) == 0) {
        if (actor->creature.species == 0) {
            display_trap_did_not_work_message();
            return 1;
        }
        return 1;
    }
    entry = NODE_HEADER(actor)->sprite;
    if (!(entry->flags & SPRITE_OFFSCREEN)) {
        spawn_randomized_particle_burst(tile_origin(entry->tile_x) | TILE_SIZE / 2,
                      tile_origin(entry->tile_y) | TILE_SIZE / 2,
                      actor->creature.ground_height, 0x802020, BLEND_ADD, 0);
        play_sound_if_enabled(AUDIO_CONFUSED);
    }
    return 1;
}

/* Moves a bomb blast one tile: hits the actor there, sets off another bomb, else destroys the floor object, and
 * destroys items. */
void advance_bomb_trap_ray_damage(FivePartTargetEffectBody *effect)
{
    ActorRecord *target;
    s16 entry_index;

    effect->x = effect->x + dir_step_x[effect->direction];
    effect->y = effect->y + dir_step_y[effect->direction];
    target = find_object_near_tile_height(effect->x, effect->y, effect->z);
    if (target) {
        apply_attack_power_and_element_effects(target, 6, dungeon_player_actor->creature.level, ACTOR_ELEMENT_FIRE | HIT_NOT_REFLECTED,
                      effect->direction << DIRECTION_SHIFT, 0, 3);
    }
    entry_index = find_entry_at_tile_coordinates(effect->x, effect->y, effect->z);
    if (entry_index >= 0) {
        if (floor_objects[entry_index].subtype == TRAP_ID_BOMB) {
            spring_bomb_trap(0, entry_index);
        } else {
            CLEAR_ITEM_ENTRY(&floor_objects[entry_index]);
        }
    }
    entry_index = find_floor_item_at_tile_and_height(effect->x, effect->y, effect->z);
    if (entry_index >= 0) {
        CLEAR_ITEM_ENTRY(&dungeon_ground_items[entry_index]);
    }
    effect->ticks_remaining--;
    if (!effect->ticks_remaining) {
        NODE_MARK_REMOVE(effect);
    }
}

/* Updates directional motion, emits paired effects, and marks completion when the timer expires. */
void update_bomb_trap_ray(DirectionalTrapBody *effect, ObjectPosition *position) {
    position->velocity_x.w.i = (position->velocity_x.w.i + (rcos(effect->direction)
        >> 6));
    position->velocity_y.w.i = (position->velocity_y.w.i + (rsin(effect->direction)
        >> 6));
    if (effect->paired_segment == 0) {
        create_bomb_trap_ray((u16) position->x.w.i >> TILE_SHIFT, (u16) position->y.w.i >> TILE_SHIFT, position->z.w.i,
            effect->direction, 0, 1);
        create_bomb_trap_ray((u16) position->x.w.i >> TILE_SHIFT, (u16) position->y.w.i >> TILE_SHIFT, position->z.w.i,
            effect->direction, 1, 1);
    }
    effect->ticks_left--;
    if (effect->ticks_left <= 0) {
        NODE_MARK_REMOVE(effect);
    }
}


/* Create a dungeon object at the tile center and initialize its rendering settings. */
void *create_bomb_trap_ray(s16 tile_x, s16 tile_y, s16 z, s16 tail_value, s16 render_mode, u16 tail_config)
{
    ObjectNodeHeader *obj;
    ObjectPosition *vertex;
    DirectionalTrapBody *effect;
    SpriteFrameState *packet;
    s16 world_x;
    s16 world_y;
    s16 saved_render_mode;
    obj = allocate_flagged_object_node(NODE_SPRITE | NODE_EVICTABLE);
    saved_render_mode = render_mode;
    if (obj != 0) {
        obj->update_callback = update_bomb_trap_ray;
        register_node(obj, draw_linked_segment_aligned_quads);
        world_x = tile_center(tile_x);
        vertex = obj->position;
        vertex->x.w.i = world_x;
        vertex->velocity_x.w.i = world_x;
        world_y = tile_center(tile_y);
        vertex->y.w.i = world_y;
        vertex->velocity_y.w.i = world_y;
        vertex->z.w.i = z;
        vertex->velocity_z.w.i = z;
        packet = obj->sprite;
        packet->color.word = COLOR_NEUTRAL;
        packet->source = tile_effect_quad_source;
        packet->flags = packet->flags | (SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS);
        if (render_mode != 0) {
            packet->scale_y = ONE;
        }
        else {
            packet->scale_y = ONE / 4;
        }
        packet->scale_x = packet->scale_y;
        if (saved_render_mode == 0) {
            packet->tpage_abr = BLEND_ADD;
        }
        else {
            packet->tpage_abr = BLEND_ADD_QUARTER;
        }
        packet->depth_bias = 0x20;
        effect = NODE_BODY(obj);
        effect->direction = tail_value;
        effect->ticks_left = 8;
        effect->paired_segment = tail_config;
    }
    return obj;
}

/* Fade the color toward 0xE0, then to black, and flag completion. */
void update_bomb_trap_flash(TrapFadeWork *fade, ObjectPosition *unused_position, SpriteFrameState *sprite) {
    s16 steps;
    s32 blue_step;
    u8 blue;
    u8 red;
    u8 green;

    if (fade->phase == 0) {
        red = sprite->color.c.r;
        sprite->color.c.r = red + ((0xE0 - red) / fade->frames_left);
        green = sprite->color.c.g;
        steps = fade->frames_left;
        blue = sprite->color.c.b;
        sprite->color.c.g = green + ((0xE0 - green) / steps);
        blue_step = (0xE0 - blue) / fade->frames_left;
        sprite->color.c.b = blue + blue_step;
        fade->frames_left--;
        if (fade->frames_left <= 0) {
            fade->frames_left = 0x10;
            fade->phase++;
            return;
        }
    } else {
        sprite->color.c.r = sprite->color.c.r - (sprite->color.c.r / fade->frames_left);
        sprite->color.c.g = sprite->color.c.g - (sprite->color.c.g / fade->frames_left);
        sprite->color.c.b = sprite->color.c.b - (sprite->color.c.b / fade->frames_left);
        fade->frames_left--;
        if (fade->frames_left <= 0) {
            NODE_MARK_REMOVE(fade);
        }
    }
}

/* Create an object at grid coordinates and initialize its display and tail data. */
ObjectNodeHeader *create_bomb_trap_flash(s16 grid_x, s16 grid_y, s16 z, s16 angle, s16 size_mode) {
    ObjectNodeHeader *obj;
    TrapFadeWork *tail;
    ObjectPosition *coords;
    SpriteFrameState *desc;

    obj = allocate_flagged_object_node(NODE_SPRITE);
    if (obj != 0) {
        obj->update_callback = update_bomb_trap_flash;
        register_node(obj, draw_linked_sprites_clipped);
        coords = obj->position;
        coords->x.w.i = tile_center(grid_x);
        coords->y.w.i = tile_center(grid_y);
        coords->z.w.i = z;
        desc = obj->sprite;
        desc->source = tile_effect_quad_source;
        desc->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
        desc->scale_y = size_mode != 0 ? 0x6000 : 0x3000;
        desc->scale_x = desc->scale_y;
        desc->tpage_abr = size_mode != 0 ? BLEND_ADD_QUARTER : BLEND_ADD;
        desc->depth_bias = 0x20;
        tail = NODE_BODY(obj);
        tail->angle = angle;
        tail->frames_left = 4;
        tail->size_mode = size_mode;
    }
    return obj;
}

/* Decrements the record countdown and marks completion when it reaches zero. */
void tick_bomb_trap_duration(FivePartTargetEffectBody *effect) {
    effect->ticks_remaining--;
    if (!(effect->ticks_remaining & 0xFF)) {
        g_dungeon_status.activity_counts.parts.pending_action_count--;
        NODE_MARK_REMOVE(effect);
    }
}


/* Creates a five-part effect at the given position and applies its target effect. */
void create_bomb_trap_explosion(u16 x, u16 y, s16 z) {
    s32 direction;
    s32 first_angle;
    s32 base_angle;
    s32 angle;
    ActorRecord *target;
    s32 part_index;
    u16 part_x;
    u16 part_y;
    u16 part_z;
    FivePartTargetEffectRecord *effect;
    FivePartTargetEffectRecord *part;

    effect = initialize_scene_object_in_buffer(0, &dungeon_resource_buffer.trap_nodes[bomb_trap_explosion_index * BOMB_TRAP_NODES], 0xA);
    effect->callback = tick_bomb_trap_duration;
    effect->body.x = x;
    effect->body.y = y;
    effect->body.z = z;
    effect->body.ticks_remaining = 8;
    g_dungeon_status.activity_counts.parts.pending_action_count++;
    for (part_index = 3; part_index >= 0; part_index--) {
        part = initialize_scene_object_in_buffer(0, &dungeon_resource_buffer.trap_nodes[bomb_trap_explosion_index * BOMB_TRAP_NODES + part_index + 1], 0xA);
        part->callback = advance_bomb_trap_ray_damage;
        part_x = effect->body.x;
        direction = part_index * 2;
        part->body.x = part_x;
        part_y = effect->body.y;
        part->body.y = part_y;
        part_z = effect->body.z;
        part->body.ticks_remaining = 8;
        part->body.direction = direction;
        part->body.z = part_z;
    }
    base_angle = (part_index << 0x1A) >> 0x10;
    create_bomb_trap_flash(effect->body.x, effect->body.y, effect->body.z, base_angle, 0);
    create_bomb_trap_flash(effect->body.x, effect->body.y, effect->body.z, base_angle, 1);
    for (part_index = 3; part_index >= 0; part_index--) {
        angle = (part_index << 0x1A) >> 0x10;
        first_angle = angle;
        create_bomb_trap_ray(effect->body.x, effect->body.y, effect->body.z, first_angle, 0, 0);
        create_bomb_trap_ray(effect->body.x, effect->body.y, effect->body.z, angle, 1, 1);
    }
    target = find_object_near_tile_height(effect->body.x, effect->body.y, effect->body.z);
    if (target != 0) {
        apply_attack_power_and_element_effects(target, 0xC, dungeon_player_actor->creature.level, ACTOR_ELEMENT_FIRE | HIT_NOT_REFLECTED, 0x400, 0, 3);
    }
}



/* Explodes the bomb in a floor slot: for an actor after a luck roll, with no actor (chain blast) only if it is still
 * hidden. Returns 1. */
s32 spring_bomb_trap(ActorRecord *actor, s16 slot)
{
    GpuRectBuffer stack_args;
    s16 value;
    s32 random;
    s32 index;
    s32 field;
    s8 count;
    s32 flags;
    DungeonItemEntry *map_base;
    DungeonFloorObjectPosition *item_base;
    DungeonItemEntry *entry;
    DungeonFloorObjectPosition *item;
    DungeonFloorObjectPosition *item_2;
    u8 *countp;
    s32 tail_index;
    DungeonFloorObjectPosition *tail_base;
    s32 *color;

    if (actor == 0) {
        map_base = floor_objects;
        index = slot;
        entry = index + map_base;
        flags = entry->flags;
        if (flags & TRAP_HIDDEN) {
            value = flags & ~TRAP_HIDDEN;
            item_base = dungeon_floor_object_positions;
            entry->flags = value;
            item = &item_base[index];
            countp = &bomb_trap_explosion_index;
            field = item->flags;
            count = *countp;
            field &= (0xFFFF & ~SPRITE_ANIM_PAUSED);
            count++;
            item->flags = field;
            *countp = count;
        } else {
            return 1;
        }
    } else {
        if (trap_always_works != 0) {
            value = 0;
        } else {
            random = generate_random_value() & 0xFFFF;
            if (actor->creature.luck != 0) {
                value = random % actor->creature.luck;
            } else {
                value = 0;
            }
        }

        if (value >= 0x40) {
            display_trap_did_not_work_message();
            value = 1;
            return value;
        }

        color = &dungeon_ellipse_parameters.center_color.word;
        *color = 0x00202080;
        stack_args.words[0] = RECT_WORD(0x340, 0x100);
        stack_args.words[1] = RECT_WORD(0x20, 0x20);
        draw_textured_ellipse(&dungeon_ellipse_parameters, &stack_args, 1, 0);
        bomb_trap_explosion_index = 0;
    }

    tail_base = dungeon_floor_object_positions;
    tail_index = slot;
    item_2 = &tail_base[tail_index];
    create_bomb_trap_explosion(item_2->x, item_2->y, item_2->ground_height);
    play_sound_if_enabled(0x817);
    return 1;
}





/* Drops the slam trap's object on the actor, damages it on impact, then bounces, wobbles and fades the object away. */
void update_slam_trap_object(BouncingTrapEffectBody *effect, ObjectPosition *motion, SpriteFrameState *sprite)
{
    u16 ticks_or_angle;

    if (effect->phase == 0) {
        motion->velocity_z.v += WORLD_UNITS(2);

        effect->ticks_left--;
        if (effect->ticks_left == 0) {
            play_sound_if_enabled(0x701);
        }

        if (effect->impact_z < motion->z.w.i) {
            apply_attack_power_and_element_effects(effect->target, 10,
                          dungeon_player_actor->creature.level, HIT_NOT_REFLECTED,
                          (effect->hit_direction << 25) >> 16, 0, 2);

            motion->velocity_z.v = -motion->velocity_z.v;
            motion->velocity_x.v =
                rcos(g_game_work.view.camera_rotation.parts.viewAngle) << 8;
            motion->velocity_y.v =
                rsin(g_game_work.view.camera_rotation.parts.viewAngle) << 8;

            sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
            effect->ticks_left = 12;
            effect->phase++;
        }
    } else {
        u16 angle;

        motion->velocity_z.v += WORLD_UNITS(8);
        angle = sprite->angle_z;
        angle += (ANGLE_QUARTER_TURN - angle) / effect->ticks_left;
        sprite->angle_z = angle;

        {
            s32 wobble_angle;

            ticks_or_angle = effect->ticks_left;
            wobble_angle = sprite->angle_z;
            if (ticks_or_angle & 1) {
                ticks_or_angle = wobble_angle + 0x100;
            } else {
                ticks_or_angle = wobble_angle - 0x100;
            }
            sprite->angle_z = ticks_or_angle;
        }

        sprite->color.c.r -=
            sprite->color.c.r / effect->ticks_left;
        sprite->color.c.g -=
            sprite->color.c.g / effect->ticks_left;
        sprite->color.c.b -=
            sprite->color.c.b / effect->ticks_left;

        effect->ticks_left--;
        if (effect->ticks_left == 0) {
            g_dungeon_status.activity_counts.parts.pending_action_count--;
            NODE_MARK_REMOVE(effect);
        }
    }

    motion->x.v += motion->velocity_x.v;
    motion->y.v += motion->velocity_y.v;
    motion->z.v += motion->velocity_z.v;
}






/* Springs the slam trap by a luck roll, dropping its object onto the actor. Returns 0 only if no object node is
 * free. */
s32 spring_slam_trap(ActorRecord *actor)
{
    s32 random;
    s16 roll;
    s32 tile_x;
    ObjectNodeHeader *effect;
    ObjectPosition *quad;
    BouncingTrapEffectBody *effect_state;
    SpriteFrameState *sprite;
    SpriteFrameState *map;
    void *texture;
    s32 color;
    s32 variant;
    u32 height_offset;
    s32 height_delta;
    void *init_effect;

    if (trap_always_works == 0) {
        random = generate_random_value() & 0xFFFF;
        if (actor->creature.luck != 0) {
            roll = random % actor->creature.luck;
        } else {
            roll = 0;
        }
    } else {
        roll = 0;
    }

    if (roll < 0x30) {
        effect = allocate_flagged_object_node(NODE_SPRITE);
        if (effect != NULL) {
            init_effect = effect;
            effect->update_callback = update_slam_trap_object;
            register_node(init_effect, project_sprite_chain);

            map = NODE_HEADER(actor)->sprite;
            tile_x = map->tile_x;
            quad = effect->position;
            quad->x.w.i = tile_center(tile_x);
            quad->y.w.i = tile_center(map->tile_y);
            quad->z.w.i = actor->creature.ground_height - 0x200;

            sprite = effect->sprite;
            sprite->scale_x = sprite->scale_y = ONE;
            color = COLOR_NEUTRAL;
            sprite->color.word = color;

            variant = rand();
            if (variant & 3) {
                texture = bouncing_effect_common_source;
            } else {
                texture = bouncing_effect_rare_source;
            }
            sprite->source = texture;
            sprite->tpage_abr = BLEND_ADD;

            height_offset = entity_height_offsets[actor->creature.species];
            effect_state = NODE_BODY(effect);
            height_delta = (u16)actor->creature.ground_height - height_offset;
            effect_state->impact_z = height_delta;
            effect_state->target = actor;
            effect_state->ticks_left = 0xC;

            g_dungeon_status.activity_counts.parts.pending_action_count++;
            play_sound_if_enabled(0x50D);
        }
    } else {
        if (actor->creature.species == 0) {
            display_trap_did_not_work_message();
        }
        return 1;
    }
    return effect != NULL;
}


/* Springs the sleep trap: rolls to put the actor to sleep, with a message, and a burst and sound if it is on screen.
 * Returns 1. */
s32 spring_sleep_trap(ActorRecord *actor) {
    s32 chance;
    SpriteFrameState *sprite;

    chance = 0x40;
    if (trap_always_works != 0) {
        chance = 0x400;
    }
    if (roll_sleep_effect(actor, chance, 0x10) == 0) {
        if (actor->creature.species == 0) {
            display_trap_did_not_work_message();
            return 1;
        }
        return 1;
    }
    display_message_after_actor_name(actor, sleep_trap_text);
    if (actor->creature.species == 0) {
        show_hud_status_label(sleep_status_label);
    }
    sprite = NODE_HEADER(actor)->sprite;
    if (!(sprite->flags & SPRITE_OFFSCREEN)) {
        spawn_randomized_particle_burst(tile_origin(sprite->tile_x) | TILE_SIZE / 2,
                      tile_origin(sprite->tile_y) | TILE_SIZE / 2,
                      actor->creature.ground_height, 0x808080, BLEND_ADD, 0);
        play_sound_if_enabled(AUDIO_FALL_ASLEEP);
    }
    return 1;
}




/* Springs the blinder trap: rolls to blind the actor, with a message, and a burst and sound if it is on screen.
 * Returns 1. */
s32 spring_blinder_trap(ActorRecord *actor) {
    s32 check_mask;
    SpriteFrameState *entity;

    check_mask = 0x40;
    if (trap_always_works != 0) {
        check_mask = 0x400;
    }
    if (roll_blind_effect(actor, check_mask, 0x10) == 0) {
        if (actor->creature.species == 0) {
            display_trap_did_not_work_message();
            return 1;
        }
        return 1;
    }
    display_message_after_actor_name(actor, blinder_trap_text);
    if (actor->creature.species == 0) {
        show_hud_status_label(blind_status_label);
    }
    entity = NODE_HEADER(actor)->sprite;
    if (!(entity->flags & SPRITE_OFFSCREEN)) {
        spawn_randomized_particle_burst(tile_origin(entity->tile_x) | TILE_SIZE / 2, tile_origin(entity->tile_y) | TILE_SIZE / 2,
            actor->creature.ground_height, 0xFFFFFF, BLEND_SUBTRACT, 0);
        play_sound_if_enabled(AUDIO_STATUS_GIVEN);
    }
    return 1;
}



/* Springs the poison trap: tries to poison the actor for 8 status updates, more surely while trap_always_works is
 * set. If it works, shows a message and, on screen, a burst. */
s32 spring_poison_trap(ActorRecord *actor) {
    s32 amount;
    SpriteFrameState *entry;

    amount = 0x40;
    if (trap_always_works != 0) {
        amount = 0x400;
    }
    if (roll_poison_effect(actor, amount, 8) == 0) {
        if (actor->creature.property_flags & ACTOR_PARTY_MEMBER) {
            display_trap_did_not_work_message();
            return 1;
        }
        return 1;
    }
    display_message_after_actor_name(actor, poison_trap_text);
    if (actor->creature.species == 0) {
        show_hud_status_label(poison_status_label[0]);
    }
    entry = NODE_HEADER(actor)->sprite;
    if (!(entry->flags & SPRITE_OFFSCREEN)) {
        spawn_randomized_particle_burst(tile_origin(entry->tile_x) | TILE_SIZE / 2,
                      tile_origin(entry->tile_y) | TILE_SIZE / 2,
                      actor->creature.ground_height, 0x802080, BLEND_ADD, 1);
    }
    return 1;
}



/* Drop one side of the prison trap, flash it and fade it out. The side with mode 0 also tries to paralyze the
 * target. */
void advance_prison_trap_side(FourOwnerSpriteEffectsBody *effect, ObjectPosition *motion, SpriteFrameState *sprite) {
    s16 state;
    s32 color;
    u16 target_y;

    state = effect->state;
    if (state == 0) {
        motion->velocity_z.v += WORLD_UNITS(2);
        effect->timer--;
        if (effect->timer == 0) {
            play_sound_if_enabled(0x701);
        }
        if ((motion->z.w.i + 0x10) >= effect->threshold) {
            start_camera_shake(8, 8);
            target_y = effect->threshold;
            motion->velocity_z.v = 0;
            motion->z.w.i = target_y;
            effect->timer = 8;
            effect->state++;
            play_sound_if_enabled(AUDIO_STATUS_GIVEN);
        }
        color = 0x404040;
        if (effect->frame_count & 1) {
            color = COLOR_NEUTRAL;
        }
        sprite->color.word = color;
    } else if (state == 1) {
        color = 0x404040;
        if (effect->frame_count & 1) {
            color = COLOR_NEUTRAL;
        }
        sprite->color.word = color;
        effect->timer--;
        if (effect->timer <= 0) {
            effect->timer = 0x10;
            sprite->color.word = COLOR_NEUTRAL;
            effect->state++;
            if (effect->side_index == 0) {
                paralyze_by_prison_trap(effect->target, 0x10);
            }
        }
    } else {
        sprite->color.c.r = sprite->color.c.r -
                               (sprite->color.c.r / effect->timer);
        sprite->color.c.g = sprite->color.c.g -
                               (sprite->color.c.g / effect->timer);
        sprite->color.c.b = sprite->color.c.b -
                               (sprite->color.c.b / effect->timer);
        effect->timer--;
        if (effect->timer <= 0) {
            NODE_MARK_REMOVE(effect);
            g_dungeon_status.activity_counts.parts.pending_action_count -= 1;
        }
    }
    motion->z.v += motion->velocity_z.v;
    effect->frame_count += 1;
}

/* Tries to paralyze the actor with a threshold of 64 (1024 when traps always work), for the prison trap. */
void paralyze_by_prison_trap(ActorRecord *target, s32 unused_mask)
{
    s32 mode_mask;

    mode_mask = 0x40;
    if (trap_always_works != 0) {
        mode_mask = 0x400;
    }
    try_apply_paralysis_effect(target, mode_mask, 0x10);
}



typedef void (*FallingTrapCallback)(FourOwnerSpriteEffectsBody *, ObjectPosition *, SpriteFrameState *);

/* Tile center moved half a tile in the direction of a signed step. */
static inline s32 sub_tile_offset(s32 step) {
    return (step << 5) + 0x20;
}

/* Springs the prison trap by a luck roll: four walls appear and then try to paralyze; off screen it tries at once.
 * Returns 0 if there is no room for the four walls. */
s32 spring_prison_trap(ActorRecord *actor, s16 slot_index, s32 slot_bits) {
    ObjectNodeHeader *effect;
    SpriteFrameState *owner;
    ObjectPosition *position;
    SpriteFrameState *sprite;
    FourOwnerSpriteEffectsBody *body;
    s32 i;
    s16 roll;
    s32 random;

    if (trap_always_works != 0) {
        roll = 0;
    } else {
        random = generate_random_value() & 0xFFFF;
        if (actor->creature.luck != 0) {
            roll = random % actor->creature.luck;
        } else {
            roll = 0;
        }
    }

    if (roll < 0x30) {
        owner = NODE_HEADER(actor)->sprite;
        if (owner->flags & SPRITE_OFFSCREEN) {
            paralyze_by_prison_trap(actor, 0x10);
            return 1;
        }
        if (has_enough_available_nodes(4) == 0) {
            return 0;
        }

        for (i = 0; i < 4; i++) {
            effect = allocate_flagged_object_node(NODE_SPRITE);
            effect->update_callback = advance_prison_trap_side;
            register_node(effect, draw_linked_sprites_clipped);

            position = effect->position;
            position->x.w.i = tile_origin(owner->tile_x) + sub_tile_offset(dir_step_x[i * 2]);
            position->y.w.i = tile_origin(owner->tile_y) + sub_tile_offset(dir_step_y[i * 2]);
            position->z.w.i = actor->creature.ground_height - 0x200;

            sprite = effect->sprite;
            sprite->scale_x = ONE;
            sprite->scale_y = ONE * 2;
            sprite->source = four_owner_sprite_source;
            sprite->tpage_abr = BLEND_ADD;
            sprite->angle_x = ANGLE_QUARTER_TURN;
            sprite->color.word = COLOR_NEUTRAL;
            sprite->angle_y = (i << 10) + ANGLE_QUARTER_TURN;
            sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;

            body = NODE_BODY(effect);
            body->threshold = actor->creature.ground_height;
            body->target = actor;
            body->timer = 0xC;
            body->side_index = i;
            body->target = actor;
            g_dungeon_status.activity_counts.parts.pending_action_count++;
            play_sound_if_enabled(0x50D);
        }

        return 1;
    }

    if (actor->creature.species == 0) {
        display_trap_did_not_work_message();
    }
    return 1;
}

/* When the countdown ends, tries to turn the owner into a frog, ends the pending action and removes itself. */
void apply_frog_status_after_delay(TrapOwnedTimedEffectBody *body)
{
    s16 countdown;

    countdown = --body->ticks_remaining;
    if (countdown <= 0) {
        apply_frog_status_if_eligible(body->owner, 0x10);
        g_dungeon_status.activity_counts.parts.pending_action_count--;
        NODE_MARK_REMOVE(body);
    }
}

/* Tries to turn the actor into a frog, except a frog or a Manoeva in certain states; a party member's message names
 * its old form. Returns 0. */
s32 apply_frog_status_if_eligible(ActorRecord *entity, s8 action_arg) {
    u8 updated_state;
    u8 prior_state;
    u8 initial_state;

    initial_state = entity->creature.species;
    if (initial_state != MONSTER_FROG) {
        if (((initial_state != MONSTER_MANOEVA) || ((entity->action_data.nodes[0] == 0) && (entity->tail.scratch.common.unk_AA == 0)))
            && (get_entity_effect_value(&entity->creature, STATUS_FROG) == 0)) {
            prior_state = entity->creature.species;
            if (set_or_clear_actor_status_slot(entity, STATUS_FROG, action_arg) >= 0) {
                if (entity->creature.property_flags & ACTOR_PARTY_MEMBER) {
                    updated_state = entity->creature.species;
                    entity->creature.species = prior_state;
                    display_message_after_actor_name(entity, frog_status_text);
                    entity->creature.species = updated_state;
                }
            }
        }
    }
    return 0;
}


/* Springs the frog trap, unless the actor is a frog already or has no free status slot. A roll modulo its luck must
 * stay below 64. Off screen the change is tried at once, on screen an effect starts first. Returns -1 when it was
 * started, 0 when fewer than two nodes are available, else 1. */
s32 spring_frog_trap(ActorRecord *actor) {
    s16 index;
    s32 seed;
    s32 result;
    SpriteFrameState *entry;
    ObjectNodeHeader *effect;
    TrapOwnedTimedEffectBody *effect_body;

    result = 1;
    if (get_entity_effect_value(&actor->creature, STATUS_FROG) == 0) {
        index = 0;
        for (; index < 4; index++) {
            if (actor->creature.status[index].type == 0) {
                break;
            }
        }
        if (index >= 4) {
            return 1;
        }
        if (trap_always_works == 0) {
            seed = generate_random_value() & 0xFFFF;
            if (actor->creature.luck != 0) {
                index = seed % actor->creature.luck;
            } else {
                index = 0;
            }
        } else {
            index = 0;
        }
        if (index < 0x40) {
            entry = NODE_HEADER(actor)->sprite;
            if (entry->flags & SPRITE_OFFSCREEN) {
                apply_frog_status_if_eligible(actor, 0x10);
                return -1;
            }
            result = 0;
            if (has_enough_available_nodes(2) != 0) {
                effect = allocate_flagged_object_node(NODE_SPRITE);
                effect->update_callback = apply_frog_status_after_delay;
                effect_body = NODE_BODY(effect);
                effect_body->owner = actor;
                effect_body->ticks_remaining = 0xC;
                spawn_vertical_particle_burst(
                    tile_origin(entry->tile_x) | TILE_SIZE / 2,
                    tile_origin(entry->tile_y) | TILE_SIZE / 2,
                    actor->creature.ground_height, step_trap_burst_parameters, 0);
                play_sound_if_enabled(AUDIO_FROG);
                {
                    g_dungeon_status.activity_counts.parts.pending_action_count++;
                }
                return -1;
            }
            return result;
        }
        if (actor->creature.species == 0) {
            display_trap_did_not_work_message();
        }
        return result;
    }
    return result;
}


/* Bump trap, for the player only: a roll against luck has the player shout, which wakes monsters in the room, else it
 * says the trap did not work (always for a frog). Returns 1. */
s32 spring_bump_trap(ActorRecord *actor)
{
    s32 source_value;
    s32 remainder_value;
    s16 value;

    if (actor->creature.species == 0) {
        value = 0;
        if (trap_always_works == 0) {
            source_value = generate_random_value() & 0xFFFF;
            if (actor->creature.luck != 0) {
                remainder_value = source_value % actor->creature.luck;
                value = remainder_value;
            }
        }

        if (get_entity_effect_value(&actor->creature, STATUS_FROG) != 0) {
            value = 0xFF;
        }

        if (value < 0x30) {
            dungeon_player_actor->action_work.player.input_flags |= PLAYER_WAKE_DUE;
            g_dungeon_status.activity_counts.parts.pending_action_count += 1;
        } else if (actor->creature.species == 0) {
            display_trap_did_not_work_message();
        }
    }
    return 1;
}



/* Seal trap: a roll against luck tries to bind the actor's magic (never the player's), with curse burst and sound
 * when on screen. Returns 1. */
s32 spring_seal_trap(ActorRecord *actor, s16 unused_slot, s32 unused_slot_bits)
{
    /* BYTES: Keep the separately addressed luck byte across the random call. */
    const u8 *luck = &actor->creature.luck;
    s16 roll;
    s32 random_value;
    s32 effect_amount;
    SpriteFrameState *tile;

    if (!trap_always_works &&
        (random_value = generate_random_value() & 0xffff,
         *luck)) {
        s32 remainder;
        remainder = random_value % *luck;
        roll = remainder;
    } else {
        roll = 0;
    }
    if (roll < 0x30) {
        effect_amount = 0x20;
        if (trap_always_works != 0) {
            effect_amount = 0x400;
        }
        try_apply_magic_bind_status(actor, effect_amount, 0x10);

        tile = NODE_HEADER(actor)->sprite;
        if (!(tile->flags & SPRITE_OFFSCREEN)) {
            spawn_vertical_particle_burst(tile_origin(tile->tile_x) | TILE_SIZE / 2,
                          tile_origin(tile->tile_y) | TILE_SIZE / 2,
                          actor->creature.ground_height, chance_trap_burst_parameters, 0);
            play_sound_if_enabled(AUDIO_CURSE);
            return 1;
        }
        return 1;
    }

    if (actor->creature.species == 0) {
        display_trap_did_not_work_message();
    }
    return 1;
}


/* Set flag 0x40000000 on every record in the circular list. */
void flag_all_actors_for_ground_refresh(void) {
    void *first_record;
    ActorRecord *record;

    record = dungeon_player_actor;
    first_record = record;
    do {
        record->creature.state_flags |= ACTOR_REFRESH_GROUND;
        record = NODE_BODY(record->creature.next_actor_header);
    } while (record != first_record);
}

/* Add amount to active entries at the given coordinates in both arrays. */
void adjust_tile_item_and_object_heights(s16 x, s16 y, s16 amount)
{
    s32 entry_index;
    s32 first_x;
    s32 first_y;
    s32 second_x;
    s32 second_y;
    DungeonItemEntry *first_active;
    DungeonItemEntry *second_active;
    DungeonItemPosition *first_entry;
    DungeonFloorObjectPosition *second_entry;

    entry_index = 0;
    first_x = x;
    first_y = y;
    while (entry_index < GROUND_ITEM_COUNT) {
        first_entry = &dungeon_ground_item_positions[entry_index];
        first_active = &dungeon_ground_items[entry_index];
        if (first_active->kind != 0 &&
            first_entry->x == first_x &&
            first_entry->y == first_y) {
            first_entry->ground_height += amount;
        }
        entry_index++;
    }

    entry_index = 0;
    second_x = x;
    second_y = y;
    while (entry_index < FLOOR_OBJECT_COUNT) {
        second_active = &floor_objects[entry_index];
        second_entry = &dungeon_floor_object_positions[entry_index];
        if (second_active->kind != 0 &&
            second_entry->x == second_x &&
            second_entry->y == second_y) {
            second_entry->ground_height += amount;
        }
        entry_index++;
    }
}

/* Updates the ground height of the items and floor objects that lie on a tile. */
void set_tile_item_and_object_heights(s16 x, s16 y, s16 ground_height) {
    DungeonItemPosition *first_entry;
    DungeonItemEntry *first_status;
    DungeonFloorObjectPosition *second_entry;
    DungeonItemEntry *second_status;
    s32 first_index;
    s32 first_x;
    s32 first_y;
    s32 second_x;
    s32 second_y;

    first_index = 0;
    first_x = x;
    first_y = y;
    while (first_index < GROUND_ITEM_COUNT) {
        first_entry = &dungeon_ground_item_positions[first_index];
        first_status = &dungeon_ground_items[first_index];
        if (first_status->kind != 0 && first_entry->x == first_x && first_entry->y == first_y) {
            first_entry->ground_height = ground_height;
        }
        first_index++;
    }

    first_index = 0;
    second_x = x;
    second_y = y;
    while (first_index < FLOOR_OBJECT_COUNT) {
        second_status = &floor_objects[first_index];
        second_entry = &dungeon_floor_object_positions[first_index];
        if (second_status->kind != 0 && second_entry->x == second_x && second_entry->y == second_y) {
            second_entry->ground_height = ground_height;
        }
        first_index++;
    }
}


/* Animate a 5x5 tile patch to target heights, wait, then restore its initial heights. */
void update_uneven_ground_trap(struct dungeon_long_lived_trap_effect *effect) {
    MapGrid *grid;
    DungeonGenerationCell *tiles;
    s32 row;
    s32 column;
    s16 step;

    if (effect->state == 0) {
        grid = &g_game_work.map;
        tiles = grid->cells;
        for (row = 0; row < 5; row++) {
            for (column = 0; column < 5; column++) {
                step = (effect->target[row][column]
                        - tiles[((row + effect->y) << grid->shiftX) + effect->x + column].height) / effect->timer;
                tiles[((row + effect->y) << grid->shiftX) + effect->x + column].height += step;
                adjust_tile_item_and_object_heights(effect->x + column, effect->y + row, -step);
            }
        }

        flag_all_actors_for_ground_refresh();
        if (!(effect->timer & 7)) {
            play_sound_if_enabled(AUDIO_VIEW_SHAKE);
        }
        if (--effect->timer <= 0) {
            for (row = 0; row < 5; row++) {
                for (column = 0; column < 5; column++) {
                    tiles[((row + effect->y) << grid->shiftX) + effect->x + column].height = effect->target[row][column];
                    set_tile_item_and_object_heights(effect->x + column, effect->y + row, -effect->target[row][column]);
                }
            }
            refresh_packed_grid_nibbles();
            g_dungeon_status.activity_counts.parts.pending_action_count--;
            dungeon_floor_flags &= ~FLOOR_NO_LANDING_SOUND;
            effect->state++;
        }
    } else if (effect->state == 1) {
        if (g_dungeon_status.flags & TURN_PLAYER_ACTED) {
            if (--effect->delay <= 0) {
                g_dungeon_status.activity_counts.parts.pending_action_count++;
                effect->timer = 0x20;
                start_camera_shake(0x20, 8);
                effect->state++;
                dungeon_floor_flags |= FLOOR_NO_LANDING_SOUND;
            }
        }
    } else {
        grid = &g_game_work.map;
        tiles = grid->cells;
        for (row = 0; row < 5; row++) {
            for (column = 0; column < 5; column++) {
                step = (effect->initial[row][column]
                        - tiles[((row + effect->y) << grid->shiftX) + effect->x + column].height) / effect->timer;
                tiles[((row + effect->y) << grid->shiftX) + effect->x + column].height += step;
                adjust_tile_item_and_object_heights(effect->x + column, effect->y + row, -step);
            }
        }

        if (!(effect->timer & 7)) {
            play_sound_if_enabled(AUDIO_VIEW_SHAKE);
        }
        if (--effect->timer <= 0) {
            for (row = 0; row < 5; row++) {
                for (column = 0; column < 5; column++) {
                    tiles[((row + effect->y) << grid->shiftX) + effect->x + column].height = effect->initial[row][column];
                    set_tile_item_and_object_heights(effect->x + column, effect->y + row, -effect->initial[row][column]);
                }
            }
            refresh_packed_grid_nibbles();
            g_dungeon_status.activity_counts.parts.pending_action_count--;
            if (effect->lowers_ground == 0) {
                dungeon_floor_flags &= ~(FLOOR_NO_LANDING_SOUND | FLOOR_GROUND_RAISED);
            } else {
                dungeon_floor_flags &= ~(FLOOR_NO_LANDING_SOUND | FLOOR_GROUND_LOWERED);
            }
            NODE_MARK_REMOVE(effect);
        }
        flag_all_actors_for_ground_refresh();
    }
}


/* Creates a dungeon object with two 5x5 value grids and sets its effect flags. */
void * create_uneven_ground_trap(s32 center_x, s32 center_y, s16 unused_value, ActorRecord *unused_actor, s32 reverse_offset)
{
    ObjectNodeHeader *object;
    LongLivedTrapBody *trap;
    s16 mode;
    s32 row;
    s32 col;
    s32 offset;

    object = allocate_flagged_object_node(NODE_SPRITE);
    mode = reverse_offset;
    if (object != NULL) {
        trap = NODE_BODY(object);
        object->update_callback = update_uneven_ground_trap;
        trap->x = center_x - 2;
        trap->y = center_y - 2;
        for (row = 0; row < 5; row++) {
            for (col = 0; col < 5; col++) {
                trap->initial[row][col] = -get_tile_base_height_at_coordinates(tile_origin(col + trap->x),
                    tile_origin(row + trap->y));
                offset = random_dungeon_range_16(1, 3) << 5;
                trap->target[row][col] = offset;
                if (mode != 0) {
                    trap->target[row][col] = -offset;
                }
                trap->target[row][col] += trap->initial[row][col];
            }
        }
        trap->delay = 0x10;
        trap->timer = 0x20;
        trap->lowers_ground = mode;
        start_camera_shake(0x20, 8);
        if (trap->lowers_ground == 0) {
            dungeon_floor_flags |= FLOOR_NO_LANDING_SOUND | FLOOR_GROUND_RAISED;
        } else {
            dungeon_floor_flags |= FLOOR_NO_LANDING_SOUND | FLOOR_GROUND_LOWERED;
        }
        g_dungeon_status.activity_counts.parts.pending_action_count++;
    }
    return object;
}
/* Return success if a dual-grid floor effect is already active, otherwise start one at the record's tile. */
s32 spring_upheaval_trap(ActorRecord *actor) {
    SpriteFrameState *source_record;

    if (dungeon_floor_flags & (FLOOR_GROUND_LOWERED | FLOOR_GROUND_RAISED)) {
        return 1;
    }
    source_record = NODE_HEADER(actor)->sprite;
    return create_uneven_ground_trap(source_record->tile_x, source_record->tile_y, actor->creature.ground_height,
        actor, 0) != 0;
}

/* Return success if a dual-grid floor effect is already active, otherwise start the reversed one at the entity's tile. */
s32 spring_crack_trap(ActorRecord *entity) {
    SpriteFrameState *position_record;

    if (dungeon_floor_flags & (FLOOR_GROUND_LOWERED | FLOOR_GROUND_RAISED)) {
        return 1;
    }
    position_record = NODE_HEADER(entity)->sprite;
    return create_uneven_ground_trap(
        position_record->tile_x,
        position_record->tile_y,
        entity->creature.ground_height,
        entity,
        1) != 0;
}






/* Rust trap: unless rustproof, rolls against luck to lower the weapon's and the shield's value by one (some are
 * immune), and tells a party member. Returns 1. */
s32 spring_rust_trap(ActorRecord *actor) {
    s32 randomValueSecond;
    s32 randomValueFirst;
    void *secondLookupValue;
    void *firstLookupValue;
    void *initialValue;
    s32 entryCode;
    void *currentValue;
    s16 entryFlags;
    s16 triggerFlags;
    s32 entryValue;
    DungeonItemEntry *firstEntry;
    DungeonItemEntry *secondEntry;
    SpriteFrameState *objectData;

    triggerFlags = 0;
    entryFlags = 0;
    if (is_actor_equipment_rustproof(actor) == 0) {
        s16 probability;
        s32 random_mod;
        firstEntry = actor->creature.weapon;
        if (firstEntry != NULL) {

            entryFlags = 1;
            if (firstEntry->kind == ITEM_KIND_SWORD) {
                s32 is_one;

                is_one = firstEntry->subtype == ITEM_GOLD_SWORD;
                entryFlags = is_one;
            }
            if (trap_always_works == 0) {
                randomValueFirst = generate_random_value() & 0xFFFF;
                if (actor->creature.luck != 0) {
                    random_mod = randomValueFirst % actor->creature.luck;
                    probability = random_mod;
                } else {
                    probability = 0;
                }
            } else {
                probability = 0;
            }
            if (probability < 0x40) {
                if (!(entryFlags & 1)) {
                    if (firstEntry->amount >= -0x62) {
                        firstEntry->amount--;
                    }
                }
                triggerFlags = 1;
            }
        }
        secondEntry = actor->creature.shield;
        if (secondEntry != NULL) {

            entryValue = secondEntry->subtype;
            entryCode = entryValue & 0xFF;
            if ((entryCode == ITEM_WOOD_SHIELD) || (entryCode == ITEM_DIAMOND_SHIELD) || (entryValue >= ITEM_LEATHER_SHIELD && entryValue <= ITEM_MIRROR_SHIELD)) {
                entryFlags |= 2;
            }
            if (trap_always_works == 0) {
                randomValueSecond = generate_random_value() & 0xFFFF;
                if (actor->creature.luck != 0) {
                    random_mod = randomValueSecond % actor->creature.luck;
                    probability = random_mod;
                } else {
                    probability = 0;
                }
            } else {
                probability = 0;
            }
            if (probability < 0x40) {
                if (!(entryFlags & 2)) {
                    if (secondEntry->amount >= -0x62) {
                        secondEntry->amount--;
                    }
                }
                triggerFlags |= 2;
            }
        }
    }
    if (actor->creature.property_flags & ACTOR_PARTY_MEMBER) {
        if (triggerFlags == 0) {
            display_trap_did_not_work_message();
        } else {
            initialValue = get_unused_text_buffer();
            currentValue = initialValue;
            if (triggerFlags & 1) {
                firstLookupValue = append_item_name_with_affixes(actor->creature.weapon, currentValue);
                {

                    if (!(entryFlags & 1)) {
                        currentValue = expand_text_control_codes(trap_first_item_reduced_text, firstLookupValue);
                    } else {
                        currentValue = expand_text_control_codes(trap_first_item_unchanged_text, firstLookupValue);
                    }
                }
                if (triggerFlags & 2) {
                    currentValue = write_text_byte_and_advance(SCRIPT_OP_NEW_LINE, currentValue);
                }
            }
            if (triggerFlags & 2) {
                secondLookupValue = append_item_name_with_affixes(actor->creature.shield, currentValue);
                {

                    if (!(entryFlags & 2)) {
                        currentValue = expand_text_control_codes(trap_second_item_reduced_text, secondLookupValue);
                    } else {
                        currentValue = expand_text_control_codes(trap_second_item_unchanged_text, secondLookupValue);
                    }
                }
            }
            clear_byte_and_advance(currentValue);
            display_text_with_fullwidth_adjustment(initialValue);
        }
    }
    if (triggerFlags != 0) {
        objectData = NODE_HEADER(actor)->sprite;
        if (!(objectData->flags & SPRITE_OFFSCREEN)) {
            spawn_randomized_particle_burst(tile_origin(objectData->tile_x) | TILE_SIZE / 2, tile_origin(objectData->tile_y) | TILE_SIZE / 2,
                actor->creature.ground_height, 0xC0C040, BLEND_ADD, 0);
            play_sound_if_enabled(AUDIO_HARM);
        }
    }
    return 1;
}

typedef MonsterFactory SpawnFunc;




/* Spawns and levels monster den monsters, then advances the event delays and cleanup. */
void advance_monster_den_sequence(ClampEntryAndCreateEffectNodeBody *den_event) {
    u16 flags;
    s16 area_index;
    s16 state;
    u16 next_state;
    s32 tail_value;
    u8 y;
    u8 spawn_x;
    s32 entry_y;
    s32 count;
    s16 retries_left;
    s32 monster_level;
    s32 monster_type;
    void *spawn_availability;
    DungeonRoom *area;
    FloorMonsterSpawn *monster_entry;
    ActorRecord *monster;
    u32 *level_thresholds;
    DungeonRoom *areas;

    state = den_event->state;
    if (state == 0) {
        s8 area_byte;

        area_byte = reference_tile_object.room_index;
        area_index = area_byte;
        if (area_byte >= 0) {
            count = floor_objects[den_event->entry_index].amount;
            if (count >= 0) {
                do {
                    if (has_enough_available_nodes(3) == 0) {
                        floor_objects[den_event->entry_index].amount -= count;
                        return;
                    }

                    entry_y = generate_random_value();
                    monster_entry = &g_dungeon_status.monster_spawn_table[(entry_y >> 1) & 0xF];
                    monster_type = monster_entry->species;
                    monster_level = monster_entry->level;
                    spawn_availability = find_or_retain_sprite_resource_slot(monster_type, MONSTER_SLOT_FLOOR);
                    if (spawn_availability != 0) {
                        u32 *area_calc;
                        areas = dungeon_rooms;
                        area = (&areas[area_index]);
                        for (retries_left = 0xF; retries_left >= 0; retries_left--) {
                            spawn_x = random_dungeon_range_16(0, (u16)(area->w - 1));
                            y = random_dungeon_range_16(0, (u16)(area->h - 1));
                            spawn_x += area->x;
                            y += area->y;
                            if (get_offset_map_cell_value_and_flags(spawn_x - 1, y, 0, &flags) != 0 && (flags & (TILE_OCCUPANT_COUNT_MASK | TILE_BLOCKED | TILE_HOVER_ONLY)) == 0) {
                                break;
                            }
                        }

                        if (retries_left >= 0) {
                            s16 spawn_type;

                            entity_spawn_variant_code = 1;
                            spawn_type = monster_type;
                            monster = load_monster_code_module(spawn_type, spawn_availability, 1)
                            (MONSTER_SPAWN_WILD, spawn_x, y, -0x400);
                            if (monster != 0) {
                                retain_spawn_resource(spawn_type, MONSTER_SLOT_FLOOR);
                                init_monster_from_stats(monster, spawn_type);
                                monster->creature.town_monster_slot = generate_random_value();
                                monster->creature.ai_mode = FAMILIAR_USES_ALL;

                                {

                                    area_calc = level_experience_table;
                                    entry_y = area_calc[monster_level];
                                    area_calc++;
                                    monster->creature.experience = entry_y;
                                    entry_y = (u32)entry_y <
                                        area_calc[monster->creature.level];
                                    if (entry_y == 0) {
                                        level_thresholds = area_calc;
                                        do {
                                            raise_entity_level(monster, 0);
                                        } while (level_thresholds[monster->creature.level] <=
                                                 monster->creature.experience);
                                    }
                                }
                                monster->action_id = ACTOR_STATE_FALL;
                                monster->action_callback.handler = 0;
                                monster->creature.state_flags &= ~(ACTOR_GROUNDED | ACTOR_HOVERING);
                                monster->height_offset.parts.high -= 0x200;
                            }
                        }
                    }

                    count--;
                } while (count >= 0);
            }
        }
        next_state = den_event->state;
        tail_value = 10;
        den_event->delay_timer = tail_value;
                 /* The timer is stored before the state is advanced, as the original does. */
        den_event->state = next_state + 1;
    } else if (state == 1) {
        den_event->delay_timer--;
        if (den_event->delay_timer >= 0) {
            return;
        }
        display_formatted_context_message(&monster_den_spawn_text);
        start_camera_shake(0xC, 0x18);
        play_sound_if_enabled(AUDIO_IMPACT_2);
        next_state = den_event->state;
        tail_value = 0x10;
        den_event->delay_timer = tail_value;
                 /* The timer is stored before the state is advanced, as the original does. */
        den_event->state = next_state + 1;
    } else {
        den_event->delay_timer--;
        if (den_event->delay_timer < 0) {
            load_sound_stream_and_sound_set(0, 1);
            SD_Call(AUDIO_PLAY_SEQUENCE);
            CLEAR_ITEM_ENTRY(&floor_objects[den_event->entry_index]);
            {

                g_dungeon_status.activity_counts.parts.pending_action_count -= 1;
            }
            NODE_MARK_REMOVE(den_event);
        }
    }
}
struct State;



/* Springs a monster den for the player, keeping the floor to 32 monsters; returns 0 if it cannot start. Others get
 * 1. */
s32 spring_monster_den_trap(ActorRecord *actor, s16 entry_index)
{
    s32 result;
    DungeonItemEntry *entry;
    DungeonItemEntry *entries;
    DungeonGlobalStatus *state;
    ObjectNodeHeader *node;
    int entry_ready;

    if (actor->creature.species != 0) {
        return 1;
        result = 1;
    } else {
        state = &g_dungeon_status;
        entries = floor_objects;
        entry = entries + entry_index;
        if ((s16)(state->monster_count + entry->amount) >= 0x21) {
            entry->amount = 0x20 - state->monster_count;
        }

        result = has_enough_available_nodes(entry->amount + 1);
        entry_ready = result != 0;
        if (entry_ready) {
            node = allocate_flagged_object_node(NODE_SPRITE);
            if (node != 0) {
                ClampEntryAndCreateEffectNodeBody *den_event = NODE_BODY(node);
                node->update_callback = advance_monster_den_sequence;
                den_event->entry_index = entry_index;
                state->activity_counts.parts.pending_action_count += 1;
                SD_Call(AUDIO_FADE_SEQUENCE_FAST);
            }
            result = node != 0;
        } else {
            result = 0;
        }
    }

    return result;
}
