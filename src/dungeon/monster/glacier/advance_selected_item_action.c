#include "engine/graphics/select_sprite_entry_api.h"
#include "dungeon/actor.h"
#include "shared/audio_commands.h"
#include "common.h"
#include "sdk/libc.h"
#include "shared/sprite_frame_state.h"
#include "shared/def_table.h"
#include "shared/object_node.h"
#include "shared/record_ptrs.h"
#include "shared/slus_callbacks.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "records/Rec_D_80082E80.h"
#include "shared/entity.h"
#include "engine/cd.h"
#include "dungeon/actor/status.h"
#include "engine/scene.h"
#include "engine/node.h"
#include "engine/node/allocation.h"
#include "dungeon/player/object.h"

/* Sparse views for fields not covered by the existing record types. */
typedef struct {
    u8 pad_00[0xA6];
    u16 field_A6;
} ActiveFieldView_810318E4;

extern u8 D_801708D4;

#include "dungeon/monster/glacier.h"
#include "dungeon/item.h"
#include "dungeon/monster/saber.h"
#include "dungeon/system.h"

extern u8 D_801760FC[];



/* Advances the selected item's action, visual effect, and cleanup states. */
/* Starts a targeted spell with an attached copied sprite, waits for its animation, then recenters and
 * updates status. */
