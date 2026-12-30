#include "shared/sprite_part_command.h"
#include "engine/graphics/sprite_animation.h"
#include "slus/stream_cue.h"
#include "engine/graphics/image_commands.h"
#include "shared/dungeon_effect_views.h"
#include "shared/audio_commands.h"
#include "dungeon/effect/shaded_quad_scratch.h"
#include "engine/graphics/sprite_scratch.h"
#include "engine/entity/effect_slots.h"
#include "dungeon/actor/motion.h"
#include "shared/actor_status_flags.h"
#include "shared/actor_property_flags.h"
#include "shared/actor_status_ids.h"
/* Flame actor spawning, child displays, action updates, and textured effects. */
#include "dungeon/monster/flame.h"
#include "shared/actor_action_flags.h"
#include "shared/monster_ids.h"
#include "shared/object_flags.h"
#include "shared/sprite_frame_state.h"
#include "dungeon/actor.h"
#include "dungeon/effect/sprite.h"
#include "engine/cd.h"
#include "shared/entity.h"
#include "shared/object_node.h"
#include "shared/tile_object.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/actor_status.h"
#include "dungeon/level/room_flags.h"
#include "dungeon/item.h"
#include "engine/texture.h"
#include "dungeon/actor/state.h"
#include "dungeon/effect.h"
#include "dungeon/effect/screen.h"
#include "dungeon/item/actor_target.h"
#include "dungeon/actor/state_ids.h"
#include "slus.h"
#include "dungeon/actor/awareness.h"
#include "dungeon/effect/camera_follow.h"
#include "dungeon/level/movement_limits.h"
#include "engine/cd_commands.h"
#include "dungeon/level/tile.h"
#include "shared/disc_layout.h"
#include "dungeon/level/terrain_surface_height_api.h"
#include "dungeon/monster/path_choice.h"
#include "dungeon/monster/spell_turn.h"
#include "dungeon/monster/turn_handler.h"
#include "shared/spell_ids.h"

ActorRecord *(*const flame_spawn_entry)(s16 kind_flags, s16 tile_x, s16 tile_y, s16 part_id) = spawn_flame;
void (*const flame_update_entry)(ActorRecord *actor, ObjectPosition *motion,
                                 SpriteFrameState *entity) = update_flame_motion_and_facing;

/* Creates a Flame actor with three child display objects and initializes its status and tile placement. */
ActorRecord *spawn_flame(s16 spawn_flags, s16 tile_x, s16 tile_y, s16 spawn_height) {
    s32 spawn_side;
    ObjectNodeHeader *obj;
    ObjectPosition *position;
    ActorRecord *actor;
    SpriteFrameState *sprite;
    ActorRecord *spawned_actor;
    s32 property_flags;
    s32 roll;
    s32 state_flags;
    s32 child_index;
    s32 entry_index;

    spawned_actor = NULL;
    obj = alloc_list_node(NODE_WITH_ANIMATION, &scene_object_list_anchor.next);
    if (obj != NULL) {
        spawned_actor = NODE_BODY(obj);
        obj->update_callback = update_flame_motion_and_facing;
        spawned_actor->creature.species = MONSTER_FLAME;
        register_node(obj, project_sprite_chain);

        position = obj->position;
        position->z.w.i = spawn_height;
        sprite = obj->sprite;
        actor = spawned_actor;
        spawn_side = spawn_flags & MONSTER_SPAWN_SIDE_MASK;
        sprite->frameTable = flame_direction_frames;
        sprite->tile_x = tile_x;
        sprite->tile_y = tile_y;

        if (spawn_side == MONSTER_SPAWN_FAMILIAR) {
            property_flags = spawned_actor->creature.property_flags | (ACTOR_BASE_PLAYER_SIDE | ACTOR_PARTY_MEMBER);
            state_flags = spawned_actor->creature.state_flags | (ACTOR_PLAYER_SIDE | ACTOR_PARTY_MEMBER);
            spawned_actor->creature.property_flags = property_flags;
            spawned_actor->creature.state_flags = state_flags;
        } else if (spawn_side >= MONSTER_SPAWN_HELPER) {
            property_flags = spawned_actor->creature.property_flags | ACTOR_BASE_PLAYER_SIDE;
            state_flags = spawned_actor->creature.state_flags | ACTOR_PLAYER_SIDE;
            spawned_actor->creature.property_flags = property_flags;
            spawned_actor->creature.state_flags = state_flags;
        } else {
            if ((spawn_flags & ~MONSTER_SPAWN_SIDE_MASK) == 0) {
                if (!(spawned_actor->creature.property_flags & ACTOR_RESIST_SLEEP)) {
                    roll = generate_random_value();
                    if (roll & 1) {
                        spawned_actor->creature.state_flags |= ACTOR_ASLEEP;
                        set_or_clear_actor_status_slot(spawned_actor, STATUS_SLEEP,
                                                       NEW_MONSTER_SLEEP_TIME());
                        sprite->frameTable = flame_sleep_direction_frames;
                    }
                }
            }
        }

        init_actor_sprite_and_animation(obj, position, sprite, spawn_flags);

        actor->action_id = ACTOR_STATE_NONE;
        actor->route_room = ROUTE_ROOM_NONE;
        actor->action_callback.handler = update_flame_turn;
        spawned_actor->creature.state_flags |= ACTOR_HOVERING;
        actor->height_offset.parts.high = -24;
        actor->action_count = FLAME_CHILD_COUNT;
        for (child_index = 0; child_index < actor->action_count; child_index++) {
            ObjectNodeHeader *child_obj = alloc_list_node(NODE_WITH_ANIMATION, &scene_object_list_anchor.next);

            actor->action_data.nodes[child_index] = child_obj;
            if (child_obj != NULL) {
                BlockSpriteBody *child_work = NODE_BODY(child_obj);

                if (child_index != FLAME_CHILD_PAIR) {
                    child_work->entry_count = FLAME_CHILD_SINGLE_ENTRIES;
                } else {
                    child_work->entry_count = FLAME_CHILD_PAIR_ENTRIES;
                }
                for (entry_index = 0; entry_index < child_work->entry_count; entry_index++) {
                    SpriteFrameState *entry = &child_work->entries[entry_index];
                    struct SpriteBundle **bundle = sprite->animation_resource;

                    entry->color.word = COLOR_BRIGHT_GRAY;
                    entry->animation_resource = bundle;
                    actor->action_data.nodes[child_index]->update_callback = update_block_sprite_entries;
                    entry->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
                    select_sprite_entry(entry, (s16)(child_index + FLAME_CLIP_DEFAULT), 0);

                    entry->tpage_abr = BLEND_ADD_QUARTER;
                    entry->clut = sprite->clut - CLUT_ROWS(SPRITE_STP_PALETTE_ROWS);
                    child_work->source_id = child_index + 1;
                    set_animation_part_draw_callback_by_id(sprite, draw_sprite_effect_quads, child_work->source_id);
                    child_work->owner_flags = &obj->flags;
                }
            }
        }
        actor->action_state_flags |= FLAME_CLIPS_REPEAT;
        try_move_actor_to_valid_position(actor, position, sprite, spawned_actor);
    }
    return spawned_actor;
}

enum {
    FLAME_FADE_STEP = 8,
    FLAME_FADE_RGB = 0x080808  /* One step in each packed colour channel. */
};

static __inline__ void advance_flame_motion(ActorRecord *body, ObjectPosition *motion,
                                            ActorRecord *actor) {
    motion->x.v += motion->velocity_x.v;
    motion->y.v += motion->velocity_y.v;

    /* Gravity builds over successive ticks. Existing vertical speed applies even while hovering. */
    if (!(actor->creature.state_flags & ACTOR_HOVERING) &&
        !(body->action_state_flags & ACTION_NO_GRAVITY)) {
        motion->velocity_z.v += body->fall_ticks * FALL_SPEED_PER_TICK;
        body->fall_ticks++;
    } else {
        body->fall_ticks = 0;
    }

    body->height_offset.value += motion->velocity_z.v;
}

static __inline__ void set_flame_pair_color(SpriteFrameState *entries, u32 color) {
    entries[0].color.word = entries[1].color.word = color;
}

static __inline__ void select_flame_pair_clips(SpriteFrameState *entries, enum FlameChildClip first,
                                               enum FlameChildClip second) {
    select_sprite_entry(&entries[0], first, 0);
    select_sprite_entry(&entries[1], second, 0);
}

/* A timeout ends just the gap between clips. Waking also ends the sleep form. */
static __inline__ void clear_sleep_flags_and_show_pair(ActorRecord *body, BlockSpriteBody *child,
                                                       u16 flags_to_clear) {
    body->action_state_flags &= ~flags_to_clear;
    child->flags &= ~BLOCK_SPRITES_HIDDEN;
}

static __inline__ void update_sleeping_flame_pair(ActorRecord *body, BlockSpriteBody *child,
                                                  SpriteFrameState *entries) {
    enum { FLAME_HIDE_MIN_TICKS = 16, FLAME_HIDE_JITTER_MASK = 7 };

    /* Fade on entering sleep, then use neutral colour for the repeating sleep clips. */
    if (body->action_state_flags & FLAME_SLEEP_FORM) {
        set_flame_pair_color(entries, COLOR_NEUTRAL);
    } else if (entries[0].color.c.r >= FLAME_FADE_STEP) {
        set_flame_pair_color(entries, entries[1].color.word - FLAME_FADE_RGB);
    }

    /* Wait for entry 0 to loop or end before hiding the pair between sleep clips. */
    if ((entries[0].flags & SPRITE_ANIM_DONE) &&
        (entries[0].color.c.r < FLAME_FADE_STEP ||
         (body->action_state_flags & FLAME_SLEEP_FORM)) &&
        !(body->action_state_flags & FLAME_SLEEP_HIDDEN)) {
        body->action_state_flags |= FLAME_SLEEP_FORM | FLAME_SLEEP_HIDDEN;
        child->flags |= BLOCK_SPRITES_HIDDEN;
        body->action_work.parts.ticks = FLAME_HIDE_MIN_TICKS + (rand() & FLAME_HIDE_JITTER_MASK);
    }

    /* Every sleeping update counts, including the one that starts the delay. */
    if (--body->action_work.parts.ticks == 0) {
        s32 sprite_index;

        clear_sleep_flags_and_show_pair(body, child, FLAME_SLEEP_HIDDEN);
        for (sprite_index = 0; sprite_index < child->entry_count; sprite_index++) {
            select_sprite_entry(&entries[sprite_index], FLAME_CLIP_SLEEP, 0);
        }
    }
}

static __inline__ void update_awake_flame_pair(ActorRecord *body, BlockSpriteBody *child,
                                               SpriteFrameState *entries) {
    enum { FLAME_CLIP_CHOICE_MASK = 3 };

    if (entries[0].color.c.r >= COLOR_NEUTRAL_LEVEL) {
        set_flame_pair_color(entries, COLOR_NEUTRAL);
    } else {
        set_flame_pair_color(entries, entries[1].color.word + FLAME_FADE_RGB);
    }

    if (body->action_state_flags & FLAME_SLEEP_FORM) {
        clear_sleep_flags_and_show_pair(body, child, FLAME_SLEEP_FORM | FLAME_SLEEP_HIDDEN);
    }

    /* A pending cast takes priority even before the current clip ends. */
    if (body->action_state_flags & FLAME_CAST_CLIP_DUE) {
        select_flame_pair_clips(entries, FLAME_CLIP_CAST, FLAME_CLIP_CAST);
        body->action_state_flags &= ~FLAME_CAST_CLIP_DUE;
    } else if ((body->action_state_flags & FLAME_CLIPS_REPEAT) &&
               (entries[0].flags & SPRITE_ANIM_DONE)) {
        /* Recoil always uses the alternate second clip and skips the random draw. */
        if (body->action_id == ACTOR_STATE_RECOIL) {
            select_flame_pair_clips(entries, FLAME_CLIP_DEFAULT, FLAME_CLIP_ALTERNATE);
        } else {
            enum FlameChildClip clip;

            select_sprite_entry(&entries[0], FLAME_CLIP_DEFAULT, 0);
            clip = (rand() & FLAME_CLIP_CHOICE_MASK) ? FLAME_CLIP_DEFAULT : FLAME_CLIP_ALTERNATE;
            select_sprite_entry(&entries[1], clip, 0);
        }
    }
}

