#include "common.h"
#include "dungeon/actor/pending_marked_actor_count_data.h"
#include "slus/imports.h"
#include "dungeon/actor.h"
#include "dungeon/actor/position.h"
#include "shared/dir_step.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "engine/texture.h"

#include "dungeon/player/object/action_state.h"
#include "dungeon.h"
#include "engine/graphics/sprite_animation.h"
#include "shared/sprite_source.h"

#include "dungeon/actor/lifecycle.h"
#include "shared/actor_action_flags.h"
#include "shared/actor_property_flags.h"
#include "shared/actor_status_flags.h"


/* Updates entity facing and applies pending animation changes. */
s32 refresh_actor_facing_and_lifecycle(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *entity) {
    void *active_entity;
    s32 entity_flags;
    s32 direction;
    s32 action_type;
    u16 action_flags;

    if (entity->flags14 & 0x100000) {
        direction = VIEW_DIRECTION(entity->facing);
        if (body->sprite_direction != direction) {
            if (has_direct_actor_sprite_frames(entity) != 0) {
                SpriteSourceEntry **frames = sprite->frameTable;
                select_record_entry_and_value(sprite, frames[direction],
                              sprite->frame_index);
                body->sprite_direction = direction;
            } else {
                u8 *frames = sprite->frameTable;
                select_indirect_table_entry(sprite, frames[direction],
                              sprite->frame_index);
                body->sprite_direction = direction;
            }
        }
        if (dir_sprite_flag[direction] != 0) {
            sprite->flags |= SPRITE_FLIP_X;
        } else {
            sprite->flags &= ~SPRITE_FLIP_X;
        }
        advance_sprite_animation_and_textures(sprite);
        return 1;
    }

    if (entity->flags1C & ACTOR_CONFUSED) {
        action_flags = entity->action_flags;
        if (action_flags & ACTOR_ACTION_PENDING) {
            if (!(action_flags & 0x4000)) {
                action_type = action_flags & ACTOR_ACTION_CODE_MASK;
                if (((u32)(action_type - 5) < 3U) || (action_type == 0xC)) {
                    entity->action_flags = action_flags & ACTOR_ACTION_CLEAR_PENDING_MASK;
                }
            }
        }
    }

    if (!(sprite->flags & SPRITE_OFFSCREEN)) {
        if (body->action_state_flags & 0x400) {
            direction = VIEW_DIRECTION(entity->facing);
            if (has_direct_actor_sprite_frames(entity) != 0) {
                SpriteSourceEntry **frames = sprite->frameTable;
                select_record_entry_and_value(sprite, frames[direction],
                              sprite->frame_index);
            } else {
                u8 *frames = sprite->frameTable;
                select_indirect_table_entry(sprite, frames[direction],
                              sprite->frame_index);
            }
            body->action_state_flags &= 0xFBFF;
        }
    } else {
        body->action_state_flags |= 0x400;
    }

    if ((entity->flags1C & ACTOR_PLAYER_SIDE) ||
        (entity->flags14 & ACTOR_PARTY_MEMBER)) {
        if ((u32)(body->action_id - 0x13) >= 2U) {
            if (entity->pending_turn_updates == 0) {
                if (pending_marked_actor_count == 0) {
                    if (has_pending_dungeon_activity(entity) != 0) {
                        return 0;
                    }
                } else {
                    active_entity = g_dungeon_status.active_actor;
                    if (active_entity != entity) {
                        if ((g_dungeon_status.pending_display_owner == 0) && (active_entity == 0) &&
                            (g_dungeon_status.activity_counts.parts.pending_movement_count == 0) &&
                            !(g_dungeon_status.flags & 0x2008) &&
                            (entity->town_monster_slot == 0xFD)) {
                            g_dungeon_status.active_actor = entity;
                        } else {
                            return 0;
                        }
                    }
                    if (entity->town_monster_slot != 0xFD) {
                        return 0;
                    }
                }
                if (entity->flags1C & 0x400000) {
                    body->action_callback.handler = 0;
                    entity_flags = entity->flags14;
                    entity->flags1C &= 0xFFBFFFFF;
                    if (entity_flags & 0x20000000) {
                        entity->flags14 = entity_flags | 0x400000;
                        begin_actor_flagged_action(body, position, sprite, entity);
                        return 0;
                    }
                    entity->flags14 = entity_flags & 0xFFBFFFFF;
                    {
                        u32 next_anim = entity_flags & ACTOR_PARTY_MEMBER;
                        if (next_anim) {
                            next_anim = 1;
                        } else {
                            next_anim = 2;
                        }
                        body->action_id = next_anim;
                    }
                    body->action_phase = 0;
                } else if (entity->flags1C & 0x02000000) {
                    body->action_callback.handler = 0;
                    entity->movement_queue_state = 0;
                    entity->flags1C &= 0xFDFFFFFF;
                    if (entity->flags14 & 0x20000000) {
                        begin_actor_fade_draw(body, position, sprite, entity);
                        return 0;
                    }
                    body->action_id = 0;
                    body->action_phase = 0;
                }
            }
        }
    }
    return 0;
}
