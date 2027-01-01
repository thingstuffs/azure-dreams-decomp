/* Run one dungeon frame, from player input and movement through the other actors' turns and experience awards. */
#include "dungeon/actor/actor_page.h"
#include "common.h"
#include "shared/game_state.h"
#include "engine/scene/transition_audio_and_timing.h"
#include "dungeon/player/camera_depth_presets_data.h"
#include "engine/entity/effect_slots.h"
#include "dungeon/globals.h"
#include "dungeon/player/object/action_state.h"
#include "shared/actor_status_flags.h"
#include "shared/sprite_frame_state.h"
#include "shared/actor_node.h"
#include "shared/entity.h"
#include "shared/actor_status_ids.h"
#include "sdk/libgte.h"
#include "dungeon/actor/status.h"
#include "dungeon/level.h"
#include "modules/dungeon_engine_tile_map_fragment_b5d50.h"
struct ObjectPosition;
#include "shared/dungeon_actor_callbacks.h"
#include "shared/object_node.h"
#include "dungeon/system/random.h"
#include "slus/imports.h"
#include "shared/dir_step.h"

#include "shared/dungeon_floor.h"
#include "shared/record_ptrs.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "dungeon/actor.h"
#include "dungeon/effect.h"
#include "dungeon/effect/screen.h"
#include "dungeon/player/object.h"
#include "dungeon/system.h"
#include "dungeon/item/state.h"
#include "dungeon/player.h"
#include "dungeon/player/action_handlers_data.h"
#include "engine/camera.h"
#include "engine/audio/data.h"
#include "engine/resource.h"

#include "dungeon/data.h"
#include "engine/texture.h"
#include "dungeon/player/input.h"
#include "dungeon/item/find_active_rect_containing_point_api.h"
#include "dungeon/item.h"
#include "slus.h"
#include "engine/graphics.h"
#include "dungeon/data.h"

#include "dungeon/player/button_latch_data.h"
#include "dungeon/effect/camera_follow.h"
#include "dungeon/level/floor_flags.h"
#include "dungeon/level/movement_limits.h"
#include "dungeon/level/room_flags.h"
#include "shared/action_log_codes.h"
#include "dungeon/actor/motion.h"
#include "dungeon/actor/state_ids.h"

#include "shared/audio_commands.h"
#include "shared/sound_volume.h"

/* Other actors accumulate turn_speed * turn_scale / 256 per player turn. */
enum {
    TURN_SCALE_HASTED_PLAYER = 0x80,
    TURN_SCALE_NORMAL = 0x100,
    TURN_SCALE_SLOWED_PLAYER = 0x200
};

enum {
    DEMO_ROTATION_STEP = 8,
    ACTIVITY_SNAPSHOT_WORDS = sizeof(DungeonActivitySnapshot) / sizeof(u32),
    DEPLOYED_FAMILIAR_SLOTS = sizeof(familiar_hp_regen_accumulators) /
                              sizeof(familiar_hp_regen_accumulators[0]),
    STALLED_TURN_FRAMES = 901,
    HP_REGEN_UNIT = 256,
    LUCK_BASE = 64,
    CURSED_LUCK_BASE = 48
};

enum { ATTACK_FIRST_PASS, ATTACK_EXTRA_PASS };

#define ROTATION_DURATION 2

static __inline__ void apply_dungeon_camera_rotation(void) {
    g_game_work.view.slot[VIEW_SLOT_ROTATION].callback = NULL;
    queue_view_slot(CAMERA_PAIR_ROTATION);
    set_camera_targets(NULL, &dungeon_camera_targets.rotation, ROTATION_DURATION);
}

static __inline__ void rotate_demo_camera(void) {
    DungeonCameraTargets *camera_targets;
    s32 camera_angle;
    s32 next_angle;

    camera_targets = &dungeon_camera_targets;
    camera_angle = camera_targets->rotation.z;
    if (floor_generation_state.seed & 1) {
        next_angle = camera_angle + DEMO_ROTATION_STEP;
    } else {
        next_angle = camera_angle - DEMO_ROTATION_STEP;
    }
    camera_targets->rotation.z = next_angle;
    apply_dungeon_camera_rotation();
}