static __inline__ void update_visible_flame_sprite(ActorRecord *body, SpriteFrameState *sprite,
                                                   ActorRecord *actor) {
    s16 direction = VIEW_DIRECTION(actor->creature.facing);

    /* Keep the same frame within the clip when the view direction changes. */
    if (body->sprite_direction != direction) {
        u8 *facing_frames = sprite->frameTable;

        set_sprite_group_frame(sprite, facing_frames[direction], sprite->frame_index);
        body->sprite_direction = direction;
    }

    if (dir_sprite_flag[direction] != 0) {
        sprite->flags |= SPRITE_FLIP_X;
    } else {
        sprite->flags &= ~SPRITE_FLIP_X;
    }

    if (body->action_id != ACTOR_STATE_DEFEAT) {
        apply_actor_status_tint(actor->creature.state_flags, &sprite->color);
    }

    if (!(actor->creature.state_flags & ACTOR_PARALYZED)) {
        if (!(sprite->flags & SPRITE_UPDATED_THIS_FRAME)) {
            advance_sprite_animation_and_textures(sprite);
        }
    } else {
        /* Paralysis also cancels hovering before this frame's ground check. */
        sprite->flags |= SPRITE_ANIM_DONE | SPRITE_ANIM_STEPPED;
        actor->creature.state_flags &= ~ACTOR_HOVERING;
    }
}

static __inline__ void update_offscreen_flame_animation_flags(SpriteFrameState *sprite) {
    /* Simulate animation progress offscreen unless the clip is paused. */
    if (sprite->flags & SPRITE_ANIM_PAUSED) {
        sprite->flags &= ~(SPRITE_ANIM_DONE | SPRITE_ANIM_STEPPED);
    } else {
        sprite->flags |= SPRITE_ANIM_DONE | SPRITE_ANIM_STEPPED;
    }
}

enum FlameFloorCheck {
    FLAME_CHECK_LANDING,
    FLAME_CHECK_CLEARANCE
};

static __inline__ void adjust_flame_height_to_floor(ActorRecord *body, ObjectPosition *motion,
                                                    ActorRecord *actor, enum FlameFloorCheck check) {
    enum {
        FLAME_MIN_CLEARANCE = 24,
        FLAME_MAX_CLEARANCE = 32
    };

    s16 floor_height;
    s32 height;
    s16 ground_offset;

    if (body->action_state_flags & ACTION_NO_GRAVITY) {
        return;
    }

    /* Both offsets use the stored ground height as their reference. Up is negative. */
    floor_height = sample_terrain_surface_height(motion->x.w.i, motion->y.w.i,
                                                 actor->creature.ground_height - HEIGHT_STEP);
    height = body->height_offset.parts.high;
    ground_offset = floor_height - actor->creature.ground_height;

    if (check == FLAME_CHECK_LANDING) {
        /* Equal whole heights leave the fall counter and vertical velocity unchanged. */
        if (ground_offset < height) {
            body->height_offset.parts.high = ground_offset;
            body->fall_ticks = 0;
            motion->velocity_z.v = 0;
            actor->creature.state_flags |= ACTOR_GROUNDED;
        }
        return;
    }

    /* Move the base height one step towards the band, independently of the bob. */
    if (height > ground_offset - FLAME_MIN_CLEARANCE) {
        body->height_offset.parts.high -= HOVER_STEP;
    } else if (height < ground_offset - FLAME_MAX_CLEARANCE) {
        body->height_offset.parts.high += HOVER_STEP;
    }
}

static __inline__ void update_flame_ground_contact(ActorRecord *body, ObjectPosition *position,
                                                   SpriteFrameState *sprite, ActorRecord *actor) {
    enum { FLAME_BOB_ANGLE_STEP = 0xAA, FLAME_BOB_SHIFT = 5 };

    actor->creature.state_flags &= ~ACTOR_GROUNDED;
    if (!(actor->creature.state_flags & ACTOR_HOVERING)) {
        s32 bob = body->tail.scratch.flame.bob_offset.v;

        /* Fold the full 16.16 bob into the base height, even with gravity disabled. */
        body->tail.scratch.flame.bob_frame = 0;
        body->tail.scratch.flame.bob_offset.v = 0;
        body->height_offset.value -= bob;
        adjust_flame_height_to_floor(body, position, actor, FLAME_CHECK_LANDING);
    } else {
        if (!(sprite->flags & SPRITE_UPDATED_THIS_FRAME) &&
            sprite->frameTable == flame_direction_frames) {
            u16 bob_frame = body->tail.scratch.flame.bob_frame++;

            body->tail.scratch.flame.bob_offset.v +=
                rsin((s16)bob_frame * FLAME_BOB_ANGLE_STEP) << FLAME_BOB_SHIFT;
        }
        adjust_flame_height_to_floor(body, position, actor, FLAME_CHECK_CLEARANCE);
    }
}

static __inline__ void update_flame_world_height(ActorRecord *body, ObjectPosition *position,
                                                 SpriteFrameState *sprite, ActorRecord *actor) {
    /* Rebase on a valid tile-centre sample without moving Flame in world space. */
    if (actor->creature.state_flags & ACTOR_REFRESH_GROUND) {
        s16 tile_height;

        actor->creature.state_flags &= ~ACTOR_REFRESH_GROUND;
        tile_height = sample_terrain_surface_height(tile_center(sprite->tile_x),
                                                    tile_center(sprite->tile_y),
                                                    actor->creature.ground_height - HEIGHT_STEP);
        if (tile_height < TERRAIN_NO_FLOOR) {
            body->height_offset.parts.high += actor->creature.ground_height - tile_height;
            actor->creature.ground_height = tile_height;
        }
    }

    position->z.w.i = actor->creature.ground_height + body->height_offset.parts.high -
                      body->tail.scratch.flame.bob_offset.w.i;
}

/* Runs actor callbacks and updates child sprite colors, facing, animation, motion, and ground contact. */
void update_flame_motion_and_facing(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite) {
    /* The action body and the actor whose status the callbacks read are the same record. */
    /* BYTES: With one name for both, the routine does not match. */
    ActorRecord *actor = body;
    BlockSpriteBody *child = NODE_BODY(body->action_data.nodes[FLAME_CHILD_PAIR]);
    SpriteFrameState *entries = child->entries;
    s16 previous_turn_updates;

    /* For any handler except the turn dispatcher, close path choice and keep the queued steps. */
    if (g_dungeon_status.flags & TURN_ACTORS_CHOOSE) {
        if (body->action_callback.handler == update_flame_turn) {
            body->action_callback.handler(body, position, sprite, actor);
        } else {
            body->creature.movement_queue_state &= PATH_LENGTH_MASK;
        }
        return;
    }

    /* Recheck placement if the pending count changes across these callbacks. */
    previous_turn_updates = actor->creature.pending_turn_updates;
    if (refresh_actor_facing_and_lifecycle(body, position, sprite, actor) != 0) {
        /* The lifecycle update handles actors whose motion is held. */
        return;
    }

    /* The handler can change which indexed action runs next. */
    if (body->action_callback.handler != NULL) {
        body->action_callback.handler(body, position, sprite, actor);
    }
    flame_callbacks[body->action_id](body, position, sprite, actor);

    if (previous_turn_updates != actor->creature.pending_turn_updates) {
        try_move_actor_to_valid_position(body, position, sprite, actor);
    }

    advance_flame_motion(body, position, actor);

    /* The two sprites of the first child still need updating offscreen. */
    if (actor->creature.state_flags & ACTOR_ASLEEP) {
        update_sleeping_flame_pair(body, child, entries);
    } else {
        update_awake_flame_pair(body, child, entries);
    }

    /* BYTES: One contact call after the branches does the same, but does not match. */
    if (!(sprite->flags & SPRITE_OFFSCREEN)) {
        update_visible_flame_sprite(body, sprite, actor);
        update_flame_ground_contact(body, position, sprite, actor);
    } else {
        update_offscreen_flame_animation_flags(sprite);
        update_flame_ground_contact(body, position, sprite, actor);
    }

    update_flame_world_height(body, position, sprite, actor);
    sprite->flags |= SPRITE_UPDATED_THIS_FRAME;
}

static __inline__ void carry_out_flame_action(enum TurnActionCode action,
                                              ActorRecord *body, ObjectPosition *position,
                                              SpriteFrameState *sprite, ActorRecord *actor) {
    switch (action) {
    case TURN_ACTION_ATTACK:
    case TURN_ACTION_SPECIAL:
        if (try_flame_attack(body, position, sprite, actor) == MONSTER_ATTACK_REJECTED) {
            begin_monster_attack_without_gravity(body, position, sprite, actor);
        }
        return;

    case TURN_ACTION_WAIT:
        update_actor_status_and_mp(actor);
        return;

    case TURN_ACTION_COMBINED_1:
    case TURN_ACTION_COMBINED_2:
    case TURN_ACTION_COMBINED_3:
        if (look_at_player_and_get_action(actor, sprite) != ACTOR_STATE_ATTACK) {
            update_actor_status_and_mp(actor);
            return;
        }
        /* Fall through to cast. */
    case TURN_ACTION_ABILITY_1:
    case TURN_ACTION_ABILITY_2:
    case TURN_ACTION_ABILITY_3:
        begin_actor_spell_action(body, position, sprite,
                                 flame_spell_direction_frames, update_flame_turn);
        return;

    case TURN_ACTION_MOVE:
    default:
        choose_flame_move(body, position, sprite, actor);
        return;
    }
}

