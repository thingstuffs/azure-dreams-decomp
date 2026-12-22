#include "common.h"
#include "shared/game_state.h"
#include "shared/dungeon_height_query.h"
#include "shared/entity.h"
#include "shared/sys_flags.h"
#include "shared/dungeon_status.h"
#include "shared/dir_step.h"
#include "shared/dungeon_moving_views.h"
#include "dungeon/player/position.h"
#include "dungeon/system.h"
#include "dungeon/item.h"
#include "dungeon/level.h"
#include "shared/actor_property_flags.h"
#include "shared/actor_status_flags.h"
typedef struct Ent Ent;

typedef long long s64;

void *find_eligible_actor_at_tile_and_height(ActorRecord *actor, s32 x, s32 y_in, s16 value);
ActorRecord *prepare_directional_attack(ActorRecord *, SpriteFrameState *, u32, s32, ActorRecord *);

/* Selects a target in the facing direction and initializes the entity action state. */
s32 begin_front_tile_attack(ActorRecord *body, ObjectPosition *unused, SpriteFrameState *position_arg, ActorRecord *actor_arg) {
    register ActorRecord *actor = actor_arg;
    s32 direction;
    ActorRecord *target;

    direction = ((u16) actor->facing >> 9) & 7;
    if ((check_diagonal_side_height(direction, position_arg->tile_x, position_arg->tile_y,
        actor->ground_height - 0x20) << 0x10) != 0) {
        target = find_eligible_actor_at_tile_and_height(actor, (position_arg->tile_x
            + (u16)dir_step_x[direction]) & 0xFFFF, (position_arg->tile_y
            + (u16)dir_step_y[direction]) & 0xFFFF, (s16) actor->ground_height);
        actor->target = target;
        if (!(GAME_STATE->log.head.flags & 1) && (target != 0)
            && (target->flags14 & ACTOR_PARTY_MEMBER)
            && (GAME_STATE->options.toggle_flags & 1) && !(actor->flags1C & (ACTOR_BLIND | ACTOR_CONFUSED))) {
            actor->target = NULL;
            return 0;
        }
        prepare_directional_attack(actor, position_arg, (s16) actor->facing, 1, 0);
    } else {
        actor->target = NULL;
    }
    body->action_id = 0x11;
    body->action_phase = 0;
    body->unk_8C.handler = 0;
    g_dungeon_status.active_actor = actor;
    body->unk_A4.halves.high = 0;
    body->action_state_flags = (u16) ((body->action_state_flags | 0x2000) & 0xEFFF);
    g_dungeon_status.flags = (u16) (g_dungeon_status.flags | 0x400);
    process_unflagged_linked_entries_alt(actor->next_actor_header);
    append_packed_action_record(actor, 0x18, 0, 0);
    if (check_action_available_without_nearby_actor() != 0) {
        g_dungeon_status.flags = (u16) (g_dungeon_status.flags | 0x80);
    }
    body->action_timer = 6;
    ((PlayerRecord *)body)->special_attack = 0;
    return 0;
}
