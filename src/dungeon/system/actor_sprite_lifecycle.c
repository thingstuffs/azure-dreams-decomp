#include "shared/actor_property_flags.h"
#include "shared/actor_status_flags.h"
/* Actor sprite lifecycle and its file-private helper. */
#include "common.h"
#include "dungeon/actor/pending_marked_actor_count_data.h"
#include "dungeon/actor.h"
#include "shared/sprite_frame_state.h"
#include "shared/dir_step.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "shared/object_node.h"
static s32 has_direct_actor_sprite_frames(ActorRecord *record);
#include "dungeon/player/object/action_state.h"
#include "engine/texture.h"
#include "slus.h"
#include "shared/sprite_source.h"

#include "dungeon/actor/lifecycle.h"

static s32 has_direct_actor_sprite_frames(ActorRecord *record) {
    if (NODE_HEADER(record)->sprite->frame_entry == 0) {
        return 1;
    }

    {
        s32 value_offset = record->species - 46;

        return (u32)value_offset < 2;
    }
}

/* Updates directional sprite frames and starts pending actor actions when dungeon activity allows. */
s32 refresh_actor_facing_and_lifecycle(ActorRecord *anim, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *entity) {
    void *active_entity;
    s32 entity_flags;
    s32 direction;
    s32 action_type;
    u16 action_flags;

    if (entity->flags14 & 0x100000) {
        direction = ((g_game_work.view.camera_rotation.parts.viewAngle + entity->facing + 0x100) >> 9) & 7;
        if (anim->sprite_direction != direction) {
            if (has_direct_actor_sprite_frames(entity) != 0) {
                SpriteSourceEntry **frames = sprite->frameTable;
                select_record_entry_and_value(sprite, frames[direction],
                              sprite->frame_index);
                anim->sprite_direction = direction;
            } else {
                u8 *frames = sprite->frameTable;
                select_indirect_table_entry(sprite, frames[direction],
                              sprite->frame_index);
                anim->sprite_direction = direction;
            }
        }
        if (dir_sprite_flag[direction] != 0) {
            sprite->flags |= 1;
        } else {
            sprite->flags &= 0xFFFE;
        }
        advance_sprite_animation_and_textures(sprite);
        return 1;
    }

    if (entity->flags1C & ACTOR_CONFUSED) {
        action_flags = entity->action_flags;
        if (action_flags & 0x8000) {
            if (!(action_flags & 0x4000)) {
                action_type = action_flags & 0x3FFF;
                if (((u32)(action_type - 5) < 3U) || (action_type == 0xC)) {
                    entity->action_flags = action_flags & 0x7FFF;
                }
            }
        }
    }

    if (!(sprite->flags & 0x8000)) {
        if (anim->action_state_flags & 0x400) {
            direction = ((g_game_work.view.camera_rotation.parts.viewAngle + entity->facing + 0x100) >> 9) & 7;
            if (has_direct_actor_sprite_frames(entity) != 0) {
                SpriteSourceEntry **frames = sprite->frameTable;
                select_record_entry_and_value(sprite, frames[direction],
                              sprite->frame_index);
            } else {
                u8 *frames = sprite->frameTable;
                select_indirect_table_entry(sprite, frames[direction],
                              sprite->frame_index);
            }
            anim->action_state_flags &= 0xFBFF;
        }
    } else {
        anim->action_state_flags |= 0x400;
    }

    if ((entity->flags1C & ACTOR_PLAYER_SIDE) ||
        (entity->flags14 & ACTOR_PARTY_MEMBER)) {
        if ((u32)(anim->action_id - 0x13) >= 2U) {
            if (entity->pending_turn_updates == 0) {
                if (pending_marked_actor_count == 0) {
                    if ((has_pending_dungeon_activity(entity) << 0x10) != 0) {
                        return 0;
                    }
                } else {
                    active_entity = g_dungeon_status.active_actor;
                    if (active_entity != entity) {
                        if ((((s32)g_dungeon_status.pending_display_owner) == 0) && (active_entity == 0) &&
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
                    anim->unk_8C.handler = 0;
                    entity_flags = entity->flags14;
                    entity->flags1C &= 0xFFBFFFFF;
                    if (entity_flags & 0x20000000) {
                        entity->flags14 = entity_flags | 0x400000;
                        begin_actor_flagged_action(anim, position, sprite, (EntityRec *)entity);
                        return 0;
                    }
                    entity->flags14 = entity_flags & 0xFFBFFFFF;
                    {
                        u32 next_anim = entity_flags & 0x4000;
                        if (next_anim) {
                            next_anim = 1;
                        } else {
                            next_anim = 2;
                        }
                        anim->action_id = next_anim;
                    }
                    anim->action_phase = 0;
                } else if (entity->flags1C & 0x02000000) {
                    anim->unk_8C.handler = 0;
                    entity->movement_queue_state = 0;
                    entity->flags1C &= 0xFDFFFFFF;
                    if (entity->flags14 & 0x20000000) {
                        begin_actor_fade_draw(anim, position, sprite, entity);
                        return 0;
                    }
                    anim->action_id = 0;
                    anim->action_phase = 0;
                }
            }
        }
    }
    return 0;
}
