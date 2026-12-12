#include "dungeon/player/saved_held_item_data.h"
#include "shared/game_state.h"
#include "shared/dungeon_actor_callbacks.h"
#include "dungeon/player/input.h"
#include "shared/entity.h"
#include "common.h"
#include "shared/sys_flags.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "dungeon/item.h"
#include "dungeon/level.h"
#include "engine/graphics.h"
#include "dungeon/player.h"
#include "dungeon/system.h"
#include "dungeon/data.h"
#include "dungeon/player/held_item_kind_data.h"

extern s32 measure_directional_stopping_distance(u32 direction_flags, ObjectPosition *origin, SpriteFrameState *sprite, u16 max_steps);


extern u8 player_throw_frame_set[8];


/* Advance the entity action through its motion, animation, and linked-child effects. */
void update_player_jump(PlayerRecord *action, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *entity) {
    s16 effect_id;
    s32 entity_flags;
    s32 direction;
    u16 ticks;
    s32 phase;
    CarriedThrowParameters *child;
    SpriteFrameState *anim_sprite;

    phase = action->actor.action_phase;
    switch (phase) {
    case 0:
        if (sprite->flags & 0x6000) {
            motion->velocity_z.v = 0xFFEA0000;
            if (entity->flags1C & 0x100000) {
                sprite->frameTable = player_throw_frame_set;
            } else {
                sprite->frameTable = player_jump_direction_frames;
            }
            anim_sprite = sprite;
            direction = ((g_game_work.view.camera_rotation.parts.viewAngle + entity->facing + 0x100) >> 9) & 7;
            set_sprite_animation_frame(anim_sprite, ((u8 *)anim_sprite->frameTable)[direction], 0, 1);
            action->actor.action_phase++;
        }
        return;
    case 1:
        ticks = action->actor.action_timer + 1;
        action->actor.action_timer = ticks;
        if ((action->actor.unk_A0.parts.high & 0x10) && ((s16)ticks >= 4)) {
            u8 *animations;
            s32 heading;
            s32 update_direction;

            motion->velocity_z.v = 0;
            if (entity->flags1C & 0x100000) {
                action->actor.unk_8C.handler = handle_carrying_player_input;
            } else {
                anim_sprite = sprite;
                animations = player_throw_followup_frames;
                anim_sprite->frameTable = animations;
                update_direction = ((g_game_work.view.camera_rotation.parts.viewAngle + entity->facing + 0x100) >> 9) & 7;
                set_sprite_animation_frame(anim_sprite, animations[update_direction], 0, 1);
            }
            action->actor.action_phase++;
            return;
        }

        if ((entity->flags1C & 0x300000) == 0x100000) {
            if (!((GAME_STATE->log.head.flags) & 1)) {
                effect_id = measure_directional_stopping_distance(entity->facing, motion, sprite, 8);
                if ((effect_id << 16) != 0) {
                    child = action->unk_124;
                    child->state_flags |= 0x200000;
                    entity->flags1C |= 0x200000;
                    ((CarriedThrowParameters *)action->unk_124)->travel_steps = effect_id;
                    ((CarriedThrowParameters *)action->unk_124)->unk_84 = 0x78;
                    ((CarriedThrowParameters *)action->unk_124)->unk_85 = 2;
                    append_packed_action_record(entity, 0x30, action->actor.action_timer, 0);

                    {
                        s32 saved_state;
                        s32 angle;
                        s32 heading;

                        entity->flags1C &= 0xFFEFFFFF;
                        saved_state = *(s32 *)&held_item_record;
                        *(s32 *)&held_item_record = 0;
                        g_dungeon_status.activity_counts.parts.pending_action_count++;
                        sprite->frameTable = player_jump_frame_set;
                        angle = g_game_work.view.camera_rotation.parts.viewAngle;
                        heading = entity->facing;
                        saved_held_item_word = saved_state;
                        set_sprite_animation_frame(sprite, player_jump_frame_set[((angle + heading + 0x100) >> 9) & 7], 5, 1);
                    }
                    play_sound_if_enabled(0x512);
                    return;
                }
            }
        }
        return;
    case 2:
        anim_sprite = sprite;
        if ((anim_sprite->flags & 0x6000) &&
            ((s16)g_dungeon_status.activity_counts.parts.pending_action_count == 0)) {
            entity_flags = entity->flags1C;
            if (entity_flags & 0x200000) {
                entity->flags1C = entity_flags & 0xFFDFFFFF;
                g_dungeon_status.flags |= 0x412;
                process_unflagged_linked_entries_alt(entity->next_actor_header);
                process_unflagged_linked_entries(entity->next_actor_header);
            }
            action->actor.unk_8C.handler = handle_player_input;
        }
    }
}