/* Flame keeps its bob in the tail and still updates its room after a replacement request. */
void update_flame_turn(ActorRecord *body, ObjectPosition *position,
                       SpriteFrameState *sprite, ActorRecord *actor) {
    if (g_dungeon_status.flags & TURN_ACTORS_MOVE) {
        follow_turn_path(body, position, sprite, actor, advance_flame_path_step);
        return;
    }

    if (actor->creature.mp == 0) {
        begin_actor_out_of_mp(body, position, sprite, actor);
        if (sprite->frameTable != flame_sleep_direction_frames) {
            SELECT_VIEW_FRAMES(sprite, flame_reset_direction_frames, actor->creature.facing);
        }
        return;
    }

    if (actor->creature.state_flags & ACTOR_ASLEEP) {
        if (sprite->frameTable == flame_sleep_direction_frames) {
            hold_sleep(body, actor, ACTOR_REST_WAIT);
            return;
        }
        if (try_begin_actor_sleep(body, position, sprite, flame_reset_direction_frames) != 0) {
            return;
        }
    }

    if (!(g_dungeon_status.flags & TURN_ACTORS_CHOOSE)) {
        if (actor->creature.state_flags & ACTOR_PUSH_PENDING) {
            begin_pushed_actor_move(body, position, sprite, actor);
            return;
        }

        mark_idle(body);
        if (sprite->frameTable != flame_direction_frames) {
            start_hover_frames(sprite, actor, flame_direction_frames);
            body->tail.scratch.flame.bob_offset.w.i = 0;
            body->tail.scratch.flame.bob_frame = 0;
        }
        resume_hover(body, actor);

        if (actor->creature.hp_delta != 0 &&
            apply_healing_or_begin_recoil(
                body, position, sprite, flame_hurt_direction_frames) != 0) {
            return;
        }

        if (actor->creature.state_flags & ACTOR_LIFTED) {
            begin_carried_actor_state(body, position, sprite, actor);
            body->height_offset.parts.high -= body->tail.scratch.flame.bob_offset.w.i;
            body->tail.scratch.flame.bob_offset.w.i = 0;
            body->tail.scratch.flame.bob_frame = 0;
            update_carried_flame(body, position, sprite, actor);
            return;
        }

        if (level_up_and_check_replacement(body, position, sprite, actor)) {
            wait_to_begin_flame_replacement(body, position, sprite, actor);
        }
    }

    if (update_room_and_check_turn(sprite, actor)) {
        if (actor->creature.state_flags & ACTOR_PARALYZED) {
            update_actor_status_and_mp(actor);
            return;
        }
        if (!on_player_tile(sprite)) {
            if (!action_pending(actor)) {
                if (defer_turn_choice(actor) ||
                    resolve_flame_turn_choice(body, position, sprite, 0) == 0) {
                    return;
                }
                actor->creature.action_flags |= ACTOR_ACTION_AUTOMATIC;
            }
            if (action_pending(actor)) {
                carry_out_flame_action(actor->creature.action_flags & ACTOR_ACTION_CODE_MASK,
                                       body, position, sprite, actor);
                return;
            }
        }
        choose_flame_move(body, position, sprite, actor);
        return;
    }

    look_at_nearby_player_when_idle(actor, sprite);
}

/* Advances one stored path step, updates occupied tiles and facing, and sets the movement delay. */
void advance_flame_path_step(ActorRecord *body, ObjectPosition *unused_position, SpriteFrameState *sprite,
                             ActorRecord *actor) {
    s32 step_count;
    u8 *direction_table;
    s32 old_x;
    s32 old_y;
    s32 new_x;
    s32 new_y;
    s32 tile_mask;

    if ((s8)actor->creature.movement_queue_state <= 0) {
        return;
    }
    if (actor->creature.movement_queue_state <= actor->creature.action_param) {
        return;
    }

    direction_table = sprite->frameTable;
    if (direction_table != flame_direction_frames) {
        SELECT_VIEW_FRAMES(sprite, flame_direction_frames, actor->creature.facing);
    }

    old_x = sprite->tile_x;
    old_y = sprite->tile_y;
    tile_mask = TILE_OTHER_SIDE_COUNT_MASK;
    if (actor->creature.state_flags & ACTOR_PLAYER_SIDE) {
        tile_mask = TILE_PLAYER_SIDE_COUNT_MASK;
    }
    update_map_cell_flags_with_item_limit(old_x, old_y, tile_mask);

    sprite->tile_x =
        actor->creature.path_x[actor->creature.action_param];
    sprite->tile_y =
        actor->creature.path_y[actor->creature.action_param];
    actor->creature.action_param++;

    new_x = sprite->tile_x;
    new_y = sprite->tile_y;
    tile_mask = TILE_OTHER_SIDE_COUNT_MASK;
    if (actor->creature.state_flags & ACTOR_PLAYER_SIDE) {
        tile_mask = TILE_PLAYER_SIDE_COUNT_MASK;
    }
    set_tile_flags_or_count_occupant(new_x, new_y, tile_mask);

    actor->creature.facing = get_rounded_facing_and_rounding_flag(
        old_x, old_y, sprite->tile_x, sprite->tile_y,
        &body->action_state_flags);
    actor->creature.state_flags |= ACTOR_REFRESH_GROUND;
    body->action_id = ACTOR_STATE_WALK;
    body->action_callback.handler = NULL;

    if (g_dungeon_status.flags & TURN_FAST) {
        body->action_timer = 0;
        return;
    }

    body->action_timer = 8;
    step_count = actor->creature.movement_queue_state;
    if (step_count > 0) {
        body->action_timer = 8 / step_count;
    }
}

void choose_flame_move(ActorRecord *body, ObjectPosition *position,
                       SpriteFrameState *sprite, ActorRecord *actor) {
    s16 limit_detour = 0;
    u32 actor_flags;
    /* BYTES: The turn, then the floor height. A second local compiles to other code. */
    s16 turn_or_height;
    ActorRecord *neighbor;

    if ((g_dungeon_status.flags & TURN_ACTORS_DONE) || path_choice_closed(actor)) {
        if (actor->creature.ai_mode >= FAMILIAR_SUPPORTS ||
            try_flame_attack(body, position, sprite, actor) == MONSTER_ATTACK_REJECTED) {
            update_actor_status_and_mp(actor);
        } else {
            order_attack_if_active(actor);
        }
        return;
    }

    if (!(g_dungeon_status.flags & TURN_ACTORS_CHOOSE)) {
        return;
    }

    actor_flags = refresh_player_awareness(body, sprite, actor,
                                           NOTICE_RANGE_TILES, FORGET_RANGE_TILES);

    /* Confusion looks in all directions. Blindness alone only checks ahead. */
    if (actor_flags & (ACTOR_BLIND | ACTOR_CONFUSED)) {
        if (actor_flags & ACTOR_CONFUSED) {
            neighbor = adjacent_actor(actor, sprite);
            if (neighbor != NULL) {
                face_neighbor_and_stop(body, sprite, actor, neighbor);
                return;
            }
            roll_confused_turn(actor);
        } else if (actor_ahead(actor, sprite) != NULL) {
            close_path_choice(actor);
            return;
        }
    } else if (actor_flags & ACTOR_PLAYER_SIDE) {
        if (!action_pending(actor)) {
            if (actor_flags & ACTOR_PLAYER_AWARE) {
                s32 direction = formation_direction(actor);
                u16 formation_x = reference_tile_object.tile_x + dir_step_x[direction];
                u16 formation_y = reference_tile_object.tile_y + dir_step_y[direction];

                if (sprite->tile_x == formation_x && sprite->tile_y == formation_y) {
                    close_path_choice(actor);
                    return;
                }

                if (approach_formation_hovering(body, sprite, actor, formation_x, formation_y)) {
                    limit_detour = 1;
                }
            } else {
                choose_route_heading(body, sprite, actor);
            }
        }
    } else if (sprite->room_index >= 0 && has_holy_beam(sprite->room_index)) {
        /* Holy Beam takes priority even with an action pending. */
        choose_route_heading(body, sprite, actor);
    } else if (!action_pending(actor)) {
        /* Check the current facing before turning toward the player. */
        neighbor = actor_ahead(actor, sprite);
        if (neighbor != NULL && (neighbor->creature.state_flags & ACTOR_PLAYER_SIDE) &&
            within_drop_limit(neighbor, actor) && side_heights_clear(actor, sprite)) {
            close_path_choice(actor);
            return;
        }

        if (actor->creature.state_flags & ACTOR_PLAYER_AWARE) {
            face_player(body, sprite, actor);
            if (beside_player(sprite) && within_drop_limit(primary_actor_record, actor) &&
                side_heights_clear(actor, sprite)) {
                close_path_choice(actor);
                return;
            }
        } else {
            choose_route_heading(body, sprite, actor);
        }
    }

    for (turn_or_height = 0; turn_or_height < DIRECTION_COUNT; turn_or_height++) {
        s32 heading = actor->creature.facing;
        s16 trial_angle;

        if (rounded_up(body)) {
            trial_angle = heading - heading_offset(turn_or_height);
        } else {
            trial_angle = heading + heading_offset(turn_or_height);
        }

        if (hover_step_clearance(trial_angle, sprite, actor) > MOVE_BLOCKED) {
            if (turn_or_height >= NEAR_PLAYER_OPTIONS && limit_detour) {
                close_path_choice(actor);
                return;
            }
            queue_step(actor, sprite, trial_angle);
            break;
        }

        /* A deferred actor keeps its path open. */
        if (turn_or_height == 0 && off_player_tile(sprite) &&
            try_defer_path_choice(actor)) {
            return;
        }
    }

    if (turn_or_height >= DIRECTION_COUNT) {
        finish_blocked_path(actor);
    } else if (spend_path_step(body, sprite, actor) == 0) {
        close_path_choice(actor);
    } else {
        turn_or_height = sample_terrain_surface_height(tile_center(sprite->tile_x), tile_center(sprite->tile_y),
                                                       actor->creature.ground_height - HEIGHT_STEP);
        update_path_height(actor, turn_or_height);
    }
}

/* Checks target compatibility, height, and action availability; starts an adjacent attack when allowed. */
s16 try_flame_attack(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    ActorRecord *neighbor;
    u16 status_flags;
    s32 unused[2]; /* never accessed: retail's frame reserves 8 bytes for this unused local */

    close_path_choice(actor);
    if (g_dungeon_status.flags & TURN_ACTORS_CHOOSE) {
        return MONSTER_ATTACK_DEFERRED;
    }

    neighbor = probe_directional_neighbor(actor, sprite->tile_x, sprite->tile_y, actor->creature.facing);
    if (check_entity_interaction_compatibility(actor, neighbor) == 0) {
        return MONSTER_ATTACK_REJECTED;
    }

    status_flags = g_dungeon_status.flags;
    if (status_flags & TURN_ACTORS_CHOOSE) {
        return MONSTER_ATTACK_DEFERRED;
    }
    if (!action_pending(actor) && (status_flags & TURN_PLAYER_STEP)) {
        return MONSTER_ATTACK_DEFERRED;
    }
    if ((u16)(-get_actor_height_difference(neighbor, actor) + ATTACK_HEIGHT_REACH) > ATTACK_HEIGHT_REACH * 2) {
        return MONSTER_ATTACK_REJECTED;
    }
    if (try_claim_dungeon_action_slot(actor) != 0) {
        return MONSTER_ATTACK_DEFERRED;
    }

    apply_camera_offset_and_select_target(NODE_HEADER(actor), position, CAMERA_FOLLOW_FRAMES, CAMERA_FOLLOW_DEPTH);
    if (try_claim_dungeon_action_slot(actor) == 0) {
        body->action_id = ACTOR_STATE_ATTACK;
        body->action_phase = 0;
        body->action_callback.handler = NULL;
        actor->creature.accuracy = ACCURACY_NORMAL;
        actor->creature.attack_bonus = 0;
        SELECT_VIEW_FRAMES(sprite, flame_direction_frames, actor->creature.facing);
        actor->creature.pending_turn_updates--;
        prepare_directional_attack(actor, sprite, actor->creature.facing, ATTACK_ADJACENT_TILE, NULL);
        return MONSTER_ATTACK_STARTED;
    }
    return MONSTER_ATTACK_DEFERRED;
}

/* Claims an action slot, starts the directional attack animation, and prepares its target and damage
 * state. */
void begin_monster_attack_without_gravity(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                                          ActorRecord *actor) {
    actor->creature.movement_queue_state &= PATH_LENGTH_MASK;
    if (!(g_dungeon_status.flags & TURN_ACTORS_CHOOSE) && (try_claim_dungeon_action_slot(actor) == 0)) {
        apply_camera_offset_and_select_target(NODE_HEADER(actor), position, CAMERA_FOLLOW_FRAMES, CAMERA_FOLLOW_DEPTH);
        if (try_claim_dungeon_action_slot(actor) == 0) {
            body->action_id = ACTOR_STATE_ATTACK;
            body->action_callback.handler = NULL;
            body->action_phase = ACTOR_ATTACK_STEP_ON;
            SELECT_VIEW_FRAMES(sprite, flame_attack_direction_frames, actor->creature.facing);
            actor->creature.pending_turn_updates--;
            prepare_directional_attack(actor, sprite, actor->creature.facing, ATTACK_ADJACENT_TILE, NULL);
            body->action_state_flags |= ACTION_NO_GRAVITY;
            actor->creature.accuracy = ACCURACY_NORMAL;
            actor->creature.attack_bonus = 0;
        }
    }
}

