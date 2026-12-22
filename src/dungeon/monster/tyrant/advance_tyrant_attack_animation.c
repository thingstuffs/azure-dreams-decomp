#include "engine/graphics/select_sprite_entry_api.h"
#include "shared/entity.h"
#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"
#include "shared/actor_action_flags.h"
#include "dungeon/monster/tyrant/advance_tyrant_attack_animation.h"
#include "shared/sprite_frame_state.h"
#include "dungeon/actor.h"
#include "dungeon/effect/screen.h"
#include "dungeon/system.h"

/* Advances a timed actor animation and applies its completion effects. */
void advance_tyrant_attack_animation(ActorRecord *action, ObjectPosition *context, SpriteFrameState *sprite, ActorRecord *actor) {
    s16 ticks_left;
    s32 state;
    s32 volume;
    u8 *facing_frames;

    state = action->action_phase;
    ticks_left = action->action_timer - 1;
    action->action_timer = ticks_left;
    switch (state) {
    case 0:
        if (sprite->flags & SPRITE_OFFSCREEN) {
            action->action_phase = 0xFF;
            sprite->flags |= SPRITE_ANIM_DONE;
            resolve_attack_damage_and_effects(actor, sprite, actor->facing, 1);
            return;
        }
        if (action->action_state_flags & 0x8000) {
            sprite->frameTable = tyrant_attack_hold_frames;
            ticks_left = 10;
        } else {
            sprite->frameTable = tyrant_attack_direction_frames;
            ticks_left = 4;
        }
        action->action_timer = ticks_left;
        facing_frames = sprite->frameTable;
        select_sprite_entry(sprite, facing_frames[VIEW_DIRECTION(actor->facing)],
            0);
        action->action_phase++;
        return;
    case 1:
        if ((ticks_left << 16) > 0)
            return;
        play_sound_if_enabled(0x809);
        resolve_attack_damage_and_effects(actor, sprite, actor->facing, 1);
        action->action_phase = 0xFF;
        return;
    case 0xFF:
        if ((sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) == 0)
            return;
        set_record_integer_tile_center(context, sprite->tile_x, sprite->tile_y);
        volume = 0x100;
        if (action->action_state_flags & 0x8000)
            volume = 0x800;
        spend_actor_mp(actor, volume);
        action->unk_8C.handler = update_dungeon_actor_behavior;
        g_dungeon_status.active_actor = 0;
        advance_status_timers(actor);
        if (actor->pending_turn_updates == 0) {
            actor->action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
            return;
        }
        actor_update_node_cursor = NODE_HEADER(actor);

        return;
    default:
        return;
    }
}
