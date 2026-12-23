#include "dungeon/level/unlink_entity_node_api.h"
#include "common.h"
#include "dungeon/monster/kid.h"
#include "shared/object_flags.h"
#include "shared/dungeon_status.h"
#include "shared/dir_step.h"
#include "dungeon/actor.h"
#include "dungeon/system.h"
#include "dungeon/player/object.h"
#include "shared/object_node.h"





#include "dungeon/level/update_map_cell_flags_with_item_limit_api.h"
#include "shared/actor_property_flags.h"
#include "shared/actor_status_flags.h"
#include "dungeon/actor/state_ids.h"
#include "dungeon/level/map_cell_flags.h"

/* Advance an entity through directional motion, fading, and removal. */
void advance_kid_defeat_sequence(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *entity) {
    s32 sound_flags;
    s32 direction_x;
    s32 direction_y;
    s32 direction_offset;
    s32 status_flags;
    u32 phase;
    u32 sound_x;
    u32 sound_y;
    u8 brightness;

    phase = body->action_phase;
    direction_offset = (entity->movement_facing >> 8) & 0xE;
    direction_x = dir_step_x[direction_offset >> 1];
    direction_y = dir_step_y[direction_offset >> 1];
    switch (phase) {
    case ACTOR_HOP_DEFEAT_JUMP:
    {
        ActorRecord *entity_view = entity;
        u32 clear_bit_27 = 0xF7FFFFFF;
        u32 clear_bit_18;
        u32 entity_flags;
        u16 anim_flags;

        anim_flags = body->action_state_flags;
        clear_bit_18 = -0x40001;
        anim_flags |= ACTION_NO_GRAVITY;
        body->action_state_flags = anim_flags;
        entity_flags = (entity_view->flags1C);
        entity_flags &= clear_bit_27;
        entity_flags &= clear_bit_18;
        entity_view->flags1C = entity_flags;
        motion->velocity_x.v = direction_x << 0x10;
        motion->velocity_y.v = direction_y << 0x10;
        motion->velocity_z.v = -0xC0000;
        play_sound_if_enabled(0x805);
        body->action_phase++;
    }
    /* fallthrough */
    case ACTOR_HOP_DEFEAT_FALL:
        motion->velocity_z.v += 0x1C000;
        if ((s16)g_dungeon_status.activity_counts.parts.pending_action_count != 0) {
            return;
        }
        body->action_phase++;
    /* fallthrough */
    case ACTOR_HOP_DEFEAT_ANNOUNCE:
        status_flags = entity->flags14;
        if (status_flags & ACTOR_PARTY_MEMBER) {
            if (!(status_flags & ACTOR_STAND_IN)) {
                announce_familiar_defeat(entity);
            }
        }
        sprite->tpage_abr = BLEND_ADD_QUARTER;
        sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
        body->action_phase++;
    /* fallthrough */
    case ACTOR_HOP_DEFEAT_PLAY_OUT:
        motion->velocity_z.v += 0x1C000;
        if (!(sprite->flags & SPRITE_ANIM_DONE)) {
            return;
        }
        body->action_timer = 0x80;
        body->action_phase++;
        return;
    case ACTOR_HOP_DEFEAT_FADE_OUT:
    {
        ActorRecord *entity_view = entity;
        entity_view->flags1C |= ACTOR_NO_STATUS_TINT;
        motion->velocity_z.v += 0x20000;
        brightness = body->action_timer;
        sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = brightness;
        body->action_timer -= 0x18;
        if (body->action_timer >= 0x18) {
            return;
        }
        if (g_dungeon_status.pending_display_owner == NODE_HEADER(entity)) {
            *(s32 *)&g_dungeon_status.pending_display_owner &= ~DISPLAY_OWNER_BUSY;
        }
        distribute_experience_and_report_gains(entity);
        detach_record_and_update_slot_state(entity);
        sound_x = sprite->tile_x;
        sound_y = sprite->tile_y;
        sound_flags = TILE_OTHER_SIDE_COUNT_MASK;
        if (entity_view->flags1C & ACTOR_PLAYER_SIDE) {
            sound_flags = TILE_PLAYER_SIDE_COUNT_MASK;
        }
        update_map_cell_flags_with_item_limit(sound_x, sound_y, sound_flags);
        unlink_entity_node(entity);
        NODE_MARK_REMOVE(entity);
        return;
    }
    default:
        return;
    }
}
