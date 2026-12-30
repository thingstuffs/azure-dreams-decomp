#include "engine/graphics/select_sprite_entry_api.h"
#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "dungeon/monster/barong.h"
#include "dungeon/item.h"
#include "dungeon/system.h"
#include "dungeon/data.h"


#include "dungeon/actor/spend_actor_mp_api.h"
#include "dungeon/monster/barong_action_frames.h"
#include "shared/actor_action_flags.h"
#include "shared/actor_property_flags.h"
#include "shared/audio_commands.h"


/* ActorRecord.action_phase of the action with which Barong takes an item and gives another. */
enum BarongReplaceItemPhase {
    BARONG_REPLACE_ITEM_WAIT_ITEM = 0, /* turn to the player and wait up to 120 ticks for the item */
    BARONG_REPLACE_ITEM_TAKE = 1, /* play the first frames */
    BARONG_REPLACE_ITEM_HOLD = 2, /* wait fifteen ticks */
    BARONG_REPLACE_ITEM_STRETCH = 3, /* stretch and squeeze, then create the new item */
    BARONG_REPLACE_ITEM_REST = 4, /* wait nine ticks */
    BARONG_REPLACE_ITEM_FINISH = 5, /* spend MP, give control back */
};

/* Barong faces the player and waits up to 120 ticks for the item event. If it arrives in time, Barong squashes and
 * stretches and tosses a random item (the old one, if no draw fits) before spending MP and releasing the turn. */
void advance_barong_item_replacement(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite_in, ActorRecord *actor_in)
{
    ObjectPosition *position_alias = position;
    SpriteFrameState *sprite = sprite_in;
    ActorRecord *actor = actor_in;

    switch (body->action_phase) {
    case BARONG_REPLACE_ITEM_WAIT_ITEM:
    {
        s32 facing_angle;
        s16 timer;
        u32 actor_flags;

        facing_angle = get_direction_to_player(position_alias);
        facing_angle = (facing_angle << 16) >> 7;
        actor->creature.facing = facing_angle;

        timer = ++body->action_timer;
        if (timer >= 0x78) {
            body->action_phase = BARONG_REPLACE_ITEM_FINISH;
            body->action_timer = 0;
            return;
        }

        actor_flags = actor->creature.property_flags;
        if (!(actor_flags & ACTOR_EVENT_PENDING)) {
            return;
        }
        actor->creature.property_flags = actor_flags & ~ACTOR_EVENT_PENDING;
        body->action_timer = 0;
        body->action_phase++;
        SELECT_VIEW_FRAMES(sprite, barong_item_replacement_start_frames, actor->creature.facing);
        play_sound_if_enabled(AUDIO_FEED_OR_GRAB);
        return;
    }

    case BARONG_REPLACE_ITEM_TAKE:
        if (!(sprite->flags & SPRITE_ANIM_DONE)) {
            return;
        }
        body->action_timer = 0;
        body->action_phase++;
        SELECT_VIEW_FRAMES(sprite, barong_hold_direction_frames, actor->creature.facing);
        sprite->flags |= SPRITE_ANIM_PAUSED;
        return;

    case BARONG_REPLACE_ITEM_HOLD:
    {
        s16 timer;

        timer = ++body->action_timer;
        if (timer < 0xF) {
            return;
        }
        body->action_timer = 0;
        body->action_phase++;
        sprite->flags &= ~SPRITE_ANIM_PAUSED;
        return;
    }

    case BARONG_REPLACE_ITEM_STRETCH:
    {
        s32 scale_x;
        s32 scale_y;
        s16 timer;

        timer = ++body->action_timer;
        if (timer < 3) {
            scale_x = sprite->scale_x - 0x258;
            scale_y = sprite->scale_y + 0x258;
            sprite->scale_x = scale_x;
            sprite->scale_y = scale_y;
            play_sound_if_enabled(AUDIO_BARONG_STRETCH);
        } else if (timer < 7) {
            scale_x = sprite->scale_x;
            scale_y = sprite->scale_y;
            scale_x += 0x258;
            scale_y -= 0x258;
            sprite->scale_x = scale_x;
            sprite->scale_y = scale_y;
        } else if (timer < 0xB) {
            scale_x = sprite->scale_x - 0x258;
            scale_y = sprite->scale_y + 0x258;
            sprite->scale_x = scale_x;
            sprite->scale_y = scale_y;
            play_sound_if_enabled(AUDIO_BARONG_STRETCH);
        } else {
            if (timer < 0xF) {
                scale_x = sprite->scale_x;
                scale_y = sprite->scale_y;
                scale_x += 0x258;
                scale_y -= 0x258;
                sprite->scale_x = scale_x;
                sprite->scale_y = scale_y;
            } else if (timer < 0x11) {
                scale_x = sprite->scale_x - 0x258;
                scale_y = sprite->scale_y + 0x258;
                sprite->scale_x = scale_x;
                sprite->scale_y = scale_y;
            }
        }

        if (body->action_timer < 0x14) {
            return;
        }
        body->action_timer = 0;
        body->action_phase++;
        sprite->scale_x = sprite->scale_y = ONE;
        SELECT_VIEW_FRAMES(sprite, barong_item_replacement_restored_scale_frames, actor->creature.facing);
        play_sound_if_enabled(AUDIO_EAT);
        create_randomized_item_object(body, position_alias, sprite, actor);
        return;
    }

    case BARONG_REPLACE_ITEM_REST:
    {
        s16 timer;

        timer = ++body->action_timer;
        if (timer < 9) {
            return;
        }
        body->action_timer = 0;
        body->action_phase++;
        return;
    }

    case BARONG_REPLACE_ITEM_FINISH:
    {

        g_dungeon_status.activity_counts.parts.pending_action_count--;
        SELECT_VIEW_FRAMES(sprite, barong_carried_direction_frames, actor->creature.facing);
        spend_actor_mp(actor, MP_POINTS(16));
        body->action_callback.handler = update_barong_turn_action;
        g_dungeon_status.active_actor = 0;
        actor->creature.action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
    }
    }

}
