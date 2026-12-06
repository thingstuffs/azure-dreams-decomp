#include "shared/entity.h"
/* Actor path dispatch and its file-private helper. */
#include "common.h"
#include "shared/sys_flags.h"
#include "shared/record_ptrs.h"
#include "shared/dungeon_status.h"
#include "records/Rec_func_800C9F34_arg0.h"
#include "dungeon/actor.h"
#include "dungeon/level.h"
#include "dungeon/player/object.h"
static void advance_actor_along_path_points(ActorRecord *body, s32 unused, SpriteFrameState *sprite, ActorRecord *actor);
#include "dungeon/item/find_active_rect_containing_point_api.h"
#include "dungeon/actor/state.h"
#include "shared/dungeon_moving_views.h"
#include "shared/actor_status.h"
#include "dungeon/item.h"
#include "dungeon.h"
/* Routes actor updates through path movement, defeat or level checks, and pending action selection. */
void dispatch_actor_behavior_state(ActorRecord *actor_state, s32 context, SpriteFrameState *sprite, ActorRecord *entity) {

    if (g_dungeon_status.flags & 0x1000) {
        actor_state->action_id = 0xE;
        advance_actor_along_path_points(actor_state, context, sprite, entity);
        return;
    }
    if (!(g_dungeon_status.flags & 0x2000)) {
        actor_state->action_id = 0xE;
        entity->flags1C =
            entity->flags1C | 0x40000;
        actor_state->action_state_flags = actor_state->action_state_flags & 0xFFF7;
        if (entity->hp == 0 || ((*(u16 *)0x80013714) & 8) != 0) {
            set_actor_action_state_eight(actor_state, context, sprite);
            return;
        }
        if ((can_entity_gain_level(entity) << 0x10) != 0) {
            if ((g_dungeon_status.active_actor == entity) &&
                ((s16)g_dungeon_status.activity_counts.parts.pending_action_count == 0) &&
                !(g_dungeon_status.flags & 8)) {
                entity->experience = 0;
                g_dungeon_status.active_actor = 0;
            }
            return;
        }
    }
    sprite->room_index = find_active_rect_containing_point(
        sprite->tile_x, sprite->tile_y);
    if ((entity->pending_turn_updates > 0) &&
        (!(g_dungeon_status.flags & 0x2000) ||
         ((check_entity_relation(entity,
            NODE_BODY(primary_actor_record->previous_actor_header)) << 0x10) == 0))) {
        choose_best_eligible_entry_for_actor(actor_state, context, sprite);
    }
}

/* Advances to the next stored path tile, updates facing, and sets the movement animation duration. */
static void advance_actor_along_path_points(ActorRecord *body_arg, s32 unused, SpriteFrameState *sprite_arg, ActorRecord *actor_arg)
{
    SpriteFrameState *sprite = sprite_arg;
    ActorRecord *body = body_arg;
    s32 step_count;
    s32 old_x;
    s32 old_y;
    ActorRecord *actor = actor_arg;

    if (((s8)actor->movement_queue_state) <= 0) {
        return;
    }
    if (actor->movement_queue_state <= actor->unk_8A) {
        return;
    }

    old_x = sprite->tile_x;
    old_y = sprite->tile_y;
    sprite->tile_x =
        ((ActorStatusBytesView *)((u8 *)actor + actor->unk_8A))->path_x;
    sprite->tile_y =
        ((ActorStatusBytesView *)((u8 *)actor + actor->unk_8A))->path_y;
    actor->unk_8A = actor->unk_8A + 1;

    actor->facing =
        get_rounded_facing_and_rounding_flag(old_x, old_y, sprite->tile_x,
                      sprite->tile_y, &body->action_state_flags);
    actor->flags1C |= 0x40000000;
    body->action_id = 0xF;
    body->unk_8C.word = 0;

    if (g_dungeon_status.flags & 0x80) {
        body->action_timer = 0;
        return;
    }

    body->action_timer = 8;
    step_count = actor->movement_queue_state;
    if (step_count > 0) {
        body->action_timer = 8 / step_count;
    }
}
