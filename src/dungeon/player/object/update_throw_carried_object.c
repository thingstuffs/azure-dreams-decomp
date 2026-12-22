#include "dungeon/actor/actor_page.h"
#include "dungeon/player/saved_held_item_data.h"
#include "shared/dungeon_actor_callbacks.h"
#include "dungeon/player/input.h"
#include "shared/sprite_frame_state.h"
#include "shared/entity.h"
#include "dungeon/player/object.h"
#include "dungeon/player.h"
#include "common.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "dungeon/level.h"
#include "engine/graphics.h"
#include "dungeon/data.h"
#include "dungeon/player/familiar_frames.h"
#include "shared/actor_status_flags.h"
#include "dungeon/player/action_handlers_data.h"






/* Advances an actor's action state, updating linked-object flags and directional animation. */
void update_throw_carried_object(ActorRecord *actor, ObjectPosition *motion, SpriteFrameState *animation, ActorRecord *entity) {
    s16 countdown;
    s32 direction;
    s32 saved_value;
    s16 action_result;
    u32 mask_or_base;
    void *object_or_base;
    SpriteFrameState *init_anim;
    s32 init_entry;
    u32 set_mask;
    u32 linked_flags;
    ActorRecord *linked_object;
    ActorRecord *linked_result;
    SpriteFrameState *active_anim;
    u8 *active_table;
    s32 entity_angle;
    s32 active_entry;
    s32 effect_duration;
    u32 entity_flags;
    DungeonObjectFlagPage *page;
    PlayerRecord *player;
    u8 *frames;

    switch (actor->action_phase) {
    case PLAYER_THROW_JUMP:
        init_anim = animation;
        motion->velocity_z.v = -0x160000;
        init_anim->frameTable = player_throw_frame_set;

        init_entry = VIEW_DIRECTION(entity->facing);
        set_sprite_animation_frame(init_anim, player_throw_frame_set[init_entry], 0, 1);
        actor->action_phase++;
        return;

    case PLAYER_THROW_RELEASE:
        actor->action_timer--;
        if ((s16)actor->action_timer > 0) {
            return;
        }

        action_result = measure_directional_stopping_distance(entity->facing, motion, animation, 8);
        if (action_result == 0) {
            actor->action_phase++;
            return;
        }
        player = (PlayerRecord *)actor;

        mask_or_base = 0xFFEF0000;
        linked_object = player->unk_124;
        set_mask = 0x200000;
        linked_flags = linked_object->flags1C;
        mask_or_base |= 0xFFFF;
        linked_flags |= set_mask;
        linked_object->flags1C = linked_flags;
        linked_result = player->unk_124;
        active_anim = animation;
        linked_result->action_param = action_result;
        effect_duration = 0x78;
        object_or_base = player->unk_124;
        ((ActorRecord *)object_or_base)->accuracy = effect_duration;
        object_or_base = player->unk_124;
        ((ActorRecord *)object_or_base)->attack_bonus = 2;
        entity_flags = entity->flags1C;
        entity_flags &= mask_or_base;
        /* BYTES: The held item word is reached through the page base; naming it as the held item record changes the compiled unit. */
        mask_or_base = 0x80080000;
        page = (DungeonObjectFlagPage *)((u8 *)mask_or_base);
        saved_value = *(s32 *)&page->held_item;
        object_or_base = &g_dungeon_status;
        *(s32 *)&page->held_item = 0;
        active_table = player_jump_frame_set;
        entity->flags1C = entity_flags;
        countdown = ((DungeonGlobalStatus *)object_or_base)->activity_counts.parts.pending_action_count;
        countdown++;
        ((DungeonGlobalStatus *)object_or_base)->activity_counts.parts.pending_action_count = countdown;
        active_anim->frameTable = active_table;
        active_entry = g_game_work.view.camera_rotation.parts.viewAngle;
        entity_angle = entity->facing;
        saved_held_item_word = saved_value;
        active_entry += entity_angle;
        active_entry += 0x100;
        active_entry >>= 9;
        active_entry &= 7;
        set_sprite_animation_frame(active_anim, active_table[active_entry], 5, 1);
        actor->action_phase++;
        return;

    case PLAYER_THROW_LAND:
        {
            s32 next_entry;
            SpriteFrameState *next_anim;

            if (!(actor->action_work.player.input_flags & 0x10)) {
                return;
            }
            motion->velocity_z.v = 0;
            next_anim = animation;
            if (entity->flags1C & ACTOR_CARRYING) {
                actor->action_phase++;
            return;
            }
            next_anim->frameTable = player_throw_followup_frames;

            next_entry = VIEW_DIRECTION(entity->facing);
            set_sprite_animation_frame(next_anim, player_throw_followup_frames[next_entry], 0, 1);
            actor->action_phase++;
            return;
        }

    case PLAYER_THROW_FINISH:
        if ((s16)g_dungeon_status.activity_counts.parts.pending_action_count != 0) {
            return;
        }
        g_dungeon_status.flags |= 0x412;
        process_unflagged_linked_entries_alt(entity->next_actor_header);
        process_unflagged_linked_entries(entity->next_actor_header);
        if (entity->flags1C & ACTOR_CARRYING) {
            actor->action_callback.player_handler = handle_carrying_player_input;
            animation->frameTable = player_carry_frames;
        } else {
            actor->action_callback.player_handler = handle_player_input;
            animation->frameTable = player_wait_frames;
        }
        direction = VIEW_DIRECTION(entity->facing);
        frames = animation->frameTable;
        set_sprite_animation_frame(animation, frames[direction], 0, 1);
        actor->action_phase++;
    }
}