static __inline__ void track_stalled_turn(PlayerRecord *player) {
    u8 action_id;

    /* Only unchanged, nonempty work counts towards a timeout. */
    if ((g_dungeon_status.activity_counts.word == previous_dungeon_activity_snapshot.activity_counts) &&
        (g_dungeon_status.active_actor == previous_dungeon_activity_snapshot.active_actor) &&
        (g_dungeon_status.pending_display_owner ==
         previous_dungeon_activity_snapshot.pending_display_owner) &&
        (g_dungeon_status.trap_counts.pending_trap_count ==
         previous_dungeon_activity_snapshot.pending_trap_count) &&
        !(GAME_STATE->log.head.flags & LOG_SCRIPTED_SCENE) &&
        ((action_id = player->actor.action_id) != PLAYER_STATE_IDLE_POSE) &&
        (action_id != PLAYER_STATE_FAMILIAR_COMMAND) &&
        (action_id != PLAYER_STATE_ITEM_TARGET) &&
        (dungeon_event_pending_flag == 0) &&
        ((g_dungeon_status.active_actor != NULL) ||
         (g_dungeon_status.pending_display_owner != NULL) ||
         (g_dungeon_status.trap_counts.pending_trap_count != 0) ||
         (g_dungeon_status.activity_counts.word != 0))) {
        stalled_activity_ticks += 1;
    } else {
        stalled_activity_ticks = 0;
    }
    copy_words_forward(&previous_dungeon_activity_snapshot, &g_dungeon_status.activity_counts.word,
                       ACTIVITY_SNAPSHOT_WORDS);
}

static __inline__ void set_actor_turn_scale(s32 speed) {
    if (speed <= 0) {
        s32 turn_scale = TURN_SCALE_NORMAL;

        if (speed < 0) {
            turn_scale = TURN_SCALE_SLOWED_PLAYER;
        }
        g_dungeon_status.turn_scale = turn_scale;
    } else {
        g_dungeon_status.turn_scale = TURN_SCALE_HASTED_PLAYER;
    }
}

static __inline__ s32 cap_turn_hp(const ActorRecord *member, s32 hp) {
    u8 max_hp = member->creature.max_hp;

    if (max_hp < hp) {
        hp = max_hp;
    }
    return hp;
}

/* The counter must exceed a whole unit before it pays out one HP.
 * The player and each deployed familiar have separate counters. */
static __inline__ u32 adjust_hp_regen_counter(s32 *counter, s32 amount) {
    u32 total = *counter + amount;

    *counter = total;
    return total;
}

/* Luck, the random value of the turn, the turn count of the floor and the status timers. */
static __inline__ void advance_player_status(PlayerRecord *player, ActorRecord *actor) {
    /* A curse lowers both the centre and the amplitude of the luck cycle. */
    if (actor->creature.state_flags & ACTOR_CURSED) {
        actor->creature.luck = (rsin((s16)player->luck_phase++) >> 8) + CURSED_LUCK_BASE;
    } else {
        actor->creature.luck = (rsin((s16)player->luck_phase++) >> 7) + LUCK_BASE;
    }
    player->turn_random = generate_random_value() & 0xFFFF;
    if (!(GAME_STATE->log.head.flags & LOG_SCRIPTED_SCENE)) {
        player->floor_turns++;
    }

    /* The controls follow the frog status: a timer can end it, and it can have begun since the last turn. */
    advance_status_timers(actor);
    if (player->actor.action_callback.player_handler == update_actor_commands_and_facing) {
        if (get_entity_effect_value(&actor->creature, STATUS_FROG) == 0) {
            player->actor.action_callback.player_handler = handle_player_input;
            g_dungeon_status.flags |= TURN_INPUT_HELD;
        }
    } else if (player->actor.action_callback.player_handler == handle_player_input) {
        if (get_entity_effect_value(&actor->creature, STATUS_FROG) != 0) {
            player->actor.action_callback.player_handler = update_actor_commands_and_facing;
            g_dungeon_status.flags |= TURN_INPUT_HELD;
        }
    }
}