/* Chooses a monster's turn: does a wait or a move itself and returns 0; returns 1 when the caller should now carry
 * out the action. */
s16 resolve_flame_turn_choice(ActorRecord *actor, ObjectPosition *position, SpriteFrameState *sprite, s32 force_move) {
    s16 turn_choice;
    s32 result;
    ActorRecord *entity = actor;   /* the copy is load-bearing: it changes the callee-save order */

    turn_choice = choose_creature_action_unless_blocked(position, sprite, entity, NOTICE_RANGE_TILES,
                                                        FORGET_RANGE_TILES, &entity->route_room);
    if (turn_choice < 0) return 0;
    if ((s16)force_move != 0) {
        choose_flame_move(entity, position, sprite, entity);
        result = 0;
        return result;
    }
    switch (turn_choice) {
    case TURN_CHOICE_WAIT:
        entity->action_id = ACTOR_STATE_NO_OP;
        update_actor_status_and_mp(entity);
        result = 0;
        return result;
    case TURN_CHOICE_MOVE:
        choose_flame_move(entity, position, sprite, entity);
        result = 0;
        return result;
    case TURN_CHOICE_ACT:
        entity->creature.movement_queue_state &= PATH_LENGTH_MASK;
        if (has_pending_dungeon_activity(entity) != 0) {
            break;
        }
                                /* fall through */
    default:
        entity->creature.movement_queue_state &= PATH_LENGTH_MASK;
        if ((g_dungeon_status.flags & TURN_PLAYER_STEP) == 0) {
            result = 1;
            return result;
        }
        break;
    }
    result = 0;
    entity->creature.action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
    return result;
}

/* Moves a hovering monster to its tile. On arrival it pays the MP of a step and its status timers run on; unless a
 * floor trap goes off, it goes back to its behavior. In fast turns it is put at hover height at once.
 */
void walk_flame_to_tile(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    if (update_actor_movement_to_tile(body, position, sprite, actor) != 0) {
        spend_actor_mp(actor, MP_PER_STEP_OR_WAIT);
        advance_status_timers(actor);
        if (check_actor_floor_trap(sprite, actor) > 0) {
            body->action_callback.handler = update_flame_turn;
            if (g_dungeon_status.flags & TURN_FAST) {
                body->height_offset.parts.high = HOVER_HEIGHT;
            }
        }
    } else if (g_dungeon_status.flags & TURN_FAST) {
        body->height_offset.parts.high = HOVER_HEIGHT;
    }
}

/* Once a pushed monster's move is over, returns it to its normal behavior unless a floor trap goes off there.
 */
void update_pushed_flame(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    if (update_linked_actor_motion(body, position, sprite, actor)) {
        if (check_actor_floor_trap(sprite, actor) > 0) {
            body->action_callback.handler = update_flame_turn;
        }
    }
}

/* Time Flame's strike and sound, resolving damage immediately if the attack starts off screen. Recenter Flame, spend
 * 1 MP and resume action selection. */
void update_flame_attack(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    u8 *direction_frames;

    switch (body->action_phase) {
    case ACTOR_ATTACK_STEP_ON:
        body->action_phase = ACTOR_ATTACK_WIND_UP;
    /* fallthrough */
    case ACTOR_ATTACK_WIND_UP:
        if (sprite->flags & SPRITE_OFFSCREEN) {
            body->action_phase = ACTOR_ATTACK_FINISH;
            sprite->flags |= SPRITE_ANIM_DONE;
            resolve_attack_damage_and_effects(actor, sprite, actor->creature.facing, ATTACK_ADJACENT_TILE);
            return;
        }
        direction_frames = flame_attack_direction_frames;
        position->velocity_x.v = position->velocity_y.v = position->velocity_z.v = 0;
        SELECT_VIEW_FRAMES(sprite, direction_frames, actor->creature.facing);
        body->action_timer = 9;
        body->action_phase++;
        return;
    case ACTOR_ATTACK_STRIKE:
        body->action_timer--;
        if (body->action_timer > 0) {
            return;
        }
        play_sound_if_enabled(AUDIO_MONSTER_STRIKE_2);
        resolve_attack_damage_and_effects(actor, sprite, actor->creature.facing, ATTACK_ADJACENT_TILE);
        body->action_phase++;
        return;
    case ACTOR_ATTACK_FINISH:
        if (sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) {
            set_record_integer_tile_center(position, sprite->tile_x, sprite->tile_y);
            spend_actor_mp(actor, MP_POINTS(1));
            body->action_callback.handler = update_flame_turn;
            g_dungeon_status.active_actor = NULL;
            advance_status_timers(actor);
            if (actor->creature.pending_turn_updates == 0) {
                actor->creature.action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
            } else {
                actor_update_node_cursor = NODE_HEADER(actor);
            }
        }
        return;
    default:
        return;
    }
}

#define FLAME_SPELL_RELEASE_TICKS 14

/* Request the cast clip on both sprites, including on a retry. */
void update_flame_spell_cast(ActorRecord *body, ObjectPosition *position,
                             SpriteFrameState *sprite, ActorRecord *actor) {
    s16 combined_cast = SPELL_CAST_NORMAL;

    switch (body->action_phase) {
    case ACTOR_SPELL_CAST: {
        ActorAbility *ability;

        SELECT_SPELL_ABILITY(actor, ability, combined_cast);
        if (ability->id != SPELL_NONE) {
            aim_spell(body, actor, sprite, ability, combined_cast);
            body->action_state_flags |= FLAME_CAST_CLIP_DUE;

            if (!try_start_spell_effect(body, actor, ability, combined_cast)) {
                return;
            }
            start_pose_with_sound(sprite);
            start_countdown_and_advance(body, FLAME_SPELL_RELEASE_TICKS);
            return;
        }

        spend_empty_spell_turn(position, sprite, actor);
        return_from_empty_spell(body, actor, update_flame_turn);
        return;
    }

    case ACTOR_SPELL_WAIT_CD:
        if (get_cd_command_queue_depth() != 0) {
            sprite->flags |= SPRITE_ANIM_PAUSED;
            return;
        }
        resume_pose_and_advance(body, sprite);
        /* Fall through so the next phase starts this tick. */

    case ACTOR_SPELL_FINISH:
        advance_spell_countdown(body, sprite);
        if (!spell_pose_ended(sprite)) {
            return;
        }
        stop_at_tile_center(position, sprite);
        select_view_frames_if_changed(sprite, actor, flame_direction_frames);

        if (action_slot_occupied()) {
            return;
        }
        finish_turn_spending_if_left(body, sprite, actor, update_flame_turn);
        return;
    }
}

/* Applies the HP change with a slowing knockback; at zero HP starts the defeat sequence, else brings the actor back
 * to its tile and resumes its actions. */
void update_flame_recoil(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    s16 timer;
    s32 direction;
    ObjectNodeHeader *owner_node;

    direction = FACING_DIRECTION(actor->creature.movement_facing);
    switch (body->action_phase) {
    case ACTOR_RECOIL_HIT:
        apply_actor_hp_delta(actor);
        position->velocity_x.v =
            dir_step_x[direction] << 18;
        position->velocity_y.v =
            dir_step_y[direction] << 18;
        body->action_phase++;

        if (actor->creature.hp == 0) {
            position->velocity_x.v = position->velocity_y.v = position->velocity_z.v = 0;
            begin_actor_defeat_with_frames(body, position, sprite, flame_direction_frames);
            return;
        }
        if (sprite->flags & SPRITE_OFFSCREEN) {
            body->action_timer = 0;
            body->action_phase = ACTOR_RECOIL_SETTLE;
            return;
        }
        if (actor->creature.state_flags & (ACTOR_MP_EMPTY | ACTOR_PARALYZED | ACTOR_ASLEEP)) {
            timer = ACTOR_RECOIL_FALLBACK_TICKS;
        } else {
            timer = RECOIL_WAIT_FOR_ANIMATION;
        }
        body->action_timer = timer;
        position->velocity_x.v -= position->velocity_x.v / 4;
        position->velocity_y.v -= position->velocity_y.v / 4;
                        /* fall through */

    case ACTOR_RECOIL_SLIDE:
        position->velocity_x.v -=
            dir_step_x[direction] << 14;
        position->velocity_y.v -=
            dir_step_y[direction] << 14;
        if (body->action_timer > RECOIL_WAIT_DONE) {
            body->action_timer--;
        } else if (sprite->flags & SPRITE_ANIM_DONE) {
            body->action_timer = RECOIL_WAIT_DONE;
        }
        if (body->action_timer != RECOIL_WAIT_DONE) {
            return;
        }
        if (actor->creature.hp == 0) {
            body->action_phase = ACTOR_DEFEAT_WAIT;
            position->velocity_z.v = 0;
            position->velocity_y.v = 0;
            position->velocity_x.v = 0;
            begin_actor_defeat_with_frames(body, position, sprite, flame_reset_direction_frames);
            return;
        }
        body->action_timer = 8;
        body->action_phase++;
        return;

    case ACTOR_RECOIL_SETTLE:
        if (body->action_timer != 0) {
            s32 target_x;
            s32 current_x;
            s32 target_y;
            s32 current_y;

            target_x = tile_origin(sprite->tile_x);
            current_x = position->x.w.i - TILE_SIZE / 2;

            position->velocity_x.v = ((target_x - current_x) << 15) >> 1;
            target_y = tile_origin(sprite->tile_y);
            current_y = position->y.w.i - TILE_SIZE / 2;

            position->velocity_y.v = ((target_y - current_y) << 15) >> 1;
            position->velocity_x.v += position->velocity_x.v >> 1;
            position->velocity_y.v += position->velocity_y.v >> 1;
        }
        body->action_timer--;
        if (body->action_timer > 0) {
            return;
        }
        position->velocity_x.v = position->velocity_y.v = position->velocity_z.v = 0;
        set_record_integer_tile_center(position, sprite->tile_x, sprite->tile_y);

        owner_node = g_dungeon_status.pending_display_owner;
        if (owner_node == NODE_HEADER(actor)) {
            g_dungeon_status.pending_display_owner = DISPLAY_OWNER_DONE(owner_node);
        }
        body->action_callback.handler = update_flame_turn;
        return;

    default:
        return;
    }
}

/* Fades the actor and its child sprites after defeat, awards experience, clears tile occupancy, and
 * unlinks it. */
