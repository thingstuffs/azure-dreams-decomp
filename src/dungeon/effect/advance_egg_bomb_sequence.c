#include "dungeon/effect.h"
#include "dungeon/actor.h"
#include "dungeon/actor/status.h"
#include "shared/actor_status_ids.h"
#include "common.h"
#include "dungeon/monster/monster_resource_slots.h"
#include "shared/entity.h"
#include "shared/record_ptrs.h"
#include "shared/game_work.h"
#include "shared/object_flags.h"
#include "shared/dungeon_status.h"
#include "dungeon/level.h"
#include "slus.h"
#include "dungeon/item/message.h"
#include "engine/util.h"
#include "dungeon/item.h"
#include "dungeon/effect/egg_bomb.h"
#include "dungeon/system.h"
#include "engine/entity.h"

#include "dungeon/actor/effect.h"
#include "dungeon/player/object.h"
#include "shared/object_node.h"
#include "shared/dungeon_floor.h"
#include "shared/gpu_packets.h"
#include "shared/actor_status_flags.h"
#include "shared/actor_action_flags.h"

/* Spawns and levels the egg bomb monster, then advances its activation and cleanup. */
void update_egg_bomb_sequence(EggBombBody *egg_bomb, ObjectPosition *position, SpriteFrameState *sprite) {
    s16 spawn_x;
    s16 spawn_y;
    s32 held_x;
    s32 held_y;
    u16 facing;
    ActorRecord *monster;
    ActorRecord *tracked_monster;
    ActorRecord *action_target;
    void *message_start;
    s16 action_id;
    s32 target_experience;
    s16 egg_bomb_level;
    GameWork *game_work;

    game_work = &g_game_work;
    switch (egg_bomb->phase) {
    case EGG_BOMB_SUMMON:
        if (find_valid_nearby_position(NULL, (u16)position->x.w.i >> TILE_SHIFT, (u16)position->y.w.i >> TILE_SHIFT,
                                       &spawn_x, &spawn_y) == 0) {
            g_dungeon_status.activity_counts.parts.pending_action_count--;
            display_formatted_context_message(egg_bomb_no_room_message);
            (NODE_HEADER(egg_bomb)->flags) = NODE_HEADER(egg_bomb)->flags | NODE_REMOVE;
            object_flag_block.flags |= OBJECT_REMOVE_PENDING;
            return;
        }
        held_x = spawn_x;
        held_y = spawn_y;
        monster = load_monster_code_module(
            egg_bomb->item.subtype, find_or_retain_sprite_resource_slot(egg_bomb->item.subtype, MONSTER_SLOT_SUMMONED),
            MONSTER_MODULE_WAIT)(MONSTER_SPAWN_HELPER, held_x, held_y, position->z.w.i - 0x20);
        egg_bomb->monster = monster;
        if (monster != NULL) {
            ActorRecord *body;
            ActorRecord *actor;
            s32 uncapped_level;
            u8 *text_start;
            s32 clear_opcode;
            u8 *text_cursor;
            ActorRecord *summoned_actor;
            ActorRecord *player;

            set_packed_2bit_flag(monster->creature.species, CATALOG_MARK_AVAILABLE);
            unmark_selected_item(egg_bomb);
            init_monster_from_stats(monster, monster->creature.species);
            apply_actor_template_and_class(monster, monster->creature.species, NULL);
            monster->creature.town_monster_slot = TOWN_MONSTER_EGG_BOMB;
            body = monster;
            actor = body;

            set_or_clear_actor_status_slot(actor, STATUS_NO_TILE_OCCUPANCY, 0);
            uncapped_level = dungeon_player_actor->actor.creature.level + 0x32;
            egg_bomb_level = uncapped_level;
            if (uncapped_level >= ACTOR_LEVEL_LIMIT) {
                egg_bomb_level = ACTOR_LEVEL_MAX;
            }
            /*
             * BUG: level-99 EXP still satisfies the loop test, but raise_entity_level stops changing
             * the level at 99. Stop at the cap to avoid an infinite spawn loop.
             * Found and documented by the Azure Dreams community
             * (adrando.com/guide/bugs.html).
             */
            target_experience = entity_level_thresholds[egg_bomb_level];
            monster->creature.experience = target_experience;
            if ((u32)target_experience >= (u32)entity_level_thresholds[monster->creature.level]) {
                s32 *level_thresholds = entity_level_thresholds;
                do {
                    raise_entity_level(monster, LEVEL_UP_NO_MESSAGE);
                } while ((u32)level_thresholds[monster->creature.level] <=
                         (u32)monster->creature.experience);
            }
            text_cursor = get_unused_text_buffer();
            clear_opcode = SCRIPT_OP_CLEAR_TEXT_WINDOW;
            text_start = text_cursor;
            message_start = text_start;
            text_cursor = write_text_byte_and_advance(clear_opcode, text_start);
            clear_byte_and_advance(expand_text_control_codes(
                egg_bomb_spawn_suffix_text,
                write_text_byte_and_advance(
                    SCRIPT_OP_NEW_LINE,
                    append_entity_display_text(monster,
                                               expand_text_control_codes(egg_bomb_spawn_prefix_text, text_cursor)))));
            display_text_with_fullwidth_adjustment(message_start);
            summoned_actor = monster;
            player = &dungeon_player_actor->actor;
            egg_bomb->frames_left = 16;
            move_actor_after_in_turn_order(summoned_actor, player);
            egg_bomb->phase++;
        }

        break;
    case EGG_BOMB_WAIT:
        egg_bomb->frames_left--;
        if ((egg_bomb->frames_left > 0) && !(sprite->flags & SPRITE_OFFSCREEN) &&
            (game_work->controller.pressed == 0)) {
            break;
        }
        egg_bomb->phase++;
        break;
    case EGG_BOMB_QUEUE_ACTION:
        monster = egg_bomb->monster;
        if (egg_bomb->monster_removed == 0) {
            monster->creature.target = choose_nearest_target_actor(NODE_HEADER(monster)->sprite, monster, 2);
            g_dungeon_status.flags |= TURN_COUNT_DUE;
            action_target = monster->creature.target;
            monster->creature.action_flags = ACTOR_ACTION_PENDING | TURN_ACTION_WAIT;
            if (action_target != NULL) {
                action_id = choose_usable_ability_or_attack(monster, action_target, &facing, TURN_PREFER_ABILITY);
                monster->creature.facing = facing;
                if (action_id >= 0) {
                    monster->creature.action_flags = action_id | ACTOR_ACTION_PENDING;
                }
            }
        }
        dungeon_player_actor->pending_item_action = NULL;
        monster->creature.state_flags |= ACTOR_LEAVE_PENDING;
        g_dungeon_status.activity_counts.parts.pending_action_count--;
        (NODE_HEADER(egg_bomb)->flags) = NODE_HEADER(egg_bomb)->flags | NODE_REMOVE;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
        break;
    }
    tracked_monster = egg_bomb->monster;
    if ((tracked_monster != NULL) && (NODE_HEADER(tracked_monster)->flags & NODE_REMOVE)) {
        egg_bomb->monster_removed = 1;
    }
}