static __inline__ void reset_stalled_turn(void) {
    ActorRecord *reset_actor = &dungeon_player_actor->actor;

    stalled_activity_ticks = 0;
    do {
        /* Clear turn_fraction and pending_turn_updates in one halfword. */
        *(s16 *)&reset_actor->creature.turn_fraction = 0;
        reset_actor->creature.movement_queue_state &= PATH_LENGTH_MASK;
        reset_actor = NODE_BODY(reset_actor->creature.next_actor_header);
    } while (reset_actor != &dungeon_player_actor->actor);

    g_dungeon_status.activity_counts.parts.pending_movement_count = 0;
    g_dungeon_status.activity_counts.parts.pending_action_count = 0;
    g_dungeon_status.trap_counts.pending_trap_count = 0;
    g_dungeon_status.active_actor = NULL;
    g_dungeon_status.pending_display_owner = NULL;
    g_dungeon_status.flags = 0;
}

static __inline__ void follow_player(ActorRecord *actor, ObjectPosition *position) {
    dungeon_floor_flags &= ~FLOOR_CAMERA_REFRESH;
    if (start_camera_tracking_if_near(NODE_HEADER(actor), position,
                                      CAMERA_FOLLOW_FRAMES, dungeon_camera_targets.depth) != 0) {
        apply_dungeon_camera_rotation();
    } else {
        camera_transition_timer = 0;
    }
}

static __inline__ void run_player_action(PlayerRecord *player, ObjectPosition *position,
                                         SpriteFrameState *sprite, ActorRecord *actor) {
    ActorActionHandler update_callback;

    if (!(actor->creature.state_flags & ACTOR_PARALYZED)) {
        if (get_entity_effect_value(&actor->creature, STATUS_FROG) != 0) {
            advance_sprite_animation_and_textures(sprite);
        } else {
            step_actor_animation(sprite, PLAYER_SPRITE_SLOT);
        }
    } else {
        sprite->flags |= SPRITE_ANIM_DONE;
    }

    /* The controller can change the action that runs this frame. */
    update_callback = player->actor.action_callback.handler;
    if (update_callback != NULL) {
        update_callback(&player->actor, position, sprite, actor);
    }
    player_action_handlers[player->actor.action_id](&player->actor, position, sprite, actor);
}

/* Also finds the room of the player and marks it ROOM_LINKED. */
static __inline__ void update_player_sprite(PlayerRecord *player,
                                            SpriteFrameState *sprite, ActorRecord *actor) {
    s32 view_direction;
    s8 room_index;

    view_direction = VIEW_DIRECTION(actor->creature.facing);

    /* BUG: Heating an egg clears the mirror bit but caches the direction.
     * Cancel and walk the same way and Koh can walk backwards. Refresh the bit when heating ends too.
     * Documented by the Azure Dreams community (adrando.com/guide/bugs.html). */
    if (player->actor.sprite_direction != view_direction) {
        if (get_entity_effect_value(&actor->creature, STATUS_FROG) != 0) {
            SpriteSourceEntry **source_frames = sprite->frameTable;

            select_record_entry_and_value(sprite, source_frames[view_direction], sprite->frame_index);
        } else {
            u8 *frames = sprite->frameTable;

            texture_handle_installs_selected_animation_frame_secondary_pointer_updates_animation_flags(
                sprite, frames[view_direction], sprite->frame_index, /* unused_context */ 1);
        }
        player->actor.sprite_direction = view_direction;
        if ((player->actor.action_id != PLAYER_STATE_HATCH_EGG) && (dir_sprite_flag[view_direction] != 0)) {
            sprite->flags |= SPRITE_FLIP_X;
        } else {
            sprite->flags &= ~SPRITE_FLIP_X;
        }
    }

    room_index = find_active_room_at_tile(sprite->tile_x, sprite->tile_y);
    sprite->room_index = room_index;
    if (room_index >= 0) {
        dungeon_rooms[room_index].flags |= ROOM_LINKED;
    }
    apply_actor_status_tint(actor->creature.state_flags, &sprite->color);
}

/* Away from the surface, clear PLAYER_ON_GROUND only if PLAYER_AIRBORNE was already set. */
static __inline__ void mark_player_airborne(PlayerRecord *player) {
    u16 flags = player->actor.action_work.player.input_flags;

    if (flags & PLAYER_AIRBORNE) {
        player->actor.action_work.player.input_flags = flags & ~PLAYER_ON_GROUND;
    }
    player->actor.action_work.player.input_flags |= PLAYER_AIRBORNE;
}

static __inline__ void stop_player_fall(PlayerRecord *player, ObjectPosition *position) {
    player->actor.height_offset.v = 0;
    position->velocity_z.v = 0;
    player->actor.fall_ticks = 0;
}