void update_flame_defeat(ActorRecord *body, ObjectPosition *unused_position, SpriteFrameState *sprite,
                         ActorRecord *actor) {
    BlockSpriteBody *sprite_group = NULL;
    s32 group_index;
    s32 sprite_index;

    switch (body->action_phase) {
    case ACTOR_DEFEAT_WAIT:
        if ((s16)g_dungeon_status.activity_counts.parts.pending_action_count != 0) {
            break;
        }
        body->action_phase = ACTOR_DEFEAT_ANNOUNCE;
    /* fallthrough */
    case ACTOR_DEFEAT_ANNOUNCE:
        if (actor->creature.property_flags & ACTOR_PARTY_MEMBER) {
            if (!(actor->creature.property_flags & ACTOR_STAND_IN)) {
                announce_familiar_defeat(actor);
            }
        }
        play_sound_if_enabled(AUDIO_DEFEAT);

        sprite->tpage_abr = BLEND_ADD_QUARTER;
        sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
        body->action_state_flags &= ~FLAME_CLIPS_REPEAT;
        for (group_index = 0; group_index < body->action_count; group_index++) {
            sprite_group = NODE_BODY(body->action_data.nodes[group_index]);
            for (sprite_index = 0; sprite_index < sprite_group->entry_count; sprite_index++) {
                SpriteFrameState *part = &sprite_group->entries[sprite_index];

                part->color.word = COLOR_WHITE;
                select_sprite_entry(part, FLAME_CLIP_DEFEAT, 0);
            }
        }
        body->action_phase++;
        break;

    case ACTOR_DEFEAT_PLAY_OUT:
        for (group_index = 0; group_index < body->action_count; group_index++) {
            sprite_group = NODE_BODY(body->action_data.nodes[group_index]);
            for (sprite_index = 0; sprite_index < sprite_group->entry_count; sprite_index++) {
                sprite_group->entries[sprite_index].color.word -= 0x101010;
            }
        }
        if (sprite_group->entries[0].flags & SPRITE_ANIM_DONE) {
            SELECT_VIEW_FRAMES(sprite, flame_reset_direction_frames, actor->creature.facing);
            body->action_timer = COLOR_NEUTRAL_LEVEL;
            body->action_phase++;
        }
        break;

    case ACTOR_DEFEAT_FADE_OUT:
        actor->creature.state_flags |= ACTOR_NO_STATUS_TINT;
        sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = body->action_timer;
        body->action_timer -= 16;
        if (sprite->color.c.r != 0) {
            break;
        }
        if (g_dungeon_status.pending_display_owner == NODE_HEADER(actor)) {
            g_dungeon_status.pending_display_owner = DISPLAY_OWNER_DONE(g_dungeon_status.pending_display_owner);
        }
        distribute_experience_and_report_gains(actor);
        detach_record_and_update_slot_state(actor);
        update_map_cell_flags_with_item_limit(sprite->tile_x, sprite->tile_y,
                                              (actor->creature.state_flags & ACTOR_PLAYER_SIDE)
                                                  ? TILE_PLAYER_SIDE_COUNT_MASK
                                                  : TILE_OTHER_SIDE_COUNT_MASK);
        unlink_entity_node(actor);
        NODE_MARK_REMOVE(actor);
        break;
    }
}

/* Runs the shared hop and shrink update, then clears the high half of the stored bob offset of the Flame. */
void update_flame_recall(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    update_actor_hop_and_shrink(body, position, sprite, actor);
    body->tail.scratch.flame.bob_offset.w.i = 0;
}

/* Runs the shared actor removal sequence with the supplied callback arguments. */
void update_flame_removal(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    advance_actor_removal(body, position, sprite, actor);
}

/* Runs update_actor_hop_and_grow and installs update_flame_turn when it returns nonzero. */
void update_flame_arrival(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    if (update_actor_hop_and_grow(body, position, sprite, actor)) {
        body->action_callback.handler = update_flame_turn;
    }
}

/* Keeps Flame asleep, passing its turns with a 1 in 8 chance to wake near the player, then sets it hovering again
 * and resumes its actions. */
void update_sleeping_flame(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    ObjectPosition *motion = position;
    s32 entity_flags;
    u16 height_offset;
    u16 bob_offset;
    u32 updated_flags;

    switch (body->action_phase) {
    case ACTOR_REST_BEGIN:
        if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }
        SELECT_VIEW_FRAMES(sprite, flame_sleep_direction_frames, actor->creature.facing);
        body->action_timer = 0;

        g_dungeon_status.activity_counts.parts.pending_action_count--;
        body->action_phase++;
        return;

    case ACTOR_REST_WAIT:
        if (get_entity_effect_value(&actor->creature, STATUS_SLEEP) == 0) {
            SELECT_VIEW_FRAMES(sprite, flame_sleep_direction_frames, actor->creature.facing);
            actor->creature.state_flags |= ACTOR_HOVERING;
            if (!(sprite->flags & SPRITE_OFFSCREEN)) {

                g_dungeon_status.activity_counts.parts.pending_action_count++;
                body->action_phase++;
                return;
            }
            actor->creature.state_flags &= ~ACTOR_ASLEEP;
            body->action_callback.handler = update_flame_turn;
            return;
        }

        if (g_dungeon_status.flags & TURN_ACTORS_MOVE) {
            return;
        }
        if (actor->creature.hp_delta != 0) {
            if (apply_healing_or_begin_recoil(body, motion, sprite, NULL) != 0) {
                return;
            }
        }
        if (actor->creature.mp == 0) {
            if (g_dungeon_status.flags & (TURN_ACTORS_CHOOSE | TURN_PLAYER_STEP)) {
                return;
            }
            begin_actor_out_of_mp(body, motion, sprite, actor);
            return;
        }
        if (has_pending_actor_or_turn_action(actor) != 0) {
            return;
        }
        entity_flags = actor->creature.state_flags;
        if (entity_flags & ACTOR_PUSH_PENDING) {
            begin_pushed_actor_move(body, motion, sprite, actor);
            return;
        }
        if (entity_flags & ACTOR_LIFTED) {

            begin_carried_actor_state(body, motion, sprite, actor);
            height_offset = body->height_offset.parts.high;
            bob_offset = body->tail.scratch.flame.bob_offset.w.i;
            body->tail.scratch.flame.bob_offset.w.i = 0;
            body->tail.scratch.flame.bob_frame = 0;
            body->height_offset.parts.high = height_offset - bob_offset;
            update_carried_flame(body, motion, sprite, actor);
            return;
        }
        if (actor->creature.pending_turn_updates == 0) {
            return;
        }
        if (has_pending_actor_or_turn_action(actor) != 0) {
            ActorRecord *primary_actor = primary_actor_record;

            if (move_actor_after_in_turn_order(actor,
                                               NODE_BODY(primary_actor->creature.previous_actor_header)) != 0) {
                return;
            }
        }
        update_actor_status_and_mp(actor);
        on_actor_status_updated(actor);
        if (get_entity_effect_value(&actor->creature, STATUS_SLEEP) != 0) {
            SpriteFrameState *player_sprite = &reference_tile_object;
            s8 room_index = sprite->room_index;

            if (((room_index == player_sprite->room_index) && (room_index >= 0)) ||
                (get_tile_chebyshev_distance(player_sprite, sprite) < WAKE_RANGE_TILES)) {
                if (!(generate_random_value() & SLEEP_WAKE_ROLL_MASK)) {
                    end_actor_status_effects(actor, STATUS_SLEEP);
                }
            }
        }
        if (get_entity_effect_value(&actor->creature, STATUS_SLEEP) != 0) {
            return;
        }
        SELECT_VIEW_FRAMES(sprite, flame_sleep_direction_frames, actor->creature.facing);

        updated_flags = actor->creature.state_flags;
        updated_flags |= ACTOR_HOVERING;
        actor->creature.state_flags = updated_flags;
        if (sprite->flags & SPRITE_OFFSCREEN) {
            actor->creature.state_flags &= ~ACTOR_ASLEEP;
            body->action_callback.handler = update_flame_turn;
            return;
        }

        g_dungeon_status.activity_counts.parts.pending_action_count++;

        body->action_phase++;
        return;

    case ACTOR_REST_END:
        if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }

        g_dungeon_status.activity_counts.parts.pending_action_count--;

        actor->creature.state_flags &= ~ACTOR_ASLEEP;

        body->action_callback.handler = update_flame_turn;

        return;
    }
}

/* Waits for MP recovery while processing actor status, then restores the normal animation and movement. */
void wait_flame_mp_recovery(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    DungeonGlobalStatus *dungeon_status;
    u32 actor_flags;

    switch (body->action_phase) {
    case ACTOR_REST_BEGIN: {
        DungeonGlobalStatus *global_status;
        u8 *direction_anims;

        if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }

        global_status = &g_dungeon_status;
        global_status->activity_counts.parts.pending_action_count--;
        direction_anims = flame_sleep_direction_frames;
        SELECT_VIEW_FRAMES(sprite, direction_anims, actor->creature.facing);
        body->action_phase++;
        return;
    }
    case ACTOR_REST_WAIT:
        if (actor->creature.mp != 0) {
            DungeonGlobalStatus *status_page;

            SELECT_VIEW_FRAMES(sprite, flame_reset_direction_frames, actor->creature.facing);
            actor->creature.state_flags |= ACTOR_HOVERING;
            status_page = &g_dungeon_status;
            status_page->activity_counts.parts.pending_action_count++;
            body->action_phase++;
            return;
        }

        dungeon_status = &g_dungeon_status;
        if (dungeon_status->flags & TURN_ACTORS_MOVE) {
            return;
        }

        if (actor->creature.hp_delta != 0) {
            if (apply_healing_or_begin_recoil(body, position, sprite, NULL) != 0) {
                return;
            }
        }

        if (has_pending_actor_or_turn_action(actor) != 0) {
            return;
        }

        actor_flags = actor->creature.state_flags;
        if (actor_flags & ACTOR_PUSH_PENDING) {
            begin_pushed_actor_move(body, position, sprite, actor);
            return;
        }

        if (actor_flags & ACTOR_LIFTED) {
            u16 height_offset;
            u16 bob_offset;

            begin_carried_actor_state(body, position, sprite, actor);
            height_offset = body->height_offset.parts.high;
            bob_offset = body->tail.scratch.flame.bob_offset.w.i;
            body->tail.scratch.flame.bob_offset.w.i = 0;
            body->tail.scratch.flame.bob_frame = 0;
            body->height_offset.parts.high = height_offset - bob_offset;
            update_carried_flame(body, position, sprite, actor);
            return;
        }

        if (actor->creature.pending_turn_updates == 0) {
            return;
        }
        if (has_pending_actor_or_turn_action(actor) != 0) {
            if (move_actor_after_in_turn_order(actor,
                                               NODE_BODY(primary_actor_record->creature.previous_actor_header)) != 0) {
                return;
            }
        }

        update_actor_status_and_mp(actor);
        on_actor_status_updated(actor);
        if (actor->creature.mp == 0) {
            return;
        }

        SELECT_VIEW_FRAMES(sprite, flame_reset_direction_frames, actor->creature.facing);
        actor->creature.state_flags |= ACTOR_HOVERING;
        dungeon_status->activity_counts.parts.pending_action_count++;
        body->action_phase++;
        return;
    case ACTOR_REST_END:
        if (sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) {
            DungeonGlobalStatus *global_status;

            global_status = &g_dungeon_status;
            global_status->activity_counts.parts.pending_action_count--;
            actor->creature.state_flags &= ~(ACTOR_ASLEEP | ACTOR_MP_EMPTY);
            body->action_callback.handler = update_flame_turn;
        }

        return;
    default:
        return;
    }
}

/*
 * Follows the carrier while the actor is lifted, swapping the alternate frames back if it is awake and has MP. Once
 * set down, resumes flame actions if the floor trap check is positive.
 */
void update_carried_flame(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    if (update_carried_actor(body, position, sprite, actor) != 0) {
        if (check_actor_floor_trap(sprite, actor) > 0) body->action_callback.handler = update_flame_turn;
    } else if (sprite->frameTable == flame_sleep_direction_frames &&
               !(actor->creature.state_flags & (ACTOR_MP_EMPTY | ACTOR_ASLEEP))) {
        SELECT_VIEW_FRAMES(sprite, flame_direction_frames, actor->creature.facing);
    }
}

/* Once a thrown monster's flight is over, returns it to its normal behavior unless a floor trap goes off there.
 */