void advance_glacier_spell_action(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor)
{
    SVECTOR position_delta;
    s16 is_special;
    void *active;
    u32 linked;
    u8 linked_x;
    u8 linked_y;
    u8 *selection;
    ObjectNodeHeader *owner_object;
    u8 state;

    is_special = 0;
    owner_object = NODE_HEADER(body);
    state = body->action_phase;
    switch (state) {
    case 0:
        if ((actor->flags1C) & 0x2000) {
            switch ((actor->action_flags) & 0x3FFF) {
            case 7:
                is_special = 1;
                /* fallthrough */
            case 3:
                selection = &actor->abilities[2].id;
                break;
            case 6:
                is_special = 1;
                /* fallthrough */
            case 2:
                selection = &actor->abilities[1].id;
                break;
            case 5:
                is_special = 1;
                /* fallthrough */
            case 1:
                selection = &actor->abilities[0].id;
                break;
            default:
                selection = 0;
                break;
            }
        } else {
            switch ((actor->action_flags) & 0x3FFF) {
            case 3:
                selection = &actor->abilities[2].id;
                break;
            case 2:
                selection = &actor->abilities[1].id;
                break;
            case 1:
                selection = &actor->abilities[0].id;
                break;
            default:
                selection = 0;
                break;
            }
        }

        if (*selection != 0) {
            body->action_state_flags &= 0xFF7F;
            {
                s32 use_special = is_special;

                if (use_special != 0) {
                    active = primary_actor_record;
                    (actor->target) = active;
                    linked = (u32)*(u8 * *)&NODE_HEADER(active)->sprite;
                    (actor->target_tile_x) = ((SpriteFrameState *)linked)->tile_x;
                    (actor->target_tile_y) = ((SpriteFrameState *)linked)->tile_y;
                } else {
                    linked = item_action_definitions[*selection].kind;
                    if (linked == 2) {
                        active = (actor->target);
                        if (active != 0) {
                            linked = (u32)*(u8 * *)&NODE_HEADER(active)->sprite;
                            (actor->target_tile_x) = ((SpriteFrameState *)linked)->tile_x;
                            (actor->target_tile_y) = ((SpriteFrameState *)linked)->tile_y;
                        }
                    } else {
                        {
                            s32 target_x;
                            s32 target_y;

                            target_x = (s32)scan_actor_along_heading(
                                actor, sprite->tile_x, sprite->tile_y,
                                (actor->facing), 0x10);
                            actor->target = (void *)target_x;
                            target_x = abs(actor->target_tile_x);
                            target_y = abs(actor->target_tile_y);
                            (actor->target_tile_x) = target_x;
                            (actor->target_tile_y) = target_y;
                        }
                    }
                }
            }

            if (create_actor_spell_effect(actor, selection, is_special, (u8 *)body + 0x98) == 0) {
                return;
            }
            body->action_timer = 10;
            body->action_phase++;
            play_sound_if_enabled(0x703);
            return;
        }
        position->velocity_z.v = 0;
        position->velocity_y.v = 0;
        position->velocity_x.v = 0;
        set_record_integer_tile_center(position, sprite->tile_x, sprite->tile_y);
        {
            ActorRecord *inner_active_actor;

            inner_active_actor = primary_actor_record;
            g_dungeon_status.active_actor = 0;
            (((ActiveFieldView_810318E4 *)inner_active_actor)->field_A6)--;
        }
        advance_status_timers(actor);
        (actor->pending_turn_updates)--;
        body->unk_8C.address = update_glacier_actor_behavior;
        (actor->target_tile_y) = 0;
        (actor->target_tile_x) = 0;
        (actor->action_flags) &= 0x7FFF;
        return;

    case 1:
        if (get_cd_command_queue_depth() != 0) {
            sprite->flags |= 0x800;
            return;
        }
        sprite->flags &= 0xF7FF;
        body->action_timer = 10;
        body->action_phase++;
        {
            ObjectNodeHeader *effect_object;

            effect_object = allocate_list_node(0x112, &scene_object_list_anchor.next);
            if (effect_object != 0) {
                SelectedItemActionEffectBody *effect_state;
                SpriteFrameState *effect_sprite;
                ObjectPosition *effect_position;
                SpriteFrameState *owner_sprite;
                u8 animation_id;

                effect_state = NODE_BODY(effect_object);
                effect_state->ticks_remaining = 0xF;
                effect_object->update_callback = &D_801708D4;
                effect_state->reference_position = position;
                effect_state->facing = (actor->facing);
                effect_sprite = effect_object->sprite;
                *effect_sprite = *sprite;
                effect_sprite->scale_y = 0x1000;
                effect_sprite->scale_x = 0x1000;
                effect_sprite->color.c.b = 0x80;
                effect_sprite->color.c.g = 0x80;
                effect_sprite->color.c.r = 0x80;
                register_node(effect_object, project_sprite_chain);
                animation_id = D_801760FC[0];
                effect_sprite->frameTable = D_801760FC;
                select_sprite_entry(effect_sprite, animation_id, 0);
                effect_sprite->tpage_abr = 0x20;
                effect_sprite->clut = 0xFF80;
                effect_sprite->flags |= 0xC;

                owner_sprite = owner_object->sprite;
                effect_position = effect_object->position;
                if (resolve_record_orientation_or_fallback(owner_sprite->source, owner_sprite, &position_delta, 0) != 0) {
                    effect_position->x.w.i = position->x.w.i;
                    effect_position->y.w.i = position->y.w.i;
                    effect_position->z.w.i = position->z.w.i;
                    effect_position->x.w.i += position_delta.vx;
                    effect_position->y.w.i += position_delta.vy;
                    effect_position->z.w.i += position_delta.vz;
                }
            }
        }

    case 2:
        {
            u16 timer;

            timer = body->action_timer - 1;
            body->action_timer = timer;
            if ((s16)timer > 0 && !(sprite->flags & 0xE000)) {
                return;
            }
        }
        body->action_state_flags |= 0x80;
        body->action_phase++;
        return;

    case 3:
        if ((sprite->unk_04 == 2 &&
             (sprite->flags & 0x1000)) ||
            (sprite->flags & 0x8000)) {
            sprite->flags |= 0x800;
            body->action_timer = 0x14;
        }
        {
            u16 timer;

            if ((g_dungeon_status.active_actor) == 0) {
                body->action_timer = 0;
            }
            timer = body->action_timer - 1;
            body->action_timer = timer;
            if ((s16)timer <= 0) {
                body->action_timer = 0;
                sprite->flags &= 0xF7FF;
            }
            if (!(sprite->flags & 0xE000)) {
                return;
            }

            position->velocity_z.v = 0;
            position->velocity_y.v = 0;
            position->velocity_x.v = 0;
            set_record_integer_tile_center(position, sprite->tile_x, sprite->tile_y);
            if (*(u8 * *)&sprite->frameTable != glacier_direction_frames) {
                s32 direction_index;

                sprite->frameTable = glacier_direction_frames;
                direction_index = ((g_game_work.view.camera_rotation.parts.viewAngle + (actor->facing) + 0x100) >> 9) & 7;
                select_sprite_entry(sprite, glacier_direction_frames[direction_index], 0);
                sprite->flags &= 0xF7FF;
            }
            if ((g_dungeon_status.active_actor) != 0) {
                return;
            }
            g_dungeon_status.activity_counts.parts.pending_action_count--;
        }
        body->unk_8C.address = update_glacier_actor_behavior;
        advance_status_timers(actor);
        (actor->target_tile_y) = 0;
        (actor->target_tile_x) = 0;
        (actor->pending_turn_updates)--;
        (actor->action_flags) &= 0x7FFF;
        play_sound_if_enabled(AUDIO_FADE_CD_FAST);
        return;
    default:
        return;
    }
}