static __inline__ void resolve_player_landing(PlayerRecord *player, ObjectPosition *position) {
    if ((player->actor.action_state_flags & ACTION_NO_LANDING) || (position->velocity_z.v < 0)) {
        player->actor.action_work.player.input_flags &= ~PLAYER_ON_GROUND;
    } else {
        stop_player_fall(player, position);

        /* Only a new landing can trigger sound and effects. */
        if (!(player->actor.action_work.player.input_flags & PLAYER_ON_GROUND)) {
            if (!(dungeon_floor_flags & FLOOR_NO_LANDING_SOUND)) {
                play_sound_if_enabled(AUDIO_LANDING);
            }
            spawn_ground_burst_for_tile(position);
        }
        player->actor.action_work.player.input_flags |= PLAYER_ON_GROUND;
    }
    player->actor.action_work.player.input_flags &= ~PLAYER_AIRBORNE;
}

static __inline__ void advance_player_motion(PlayerRecord *player, ObjectPosition *position,
                                             SpriteFrameState *sprite, ActorRecord *actor) {
    s32 floor_height;

    position->x.v += position->velocity_x.v;
    position->y.v += position->velocity_y.v;
    if (!(player->actor.action_state_flags & ACTION_NO_GRAVITY)) {
        position->velocity_z.v += player->actor.fall_ticks * FALL_SPEED_PER_TICK;
        player->actor.fall_ticks++;
    }
    player->actor.height_offset.v += position->velocity_z.v;

    /* World Z increases downwards. Test contact against the old ground reference. */
    floor_height = sample_terrain_surface_height(position->x.w.i, position->y.w.i,
                                                 actor->creature.ground_height - HEIGHT_STEP);
    if (floor_height < TERRAIN_NO_FLOOR) {
        if ((player->actor.height_offset.w.i + actor->creature.ground_height) >= floor_height) {
            resolve_player_landing(player, position);
        } else {
            mark_player_airborne(player);
        }

        /* Keep world Z on a change of ground. Fast turns then snap to the new surface. */
        if (actor->creature.state_flags & ACTOR_REFRESH_GROUND) {
            actor->creature.state_flags &= ~ACTOR_REFRESH_GROUND;
            actor->creature.action_param = actor->creature.ground_height;
            floor_height = sample_terrain_surface_height(tile_center(sprite->tile_x), tile_center(sprite->tile_y),
                                                         actor->creature.ground_height - HEIGHT_STEP);
            player->actor.height_offset.w.i += actor->creature.ground_height - floor_height;
            actor->creature.ground_height = floor_height;
            if (g_dungeon_status.flags & TURN_FAST) {
                stop_player_fall(player, position);
                player->actor.action_work.player.input_flags |= PLAYER_ON_GROUND;
            }
        }
    } else {
        mark_player_airborne(player);
    }
    position->z.w.i = actor->creature.ground_height + player->actor.height_offset.w.i;
}

static __inline__ void refresh_player_map_and_menu_tile(PlayerRecord *player,
                                                        SpriteFrameState *sprite) {
    update_packed_map_levels();
    if (has_pending_actor_or_turn_action(NULL) == 0) {
        if (get_floor_marker_kind_at_tile(sprite->tile_x, sprite->tile_y) != FLOOR_MARKER_NONE) {
            player->actor.action_work.player.input_flags |= PLAYER_ON_MENU_TILE;
        } else {
            player->actor.action_work.player.input_flags &= ~PLAYER_ON_MENU_TILE;
        }
    }
}

/* For passes that follow stable links and skip the player at the head of the ring. */
static __inline__ ActorRecord *next_turn_actor(ActorRecord *actor) {
    return NODE_BODY(actor->creature.next_actor_header);
}

typedef void (*TurnCallback)(void *, ObjectPosition *, SpriteFrameState *);

/* Ring insertion clears NODE_CALLBACK_RUNS so the general scheduler skips the actor.
 * A positive address is a non-null callback with that bit clear. The caller sets the bit again in its copy.
 * Unlinking the next actor redirects actor_update_node_cursor. Resume there after the call. */
static __inline__ void run_actor_turn_callback(ObjectNodeHeader *node, s32 address) {
    ((TurnCallback)address)(NODE_BODY(node), node->position, node->sprite);
}