void update_thrown_flame(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    if (update_thrown_actor_travel(body, position, sprite, actor)) {
        if (check_actor_floor_trap(sprite, actor) > 0) {
            body->action_callback.handler = update_flame_turn;
        }
    }
}

/*
 * Runs interpolate_actor_to_terrain_tile and installs update_flame_turn when it returns
 * nonzero.
 */
void settle_flame_on_free_tile(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                               ActorRecord *actor) {
    if (interpolate_actor_to_terrain_tile(body, position, sprite, actor)) {
        body->action_callback.handler = update_flame_turn;
    }
}

/* Runs update_actor_random_warp and installs update_flame_turn when it returns nonzero. */
void update_flame_random_warp(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                              ActorRecord *actor) {
    if (update_actor_random_warp(body, position, sprite, actor)) {
        body->action_callback.handler = update_flame_turn;
    }
}

/* Runs update_actor_fade_in and installs update_flame_turn when it returns nonzero. */
void update_flame_fade_in(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    if (update_actor_fade_in(body, position, sprite)) {
        body->action_callback.handler = update_flame_turn;
    }
}

/* Draws the visible sprites of the linked chain, all with the same vertical vertex offset. */
s32 project_flame_sprite_chain(MonsterTintTransition *initial_payload, ObjectPosition *position,
                               SpriteFrameState *sprite) {
    void *payload = initial_payload;
    SpriteQuadScratch *scratch = SPRITE_SCRATCH;
    ObjectNodeHeader *next_node;

    for (;;) {
        scratch->vertex_y_offset = flame_sprite_vertex_y_offset[0];

        if (!(sprite->flags & SPRITE_HIDDEN)) {
            project_sprite_commands(payload, position, sprite, sprite->depth_bias);
        }

        next_node = NODE_HEADER(payload)->chain_next;
        if (next_node == NULL) {
            return 0;
        }
        payload = NODE_BODY(next_node);
        position = next_node->position;
        sprite = next_node->sprite;
    }
}

/* Projects linked effects and queues brightness-scaled point and drawing-mode packets by depth. */
s32 append_linked_shaded_point_packets(PointRecord *point, ObjectPosition *position) {
    GameWork *work = &g_game_work;
    GpuContext *context = work->draw_buffer;
    SpriteQuadScratch *scratch = SPRITE_SCRATCH;
    PointPacket *packet;
    DR_MODE *mode;
    ObjectNodeHeader *next_node;

    scratch->packet_cursor = context->packetCursor;
    scratch->ordering_table = &context->orderTag[GPU_ORDER_DEPTH_BASE];

    for (;;) {
        packet = scratch->packet_cursor;
        scratch->position.vx = position->x.w.i;
        scratch->position.vy = position->y.w.i;
        scratch->position.vz = position->z.w.i;
        scratch->packet_cursor = packet + 1;
        scratch->sort_depth = RotTransPers(&scratch->position, &packet->xy, &scratch->depth_cue, &scratch->gte_flag);

        if (scratch->sort_depth < GPU_ORDER_DEPTH_LIMIT) {
            packet->color.word = point->color;
            packet->color.c.r = packet->color.c.r * point->brightness / 256;
            packet->color.c.g = packet->color.c.g * point->brightness / 256;
            packet->color.c.b = packet->color.c.b * point->brightness / 256;
            setlen(packet, GPU_TILE_1_LENGTH);
            packet->color.c.cd = GPU_TILE_1 | GPU_CODE_SEMI_TRANS;
            addPrim(&scratch->ordering_table[scratch->sort_depth], packet);

            mode = scratch->packet_cursor;
            scratch->packet_cursor = mode + 1;
            SetDrawMode(mode, 0, GPU_DITHER_OFF, GetTPage(TEXTURE_4BIT, BLEND_RATE_ADD, 0, 0), NULL);
            addPrim(&scratch->ordering_table[scratch->sort_depth], mode);
        }

        next_node = NODE_HEADER(point)->chain_next;
        if (next_node == NULL) {
            break;
        }
        point = NODE_BODY(next_node);
        position = next_node->position;
    }

    work->draw_buffer->packetCursor = scratch->packet_cursor;
    return 0;
}

/* Raises the point with jitter and drifts it in its direction, more slowly as it dims. Removes it once it has dimmed
 * out or its sprite is marked off screen. */
void update_jittered_shaded_point(PointRecord *point, ObjectPosition *position, SpriteFrameState *sprite) {
    s32 random_value;
    s32 next_z;

    position->x.v += ((dir_step_x[point->direction] * point->brightness) << 7) + (rand() & 0x7FFF);
    position->y.v += ((dir_step_y[point->direction] * point->brightness) << 7) + (rand() & 0x7FFF);
    random_value = rand();
    next_z = position->z.v + 0xFFFE0000;
    position->z.v = next_z - (random_value & 0xFFF);
    point->brightness -= 8;
    if ((point->brightness <= 0) || (sprite->flags & SPRITE_OFFSCREEN)) {
        NODE_MARK_REMOVE(point);
    }
}

/* Creates a shaded point effect at a randomized offset from its owner with the supplied color and
 * brightness. */
void spawn_jittered_shaded_point(
    ObjectNodeHeader *source_obj,
    s16 direction,
    s32 point_color,
    s16 brightness,
    s16 x_offset,
    s16 y_offset,
    s16 z_offset) {
    u32 color = point_color;
    ObjectNodeHeader *point_node;
    PointRecord *point;
    s32 x_jitter;
    s32 y_jitter;
    s32 z_jitter;
    s16 x_bias;
    s16 y_bias;
    s16 z_bias;
    s16 x_pos;
    s16 y_pos;
    s16 z_pos;
    s32 (*draw_callback)(PointRecord *, ObjectPosition *);
    ObjectPosition *x_dest;
    ObjectPosition *y_dest;
    ObjectPosition *z_dest;

    point_node = alloc_list_node(NODE_WITH_PLAIN_SPRITE | NODE_EVICTABLE, &source_obj->next);
    if (point_node != NULL) {
        point_node->update_callback = update_jittered_shaded_point;
        x_jitter = rand() & 0x1F;
        x_pos = source_obj->position->x.w.i;
        x_dest = point_node->position;
        x_pos += x_jitter;
        x_bias = x_offset - 16;
        x_pos += x_bias;
        x_dest->x.w.i = x_pos;

        y_jitter = rand() & 0x1F;
        y_pos = source_obj->position->y.w.i;
        y_dest = point_node->position;
        y_pos += y_jitter;
        y_bias = y_offset - 16;
        y_pos += y_bias;
        y_dest->y.w.i = y_pos;

        z_jitter = rand();
        draw_callback = append_linked_shaded_point_packets;
        z_pos = source_obj->position->z.w.i;
        z_jitter &= 0x1F;
        point = NODE_BODY(point_node);
        z_dest = point_node->position;
        z_pos += z_jitter;
        z_bias = z_offset - 16;
        z_pos += z_bias;
        z_dest->z.w.i = z_pos;
        point->direction = direction;
        point->brightness = brightness;
        register_node(point_node, draw_callback);
        point->color = color;
    }
}

/* Byte reservation for one ShadedSpriteQuadPacket in the packet buffer. */
/* Advance the packet cursor past the four textured and shaded corners and their tag */
#define SHADED_SPRITE_QUAD_BYTES 0x34

/* Projects an effect quad and queues a coloured textured polygon if its depth is in range and a corner is near
 * the screen. */
void project_and_queue_textured_quad(FlameStripPiece *quad, ObjectPosition *position, SpriteFrameState *sprite,
                                     s16 depth_bias) {
    GpuContext *packet_context;
    ShadedQuadScratch *scratch = SHADED_QUAD_SCRATCH;
    ShadedSpriteQuadPacket *packet;
    void *packet_data;
    SpritePartTexture *texture;
    s32 ot_index;
    u16 draw_flags;
    u8 primitive_code;
    MATRIX view_matrix;

    GpuContext *context = g_game_work.draw_buffer;

    scratch->ordering_table = &context->orderTag[GPU_ORDER_DEPTH_BASE];
    scratch->local_matrix.t[0] = position->x.w.i;
    scratch->local_matrix.t[1] = position->y.w.i;
    scratch->local_matrix.t[2] = position->z.w.i;
    sprite->flags |= SPRITE_OFFSCREEN;

    PushMatrix();

    scratch->scale.vx = scratch->scale.vy = scratch->scale.vz = ONE * 2;
    scratch->angles.vx = sprite->angle_x;
    scratch->angles.vz = sprite->angle_z;
    scratch->angles.vy = sprite->angle_y;
    RotMatrix(&scratch->angles, &scratch->local_matrix);
    ReadRotMatrix(&view_matrix);
    CompMatrix(&view_matrix, &scratch->local_matrix, &scratch->composed_matrix);
    ScaleMatrix(&scratch->composed_matrix, &scratch->scale);
    SetTransMatrix(&scratch->composed_matrix);
    SetRotMatrix(&scratch->composed_matrix);

    texture = sprite->source;
    scratch->render_flags = sprite->flags;
    scratch->uv_u_start = texture->rect.u0;
    scratch->uv_v_start = texture->rect.v0;
    scratch->uv_u_extent = texture->rect.width;
    scratch->uv_v_extent = texture->rect.height;
    packet_context = g_game_work.draw_buffer;
    packet_data = packet_context->packetCursor;
    packet = packet_data;
    packet_context->packetCursor = packet_data + SHADED_SPRITE_QUAD_BYTES;

    scratch->vertices[0].vx = quad->vertices[0][STRIP_COORD_X];
    scratch->vertices[1].vx = quad->vertices[1][STRIP_COORD_X];
    scratch->vertices[2].vx = quad->vertices[2][STRIP_COORD_X];
    scratch->vertices[3].vx = quad->vertices[3][STRIP_COORD_X];
    scratch->vertices[0].vy = quad->vertices[0][STRIP_COORD_Y];
    scratch->vertices[1].vy = quad->vertices[1][STRIP_COORD_Y];
    scratch->vertices[2].vy = quad->vertices[2][STRIP_COORD_Y];
    scratch->vertices[3].vy = quad->vertices[3][STRIP_COORD_Y];
    scratch->vertices[0].vz = quad->vertices[0][STRIP_COORD_Z];
    scratch->vertices[1].vz = quad->vertices[1][STRIP_COORD_Z];
    scratch->vertices[2].vz = quad->vertices[2][STRIP_COORD_Z];
    scratch->vertices[3].vz = quad->vertices[3][STRIP_COORD_Z];

    ot_index = RotAverage4(&scratch->vertices[0], &scratch->vertices[1], &scratch->vertices[2], &scratch->vertices[3],
                           (s32 *)&packet->x0, (s32 *)&packet->x1, (s32 *)&packet->x2, (s32 *)&packet->x3,
                           &scratch->depth_cue, &scratch->gte_flag) -
               depth_bias - 6;
    scratch->ot_index = ot_index;

    if ((u32)ot_index < GPU_ORDER_DEPTH_COUNT) {
        if ((((u16)(packet->x0 + 0x20) < 0x181) &&
             ((u16)(packet->y0 + 0x20) < 0x121)) |
            (((u16)(packet->x1 + 0x20) < 0x181) &&
             ((u16)(packet->y1 + 0x20) < 0x121)) |
            (((u16)(packet->x2 + 0x20) < 0x181) &&
             ((u16)(packet->y2 + 0x20) < 0x121)) |
            (((u16)(packet->x3 + 0x20) < 0x181) &&
             ((u16)(packet->y3 + 0x20) < 0x121))) {
            sprite->flags &= ~SPRITE_OFFSCREEN;

            scratch->uv_u_extent += scratch->uv_u_start;
            if (scratch->uv_u_extent & SPRITE_UV_OVERFLOW_BIT) {
                scratch->uv_u_extent--;
            }
            scratch->uv_v_extent += scratch->uv_v_start;
            if (scratch->uv_v_extent & SPRITE_UV_OVERFLOW_BIT) {
                scratch->uv_v_extent--;
            }
            scratch->uv_v_start <<= SPRITE_UV_COMPONENT_BITS;
            scratch->uv_v_extent <<= SPRITE_UV_COMPONENT_BITS;

            if (sprite->clut) {
                if (scratch->render_flags & SPRITE_OWN_CLUT) {
                    packet->tex0.halves.attr = sprite->clut;
                } else {
                    packet->tex0.halves.attr = sprite->clut +
                                               texture->clut;
                }
            } else {
                packet->tex0.halves.attr = texture->clut;
            }

            packet->tex0.halves.uv = scratch->uv_v_start +
                                     scratch->uv_u_start;
            packet->tex1.halves.uv = scratch->uv_v_start +
                                     scratch->uv_u_extent;

            if (sprite->tpage_abr) {
                packet->tex1.halves.attr = sprite->tpage_abr +
                                           (texture->tpage & (0xFFFF & ~BLEND_MASK));
            } else {
                packet->tex1.halves.attr = texture->tpage;
            }

            packet->tex2.halves.uv = scratch->uv_v_extent +
                                     scratch->uv_u_start;
            packet->tex3.halves.uv = scratch->uv_v_extent +
                                     scratch->uv_u_extent;

            if (packet->x0 > packet->x3) {
                packet->tex1.bytes.u--;
                packet->tex3.bytes.u--;
            }
            if (packet->y0 > packet->y3) {
                packet->tex2.bytes.v--;
                packet->tex3.bytes.v--;
            }

            packet->color0.word = quad->colors[0].word;
            packet->color1.word = quad->colors[1].word;
            packet->color2.word = quad->colors[2].word;
            packet->color3.word = quad->colors[3].word;

            SetPolyGT4(packet);

            primitive_code = texture->code;
            sprite->color.c.cd = primitive_code;
            draw_flags = scratch->render_flags;
            if (draw_flags & SPRITE_SET_SEMI_TRANS) {
                sprite->color.c.cd = (draw_flags & SPRITE_SEMI_TRANS) ? (primitive_code | GPU_CODE_SEMI_TRANS)
                                                                      : (primitive_code & ~GPU_CODE_SEMI_TRANS);
            }

            packet->color0.c.cd |= sprite->color.c.cd;

            addPrim(&scratch->ordering_table[scratch->ot_index], packet);
        }
    }

    PopMatrix();
}

/* Traverses linked effect nodes and projects each node's textured quad into render packets. */
s32 project_textured_quad_chain(FlameStripPiece *body, ObjectPosition *position, SpriteFrameState *sprite) {
    FlameStripPiece *chain_body = body;
    ObjectNodeHeader *next_node;

    for (;;) {
        project_and_queue_textured_quad(chain_body, position, sprite, 0);
        next_node = NODE_HEADER(chain_body)->chain_next;
        if (next_node == NULL) {
            return 0;
        }
        chain_body = NODE_BODY(next_node);
        position = next_node->position;
        sprite = next_node->sprite;
    }
}

/*
 * Decrements the 16-bit lifetime and sets local and global removal flags when the signed result is
 * zero or negative.
 */
void tick_effect_lifetime(FlameStripPiece *piece) {
    piece->remaining_ticks--;
    if (piece->remaining_ticks <= 0) {
        NODE_MARK_REMOVE(piece);
    }
}

/* Packed color for the shaded points emitted by Flame. */
#define FLAME_SPARK_RGB 0xF0 /* Tint sparks red at both emission heights */

/* Fades a four-strip textured effect, emits randomized particles, and flags it for removal on timeout. */
void update_fading_four_strip_effect(RingSegmentBody *effect, ObjectPosition *origin, SpriteFrameState *sprite) {
    u16 phase_index;
    s16 strip_index;
    s16 vertex_index;
    s16 next_vertex;
    s16 row_index;
    s16 next_row;
    s16 axis_index;
    s16 next_axis;
    s16 top;
    s16 bottom;
    s32 fade_level;
    s32 random_offset;
    s32 direction;
    s32 brightness;
    ObjectNodeHeader *strip_obj;
    ObjectNodeHeader *init_obj;
    FlameStripPiece *strip_data;
    SpriteFrameState *strip_sprite;
    ObjectPosition *position;
    SpritePartTexture *texture_entry;
    void *draw_callback;

    phase_index = effect->phase;
    switch (effect->phase) {
    case RING_SEGMENT_FADE_IN:
        sprite->color.c.r = ((effect->red * (50 - effect->remaining_ticks)) / 10);
        sprite->color.c.g = ((effect->green * (50 - effect->remaining_ticks)) / 10);
        fade_level = 50 - effect->remaining_ticks;
        sprite->color.c.b = (effect->blue * fade_level) / 10;
        if (effect->remaining_ticks < 41) {
            effect->phase++;
        }
        break;
    case RING_SEGMENT_HOLD:
        if (effect->remaining_ticks < 12) {
            effect->phase = phase_index + 1;
        }

        if (rand() & 1) {
            direction = rand() & DIRECTION_MASK;
            brightness = rand() & 0xFF;
            brightness |= 0x80;
            random_offset = rand();
            spawn_jittered_shaded_point(NODE_HEADER(effect), direction, FLAME_SPARK_RGB, brightness,
                                        effect->vertices[0][STRIP_COORD_X], effect->vertices[0][STRIP_COORD_Y],
                                        -0x70 - (random_offset & 0x1F));
        } else {
            direction = rand() & DIRECTION_MASK;
            brightness = rand() & 0xFF;
            brightness |= 0x80;
            random_offset = rand();
            spawn_jittered_shaded_point(NODE_HEADER(effect), direction, FLAME_SPARK_RGB, brightness,
                                        effect->vertices[0][STRIP_COORD_X], effect->vertices[0][STRIP_COORD_Y],
                                        -0x40 - (random_offset & 0x1F));
        }
        break;
    case RING_SEGMENT_FADE_OUT:
        sprite->color.c.r = (effect->red * effect->remaining_ticks) / 10;
        sprite->color.c.g = (effect->green * effect->remaining_ticks) / 10;
        sprite->color.c.b = (effect->blue * effect->remaining_ticks) / 10;
        break;
    }

    effect->texture_tick++;
    for (strip_index = 0; strip_index < RING_STRIP_COUNT; strip_index++) {
        strip_obj = alloc_flagged_object_node(NODE_WITH_SPRITE);
        if (strip_obj != NULL) {
            init_obj = strip_obj;
            draw_callback = project_textured_quad_chain;
            strip_data = NODE_BODY(strip_obj);
            strip_data->remaining_ticks = 1;
            strip_data->unk_1C = 1;
            strip_obj->update_callback = tick_effect_lifetime;
            register_node(init_obj, draw_callback);

            strip_sprite = strip_obj->sprite;
            strip_sprite->tpage_abr = BLEND_ADD;
            strip_sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;

            position = strip_obj->position;
            position->x.v = origin->x.v;
            position->y.v = origin->y.v;
            position->z.v = origin->z.v;

            strip_sprite = strip_obj->sprite;
            strip_sprite->scale_x = strip_sprite->scale_y = ONE;
            strip_sprite->color.c.r = strip_sprite->color.c.g = strip_sprite->color.c.b = COLOR_NEUTRAL_LEVEL;

            vertex_index = 0;
            do {
                strip_data->colors[vertex_index].c.r = sprite->color.c.r;
                strip_data->colors[vertex_index].c.g = sprite->color.c.g;
                strip_data->colors[vertex_index].c.b = sprite->color.c.b;
                next_vertex = vertex_index + 1;
                vertex_index = next_vertex;
            } while (next_vertex < STRIP_CORNER_COUNT);

            if (strip_index == RING_STRIP_TOP) {
                strip_data->colors[0].c.r = strip_data->colors[0].c.g = strip_data->colors[0].c.b =
                    strip_data->colors[1].c.r = strip_data->colors[1].c.g =
                        strip_data->colors[1].c.b = 0;
            }

            strip_sprite->depth_bias = 0;
            strip_data->texture_entry = flame_strip_sprite_source;
            texture_entry = &strip_data->texture_entry;
            strip_sprite->source = texture_entry;
            texture_entry->rect.u0 += effect->texture_offset * RING_STRIP_COLUMN_STRIDE;
            texture_entry = strip_sprite->source;
            texture_entry->rect.v0 += (effect->texture_tick & 3) * RING_STRIP_ROW_STRIDE;

            row_index = 0;
            do {
                axis_index = 0;
                do {
                    strip_data->vertices[row_index][axis_index] =
                        effect->vertices[row_index][axis_index];
                    next_axis = axis_index + 1;
                    axis_index = next_axis;
                } while (next_axis < STRIP_COORD_COUNT);
                next_row = row_index + 1;
                row_index = next_row;
            } while (next_row < STRIP_CORNER_COUNT);

            top = 0 - ((strip_index + 1) * 0x10);
            bottom = 0 - (strip_index * 0x10);
            strip_data->vertices[1][STRIP_COORD_Z] = top;
            strip_data->vertices[0][STRIP_COORD_Z] = top;
            strip_data->vertices[3][STRIP_COORD_Z] = bottom;
            strip_data->vertices[2][STRIP_COORD_Z] = bottom;
        }
    }

    effect->remaining_ticks--;
    if (effect->remaining_ticks <= 0) {
        NODE_MARK_REMOVE(effect);
    }
}

/* Creates sixteen colored ring segments around the supplied position, each with a fading strip callback. */
void create_sixteen_segment_ring(ActorRecord *actor, ObjectPosition *center, SpriteFrameState *unused_sprite) {
    s16 segment_index;
    void (*update_callback)(RingSegmentBody *, ObjectPosition *, SpriteFrameState *);
    s32 blend_or_level;

    segment_index = 0;
    update_callback = update_fading_four_strip_effect;
    blend_or_level = 32;
    for (; segment_index < RING_SEGMENT_COUNT; segment_index++) {
        ObjectNodeHeader *entity;
        RingSegmentBody *body_storage;
        RingSegmentBody *segment;
        ObjectPosition *position;
        SpriteFrameState *sprite;
        s32 angle;
        s32 next_angle;
        s16 radial_offset;
        u16 sprite_flags;
        u16 *flags_ptr;
        ObjectNodeHeader *setup_entity;
        s32 trig_angle;
        s32 trig_value;

        entity = alloc_flagged_object_node(NODE_WITH_SPRITE);
        if (entity == NULL) {
            continue;
        }

        body_storage = NODE_BODY(entity);
        segment = body_storage;
        setup_entity = entity;
        segment->remaining_ticks = 50;
        segment->source_action_timer = actor->action_timer;
        entity->update_callback = update_callback;
        register_node(setup_entity, project_sprite_chain);

        sprite = entity->sprite;
        flags_ptr = &sprite->flags;
        sprite_flags = *flags_ptr;
        sprite_flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
        *flags_ptr = sprite_flags;
        sprite->tpage_abr = blend_or_level;
        sprite_flags |= SPRITE_HIDDEN;
        *flags_ptr = sprite_flags;

        position = entity->position;
        position->x.v = center->x.v;
        next_angle = (segment_index + 1) << 8;
        position->y.v = center->y.v;
        position->z.v = center->z.v;

        segment->vertices[1][STRIP_COORD_Z] = -64;
        segment->vertices[0][STRIP_COORD_Z] = -64;
        segment->vertices[3][STRIP_COORD_Z] = 0;
        segment->vertices[2][STRIP_COORD_Z] = 0;

        trig_value = rcos(next_angle);
        angle = segment_index << 8;
        trig_angle = angle;
        radial_offset = (trig_value * 24) >> 12;
        segment->vertices[2][STRIP_COORD_X] = radial_offset;
        segment->vertices[0][STRIP_COORD_X] = radial_offset;

        trig_value = rcos(trig_angle);
        trig_angle = next_angle;
        radial_offset = (trig_value * 24) >> 12;
        segment->vertices[3][STRIP_COORD_X] = radial_offset;
        segment->vertices[1][STRIP_COORD_X] = radial_offset;

        trig_value = rsin(trig_angle);
        trig_angle = angle;
        radial_offset = (trig_value * 24) >> 12;
        segment->vertices[2][STRIP_COORD_Y] = radial_offset;
        segment->vertices[0][STRIP_COORD_Y] = radial_offset;

        trig_value = rsin(trig_angle);
        radial_offset = (trig_value * 24) >> 12;
        segment->vertices[3][STRIP_COORD_Y] = radial_offset;
        segment->vertices[1][STRIP_COORD_Y] = radial_offset;

        sprite = entity->sprite;
        sprite->color.c.r = COLOR_NEUTRAL_LEVEL;
        sprite->scale_x = sprite->scale_y = ONE;
        sprite->color.c.g = blend_or_level;
        sprite->color.c.b = blend_or_level;
        segment->red = sprite->color.c.r;
        segment->green = sprite->color.c.g;
        segment->blue = sprite->color.c.b;
    }
}