static __inline__ void credit_pending_experience(ActorRecord *actor) {
    u8 pending_high = actor->creature.pending_experience_high;
    s32 pending_low = actor->creature.pending_experience_low;

    actor->creature.pending_experience_low = 0;
    actor->creature.pending_experience_high = 0;
    actor->creature.experience += (pending_high << 8) | pending_low;
}

static __inline__ void finish_player_attack(DungeonGlobalStatus *loop_status) {
    u16 pass_flags;
    u16 cleared_pass_flags;

    pass_flags = loop_status->flags;
    cleared_pass_flags = pass_flags & ~TURN_PLAYER_ATTACK;
    loop_status->flags = cleared_pass_flags;
    if (!(pass_flags & TURN_ACTORS_DONE)) {
        loop_status->flags = cleared_pass_flags | TURN_ACTORS_DUE;
        if (check_fast_turn_allowed() != 0) {
            loop_status->flags |= TURN_FAST;
        }
    }
}

/* Run one dungeon frame. The player anchors a circular list of actors.
 * A turn can span frames, from player input through choice, movement and completion. */
void update_player_and_actor_turns(PlayerRecord *player, ObjectPosition *position,
                                   SpriteFrameState *sprite) {
    GameWork *world_state;
    GameView *view;
    ActorRecord *actor;
    /* BYTES: Familiar slot, then actors still choosing, then attack pass. Separate locals compile to other code. */
    s32 index_or_count;

    ActorRecord *linked_actor; /* Tile occupant, then each other actor in turn order. */
    ActorRecord *root;
    ObjectNodeHeader *node;
    s32 callback_address;
    DungeonGlobalStatus *loop_status;
    u16 next_flags;
    s32 after_movement;

    world_state = &g_game_work;
    /* primary_actor_record points at the first member of dungeon_player_actor. */
    actor = &player->actor;
    view = &world_state->view;

    /* A fresh button press leaves the demo before music and camera updates. */
    if (GAME_STATE->log.head.flags & LOG_DEMO_FLOOR) {
        if ((dungeon_button_latch == 0) && (world_state->controller.pressed != 0)) {
            dungeon_button_latch = 1;
            request_scene_dispatch_state(SCENE_TITLE);
            return;
        }
    }

    if ((dungeon_music_restart_pending != 0) && (dungeon_button_latch == 0) &&
        (read_sound_mode_blocking_status(SOUND_KIND_SEQUENCE) == SOUND_STATUS_IDLE)) {
        SD_Call(AUDIO_PLAY_SEQUENCE);
        dungeon_music_restart_pending = 0;
        scene_music_hold = SCENE_MUSIC_HOLD;
    }

    if (GAME_STATE->log.head.flags & LOG_DEMO_FLOOR) {
        rotate_demo_camera();
    }

    player->actor.action_count = FACING_DIRECTION(view->camera_rotation.parts.viewAngle);
    g_dungeon_status.flags &= ~(TURN_PLAYER_ACTED | TURN_COUNTED);
    track_stalled_turn(player);

    /* Wait for the previous turn to settle before releasing input. */
    if ((g_dungeon_status.active_actor == NULL) &&
        (g_dungeon_status.pending_display_owner == NULL) &&
        !(g_dungeon_status.flags & TURN_PLAYER_STEP) &&
        (g_dungeon_status.activity_counts.parts.pending_movement_count == 0) &&
        (g_dungeon_status.trap_counts.pending_trap_count == 0) &&
        !(dungeon_floor_flags & FLOOR_LEVEL_UP_PENDING) &&
        ((s16)g_dungeon_status.activity_counts.parts.pending_action_count == 0) &&
        !(g_dungeon_status.flags & (TURN_PASS_BUSY | TURN_TIMED_EFFECT_DUE | TURN_PLAYER_ATTACK |
                                    TURN_ACTORS_DUE | TURN_ACTORS_CHOOSE))) {
        u16 turn_flags;

        /* The floor can collapse when the turn or log limit is exceeded. */
        if (check_floor_collapse_limits() != 0) {
            create_record_with_effect_callback();
        }

        /* Consume a committed turn only once, even if its actions take several frames. */
        turn_flags = g_dungeon_status.flags;
        if (turn_flags & TURN_COUNT_DUE) {
            s32 speed_or_hp; /* BYTES: Separate speed and HP locals compile to other code. */

            g_dungeon_status.flags = (turn_flags & ~TURN_COUNT_DUE) | TURN_COUNTED;
            tick_monster_spawn_timer();
            speed_or_hp = get_entity_effect_value(&actor->creature, STATUS_SPEED);
            set_actor_turn_scale(speed_or_hp);

            if (!(GAME_STATE->log.head.flags & LOG_SCRIPTED_SCENE)) {
                u32 player_regen_total;

                g_dungeon_status.turn_counter++;
                player_regen_total = adjust_hp_regen_counter(&player_hp_regen_accumulator, actor->creature.max_hp);
                speed_or_hp = actor->creature.hp;
                while (player_regen_total > HP_REGEN_UNIT) {
                    player_regen_total = adjust_hp_regen_counter(&player_hp_regen_accumulator, -HP_REGEN_UNIT);
                    speed_or_hp++;
                }
                actor->creature.hp = cap_turn_hp(actor, speed_or_hp);

                /* Only the deployed slots have counters. A familiar needs MP to heal. */
                for (index_or_count = DEPLOYED_FAMILIAR_SLOTS - 1;
                     index_or_count >= 0; index_or_count--) {
                    s32 *familiar_fraction = &familiar_hp_regen_accumulators[index_or_count];
                    ActorRecord *familiar = player->actor.tail.player.familiars[index_or_count];

                    if ((familiar != NULL) && (familiar->creature.mp != 0)) {
                        u32 familiar_regen_total = adjust_hp_regen_counter(familiar_fraction,
                                                                           familiar->creature.max_hp);
                        s32 hp = familiar->creature.hp;

                        while (familiar_regen_total > HP_REGEN_UNIT) {
                            familiar_regen_total = adjust_hp_regen_counter(familiar_fraction, -HP_REGEN_UNIT);
                            hp++;
                        }
                        familiar->creature.hp = cap_turn_hp(familiar, hp);
                    }
                }
            }

            advance_player_status(player, actor);
        }

        g_dungeon_status.flags &= ~(TURN_ACTORS_DONE | TURN_INPUT_HELD);
        actor->creature.property_flags &= ~(ACTOR_CONFUSION_ROLLED | ACTOR_ABILITY_ROLLED | ACTOR_ONCE_PER_TURN_DONE);
    } else {
        g_dungeon_status.flags |= TURN_INPUT_HELD;
    }

    /* Recover a stalled turn before deciding whether the camera can follow again. */
    if (!(GAME_STATE->log.head.flags & LOG_SCRIPTED_SCENE)) {
        if ((player->actor.action_id != PLAYER_STATE_IDLE_POSE) && (dungeon_event_pending_flag == 0) &&
            (stalled_activity_ticks >= STALLED_TURN_FRAMES)) {
            reset_stalled_turn();
        }

        if (!(GAME_STATE->log.head.flags & LOG_SCRIPTED_SCENE) &&
            (!(g_dungeon_status.flags & TURN_INPUT_HELD) ||
             (dungeon_floor_flags & FLOOR_CAMERA_REFRESH) ||
             (player->actor.action_id == PLAYER_STATE_IDLE_POSE))) {
            follow_player(actor, position);
        }
    }

    /* Resolve the action before using its facing and velocity. */
    run_player_action(player, position, sprite, actor);
    update_player_sprite(player, sprite, actor);
    if (!(actor->creature.property_flags & ACTOR_MOTION_HELD)) {
        advance_player_motion(player, position, sprite, actor);
    }

    /* The tile checks also wait while motion is held. */
    update_dungeon_camera_from_pad(&player->actor, position, sprite, actor);
    if (!(actor->creature.property_flags & ACTOR_MOTION_HELD)) {
        if ((player_last_tile_x != sprite->tile_x) || (player_last_tile_y != sprite->tile_y)) {
            refresh_player_map_and_menu_tile(player, sprite);
        }

        /* A tile occupant can move up in the turn order even if the player stayed put. */
        linked_actor = find_eligible_actor_at_tile_and_height(actor, sprite->tile_x,
                                                              sprite->tile_y, actor->creature.ground_height);
        if (linked_actor != NULL) {
            move_actor_after_in_turn_order(linked_actor, primary_actor_record);
            linked_actor->creature.state_flags &= ~ACTOR_TURN_ORDER_DONE;
        }
        player_last_tile_x = sprite->tile_x;
        player_last_tile_y = sprite->tile_y;
    }

    /* Repeated passes share each sprite's update flag for the rest of this frame. */
    for (linked_actor = next_turn_actor(actor), root = actor;
         linked_actor != root;
         linked_actor = next_turn_actor(linked_actor)) {
        NODE_HEADER(linked_actor)->sprite->flags &= ~SPRITE_UPDATED_THIS_FRAME;
    }

    /* Movement and traps must finish before the next round of choices. */
    if ((g_dungeon_status.flags & TURN_ACTORS_DUE) &&
        (has_pending_actor_or_turn_action(NULL) == 0) &&
        (g_dungeon_status.activity_counts.parts.pending_movement_count == 0) &&
        (g_dungeon_status.trap_counts.pending_trap_count == 0)) {
        g_dungeon_status.flags = (g_dungeon_status.flags & ~TURN_ACTORS_DUE) | TURN_ACTORS_CHOOSE;
    }

    /* An attack, jump, lift, throw or putting down by the player runs before the actors choose paths. */
    if (!(g_dungeon_status.flags & TURN_PLAYER_ATTACK)) {
        if (g_dungeon_status.flags & TURN_ACTORS_CHOOSE) {
            if (has_pending_actor_or_turn_action(NULL) == 0) {
                /* Save each starting height and facing before anyone chooses a move. */
                for (linked_actor = next_turn_actor(actor), root = actor;
                     linked_actor != root;
                     linked_actor = next_turn_actor(linked_actor)) {
                    linked_actor->creature.action_param = linked_actor->creature.ground_height;
                    linked_actor->creature.movement_facing = linked_actor->creature.facing;
                }

                /* Retry for actors with updates left and PATH_CHOICE_OPEN in the sign bit. */
                root = actor;
                do {
                    node = actor->creature.next_actor_header;
                    linked_actor = NODE_BODY(node);
                    index_or_count = 0;
                    if (linked_actor == actor) {
                        continue;
                    }
                    do {
                        callback_address = (s32)node->update_callback;
                        actor_update_node_cursor = linked_actor->creature.next_actor_header;
                        if (callback_address > 0) {
                            callback_address |= NODE_CALLBACK_RUNS;
                            run_actor_turn_callback(node, callback_address);
                            if (!(node->flags & NODE_REMOVE) &&
                                ((s8)linked_actor->creature.movement_queue_state < 0) &&
                                (linked_actor->creature.pending_turn_updates != 0)) {
                                index_or_count += 1;
                            }
                        }
                        node = actor_update_node_cursor;
                        linked_actor = NODE_BODY(node);
                    } while (linked_actor != root);
                } while (index_or_count != 0);

                /* Restore the saved height and facing as the queued paths start. */
                for (linked_actor = next_turn_actor(actor), root = actor;
                     linked_actor != root;
                     linked_actor = next_turn_actor(linked_actor)) {
                    rotate_actor_movement_queue(NODE_HEADER(linked_actor)->sprite, linked_actor);
                }
                g_dungeon_status.flags = (g_dungeon_status.flags & ~TURN_ACTORS_CHOOSE) | TURN_ACTORS_MOVE;
            } else {
                /* Service a pending action with move selection suspended. */
                g_dungeon_status.flags &= ~TURN_ACTORS_CHOOSE;
                for (linked_actor = NODE_BODY(actor->creature.next_actor_header);
                     linked_actor != actor;
                     linked_actor = NODE_BODY(actor_update_node_cursor)) {
                    node = NODE_HEADER(linked_actor);
                    callback_address = (s32)node->update_callback;
                    actor_update_node_cursor = linked_actor->creature.next_actor_header;
                    if (callback_address > 0) {
                        callback_address |= NODE_CALLBACK_RUNS;
                        run_actor_turn_callback(node, callback_address);
                    }
                }
                g_dungeon_status.flags |= TURN_ACTORS_CHOOSE;
            }
        }
    }

    /* From here actor walks the ring. Only the experience pass includes the player. */
    index_or_count = ATTACK_FIRST_PASS;

    /* A display owner with its busy bit cleared has finished. */
    if (DISPLAY_OWNER_IS_DONE(g_dungeon_status.pending_display_owner)) {
        g_dungeon_status.pending_display_owner = NULL;
    }

    /* The next turn waits for a full pass with no more updates pending. */
    after_movement = 0;
    next_flags = g_dungeon_status.flags | TURN_PASS_BUSY;
    loop_status = &g_dungeon_status;
    loop_status->flags = next_flags;

    for (;;) {
        s32 actors_pending;
        u16 loop_flags;
        u16 final_flags;

        /* Stop at the first actor eligible to level up. Clear the request only on wrap. */
        if ((dungeon_floor_flags & FLOOR_LEVEL_UP_PENDING) && (has_pending_actor_or_turn_action(NULL) == 0)) {
            actor = &dungeon_player_actor->actor;
            for (;;) {
                credit_pending_experience(actor);
                if (can_entity_gain_level(actor) != 0) {
                    loop_status->active_actor = actor;
                    break;
                }
                actor = NODE_BODY(actor->creature.next_actor_header);
                if (actor == &dungeon_player_actor->actor) {
                    dungeon_floor_flags &= ~FLOOR_LEVEL_UP_PENDING;
                    break;
                }
            }
        }

        /* After movement, callbacks require updates left unless a trap is pending. */
        root = &dungeon_player_actor->actor;
        node = root->creature.next_actor_header;
        actors_pending = 0;
        for (actor = NODE_BODY(node); actor != root; actor = NODE_BODY(node)) {
            actor_update_node_cursor = actor->creature.next_actor_header;
            if (((after_movement == 0) ||
                 (actor->creature.pending_turn_updates != 0) ||
                 (loop_status->trap_counts.pending_trap_count != 0)) &&
                ((s32)node->update_callback > 0)) {
                s32 was_busy = has_pending_actor_or_turn_action(NULL);

                if (loop_status->trap_counts.pending_trap_count != 0 && was_busy == 0) {
                    ActorNode *actor_node = (ActorNode *)node;

                    /* With no action pending, only floor traps in the spring phase run. */
                    if (actor_node->body.action_id != ACTOR_STATE_FLOOR_TRAP ||
                        actor_node->body.action_phase != ACTOR_FLOOR_TRAP_SPRING) {
                        node = actor_update_node_cursor;
                        continue;
                    }
                    loop_status->active_actor = NODE_BODY(node);
                }

                callback_address = (s32)node->update_callback | NODE_CALLBACK_RUNS;
                run_actor_turn_callback(node, callback_address);
                if (node->flags & NODE_REMOVE) {
                    break;
                }
                if (actor->creature.pending_turn_updates != 0) {
                    actors_pending++;
                }
                if ((was_busy != 0) && (has_pending_actor_or_turn_action(NULL) == 0)) {
                    break;
                }
            }
            node = actor_update_node_cursor;
        }

        /* Finish the movement frames before spending any extra actor turns. */
        loop_flags = loop_status->flags;
        if (loop_flags & TURN_ACTORS_MOVE) {
            if (loop_status->activity_counts.parts.pending_movement_count == 0) {
                if (loop_status->movement_frames_left != 0) {
                    return;
                }
                loop_status->flags = (loop_flags & ~(TURN_ACTORS_MOVE | TURN_PLAYER_STEP)) | TURN_ACTORS_DONE;
                if (actors_pending != 0) {
                    after_movement = 1;
                    continue;
                }
            }
        } else if (loop_flags & TURN_PLAYER_ATTACK) {
            if (!(loop_flags & TURN_ACTORS_DUE) && (has_pending_actor_or_turn_action(NULL) == 0) &&
                (is_dungeon_action_blocked() == 0)) {
                /* Give the actors one more pass before releasing the attack. */
                if (index_or_count == ATTACK_FIRST_PASS) {
                    index_or_count = ATTACK_EXTRA_PASS;
                    continue;
                }
                finish_player_attack(loop_status);
                return;
            }
        }

        if ((actor == &dungeon_player_actor->actor) && (actors_pending == 0)) {
            loop_status->flags &= ~TURN_PASS_BUSY;
        }

        /* Fast movement can advance again now if no action or display intervenes. */
        final_flags = loop_status->flags;
        if (!(final_flags & TURN_FAST) || (loop_status->active_actor != NULL) ||
            (loop_status->pending_display_owner != NULL) ||
            ((s16)loop_status->activity_counts.parts.pending_action_count != 0) ||
            (loop_status->activity_counts.parts.pending_movement_count == 0)) {
            return;
        }
        loop_status->flags = final_flags & ~TURN_PLAYER_STEP;
    }
}