/* Puts the monster into the replacement state with no turns left; once the choosing is over and no dungeon activity
 * is pending, clears its handler and counts a pending action. */
void wait_to_begin_flame_replacement(ActorRecord *body, ObjectPosition *unused_position,
                                     SpriteFrameState *unused_sprite, ActorRecord *actor) {
    s32 replacement_action = MONSTER_STATE_REPLACEMENT;

    actor->creature.movement_queue_state &= PATH_LENGTH_MASK;
    body->action_callback.handler = wait_to_begin_flame_replacement;
    body->action_id = replacement_action;
    body->action_phase = ACTOR_REPLACE_DELAY;
    actor->creature.pending_turn_updates = 0;
    if (!(g_dungeon_status.flags & TURN_ACTORS_CHOOSE) && (has_pending_dungeon_activity(actor) == 0)) {
        body->action_callback.handler = NULL;
        body->action_id = replacement_action;
        body->action_phase = ACTOR_REPLACE_DELAY;
        entity_load_phase = ENTITY_LOAD_BEGIN;
        g_dungeon_status.activity_counts.parts.pending_action_count++;
    }
}

/* Advances the transition sprite, then restores the view tint to neutral and removes the effect. */
void fade_flame_transition_tint(MonsterTintTransition *entity, ObjectPosition *unused_position,
                                SpriteFrameState *sprite) {
    GameWork *game_work = &g_game_work;
    u16 frame_count;

    if (entity->phase == MONSTER_TINT_PLAY_OVERLAY) {
        flame_transition_sprite_source[0] = sprite->source;
        advance_sprite_animation_and_textures(sprite);

        if (sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) {
            unlink_node(NODE_HEADER(entity));
            entity->ticks = 16;
            entity->phase++;
        }

        frame_count = entity->ticks++;
        if ((frame_count & 3) == 1) {
            flame_sprite_vertex_y_offset[0]++;
            return;
        }
    } else {
        game_work->view.tint.parts.r += (COLOR_NEUTRAL_LEVEL - game_work->view.tint.parts.r) / entity->ticks;
        game_work->view.tint.parts.g += (COLOR_NEUTRAL_LEVEL - game_work->view.tint.parts.g) / entity->ticks;
        game_work->view.tint.parts.b += (COLOR_NEUTRAL_LEVEL - game_work->view.tint.parts.b) / entity->ticks;

        entity->ticks--;
        if (entity->ticks <= 0) {
            NODE_MARK_REMOVE(entity);
        }
    }
}

/* Loads transition effects, fades the view tint, replaces the actor, and restores the new actor's facing. */
void update_flame_replacement(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                              ActorRecord *actor) {
    s16 direction;
    u16 previous_ticks;
    u8 cue_seek_done;
    CVECTOR *target_color;
    GameWork *game_work = &g_game_work;
    SpriteFrameState *new_sprite;
    u8 *direction_frames;
    ObjectNodeHeader *node;
    SpriteFrameState *effect_sprite;
    ActorRecord *new_actor;

    switch (body->action_phase) {
    case ACTOR_REPLACE_DELAY:
        body->action_phase++;
        return;
    case ACTOR_REPLACE_LOAD_IMAGES:
        run_cd_image_commands(&flame_image_commands, flame_image_load_done, IMAGE_QUEUE_READ);
        body->tail.scratch.flame.unk_BA = 0;
        body->action_phase++;
        actor->creature.action_param = actor->creature.facing;
        actor->creature.state_flags &= ~ACTOR_HOVERING;
    /* fallthrough */
    case ACTOR_REPLACE_TURN_AND_WAIT:
        direction = VIEW_DIRECTION(actor->creature.facing);
        if (flame_image_load_done[0] == 0 || direction != VIEW_DIRECTION_FRONT) {
            if (direction == VIEW_DIRECTION_FRONT) {
                return;
            }
            actor->creature.facing += ANGLE_STEP;
            return;
        }

        run_cd_image_commands(&flame_image_commands, flame_image_load_done, IMAGE_EXECUTE_STREAM);
        sound_set_cd_cue_parameters(CD_CUE_FULL_LEVEL, cd_cue_base, TOWER_SOUND_REPLACE_FROM, TOWER_SOUND_REPLACE_TO);
        Control_CD(CdlSeekL, (void *)get_stream_cue_seek_sector(), NULL);
        flame_cue_seek_done[0] = 0;
        Control_CD(CD_QUEUE_CALLBACK, set_byte_one, flame_cue_seek_done);
        start_camera_tracking_if_near(NODE_HEADER(actor), position, CAMERA_FOLLOW_FRAMES, CAMERA_FOLLOW_DEPTH);
        body->action_timer = 16;
        body->action_phase++;
    /* fallthrough */
    case ACTOR_REPLACE_TINT_VIEW:
        previous_ticks = body->action_timer;
        if (--body->action_timer <= 0) {
            cue_seek_done = flame_cue_seek_done[0];
            body->action_timer = previous_ticks;
            if (cue_seek_done == 0) {
                return;
            }
            body->action_phase++;
            play_sound_if_enabled(AUDIO_PLAY_CD_CUE);
            return;
        }
        target_color = actor_effect_color_targets[get_actor_element_index(actor)];
        game_work->view.tint.parts.r +=
            (target_color->r - game_work->view.tint.parts.r) / body->action_timer;
        game_work->view.tint.parts.g +=
            (target_color->g - game_work->view.tint.parts.g) / body->action_timer;
        game_work->view.tint.parts.b +=
            (target_color->b - game_work->view.tint.parts.b) / body->action_timer;
        return;
    case ACTOR_REPLACE_CREATE_OVERLAY: {
        s16 effect_index;
        ObjectPosition *effect_position;
        s32 position_z;

        node = alloc_flagged_object_node(NODE_WITH_SPRITE);
        if (node == NULL) {
            return;
        }
        node->update_callback = fade_flame_transition_tint;
        register_node(node, project_flame_sprite_chain);
        flame_transition_object = node;
        node->position->x.v = position->x.v;
        node->position->y.v = position->y.v;
        effect_position = node->position;
        position_z = position->z.v;
        flame_sprite_vertex_y_offset[0] = -12;
        effect_position->z.v = position_z;
        effect_sprite = node->sprite;
        effect_sprite->scale_x = effect_sprite->scale_y = ONE;
        effect_sprite->color.word = COLOR_NEUTRAL;
        effect_index = get_actor_element_index(actor) - 1;
        if (effect_index < 0) {
            effect_index = rand() % REPLACEMENT_EFFECT_COUNT;
        }
        select_record_entry_and_value(
            effect_sprite, dungeon_resource_buffer.image_pack + flame_transition_effect_offsets[effect_index], 0);
        sprite->flags |= SPRITE_HIDDEN;
        body->action_timer = 0;
        body->action_phase++;
        create_sixteen_segment_ring(body, position, sprite);
        return;
    }
    case ACTOR_REPLACE_PLAY_OVERLAY:
        node = flame_transition_object;
        effect_sprite = node->sprite;
        if (effect_sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) {
            body->action_timer = 16;
            body->action_phase++;
            decrement_monster_entry_count(actor->creature.species, MONSTER_SLOT_FAMILIAR);
            update_map_cell_flags_with_item_limit(sprite->tile_x, sprite->tile_y, TILE_PLAYER_SIDE_COUNT_MASK);
            unlink_entity_node(actor);
            node = NODE_HEADER(actor);
            *(u32 *)&node->update_callback |= NODE_CALLBACK_RUNS;
        }
    /* fallthrough */
    case ACTOR_REPLACE_REMOVE_OLD:
        if (body->action_phase != ACTOR_REPLACE_REMOVE_OLD) {
            return;
        }
        if (create_status_linked_render_effect(position, flame_transition_sprite_source[0],
                                               flame_sprite_vertex_y_offset[0],
                                               &monster_replacement_complete) == NULL) {
            return;
        }
        body->action_timer = 16;
        body->action_phase++;
        decrement_monster_entry_count(actor->creature.species, MONSTER_SLOT_FAMILIAR);
        update_map_cell_flags_with_item_limit(sprite->tile_x, sprite->tile_y, TILE_PLAYER_SIDE_COUNT_MASK);
        unlink_entity_node(actor);
        node = NODE_HEADER(actor);
        /* Active node dispatch tests the sign bit of this callback word. */
        *(u32 *)&node->update_callback |= NODE_CALLBACK_RUNS;
        return;
    case ACTOR_REPLACE_LOAD_NEW:
        actor->creature.target = load_and_replace_actor(sprite, actor);
        if (actor->creature.target == NULL) {
            return;
        }
        body->action_timer = 16;
        body->action_phase++;
        actor->creature.target->creature.facing = actor->creature.facing;
        new_actor = actor->creature.target;
        new_sprite = NODE_HEADER(new_actor)->sprite;
        direction = VIEW_DIRECTION(new_actor->creature.facing);
        direction_frames = new_sprite->frameTable;
        set_sprite_group_frame(new_sprite, direction_frames[direction], new_sprite->frame_index);
        new_sprite->flags &= ~SPRITE_FLIP_X;
    /* fallthrough */
    case ACTOR_REPLACE_FINISH:
        if (--body->action_timer > 0) {
            return;
        }
        actor->creature.target->creature.facing = actor->creature.action_param;
        NODE_MARK_REMOVE(body);
        g_dungeon_status.activity_counts.parts.pending_action_count--;
        actor->creature.pending_turn_updates = 0;
        return;
    }
}

/*
 * Runs resolve_actor_floor_trap_once and installs update_flame_turn when it returns
 * positive.
 */
void update_flame_floor_trap(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                             ActorRecord *actor) {
    if (resolve_actor_floor_trap_once(body, position, sprite, actor) > TRAP_RESULT_PENDING) {
        body->action_callback.handler = update_flame_turn;
    }
}

/* Returns the monster to its normal behavior once it has landed, hovering again if it can.
 */
void finish_flame_fall(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    if (check_grounded_and_enable_hover(body, position, sprite, actor) > 0) {
        body->action_callback.handler = update_flame_turn;
    }
}
