#include "shared/audio_commands.h"
#include "shared/sound_state.h"
#include "dungeon/globals.h"
#include "sdk/libc.h"
#include "dungeon/system.h"
#include "engine/texture.h"

struct ObjectPosition;
#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"
#include "common.h"
#include "engine/node/registration.h"
#include "shared/slus_cd_callback.h"
#include "shared/slus_callbacks.h"
#include "shared/dungeon_effect_status.h"
#include "shared/game_work.h"
#include "shared/object_flags.h"
#include "shared/dungeon_status.h"
#include "shared/dungeon_image_buffer.h"
#include "shared/entity.h"
#include "records/Rec_D_80082E80.h"
#include "slus.h"
#include "engine/graphics.h"
#include "dungeon/effect.h"
#include "dungeon/monster/unicorn.h"
#include "dungeon/item.h"
#include "dungeon/data.h"
#include "dungeon/level/update_map_cell_flags_with_item_limit_api.h"

#ifndef NULL
#define NULL 0
#endif


extern s32 lookup_masked_byte_table(ActorRecord *actor);
#include "dungeon/level/unlink_entity_node_api.h"
extern void *advance_staged_entity_load(); /* Unprototyped: uses the value as a pointer where the definition has an integer (or the reverse) */
extern void *create_status_linked_render_effect();
#include "dungeon/monster/unicorn/update_tinted_sprite_effect.h"

   /* the 0x2 bytes before arg0 in update_unicorn_transition, addressed as arg0[-1] */

/* Updates an actor transition through turning, color fading, effects, and replacement. */
/* Loads Unicorn's transition effects, fades the view tint and emits angular sparks, then replaces the
 * actor and restores facing. */
void update_unicorn_transition(ActorRecord *action, ObjectPosition *position, SpriteFrameState *entity, ActorRecord *actor) {
    ObjectNodeHeader *node;
    SpriteFrameState *effect_sprite;
    GameWork *work = &g_game_work;
    u32 color;
    u8 state;
    s32 next_state;

    state = action->action_phase;
    switch (state) {

    case 0:
    {
        next_state = action->action_phase + 1;
        action->action_phase = next_state;
        return;
    }

    case 1:
        run_cd_image_commands(unicorn_image_commands, unicorn_image_load_done, 0);
        action->unk_B0.halves.low = 0;
        action->action_phase++;
        actor->unk_8A = actor->facing;
        actor->flags1C = (actor->flags1C & (0xFFFBFFFF));

    case 2:
    {
        s32 direction;
        u16 angle;

        direction = ((g_game_work.view.camera_rotation.parts.viewAngle + actor->facing + 0x100) >> 9) & 7;
        angle = actor->facing;
        if (((u8 *)unicorn_image_load_done)[0] == 0 || direction != 2) {
            if (direction == 2) {
                return;
            }
            actor->facing = angle + 0x200;
            return;
        }
        run_cd_image_commands(unicorn_image_commands, unicorn_image_load_done, 1);
        sound_set_cd_cue_parameters(0, cd_cue_base, 0x04000AD4, 0x05000CC4);
        Control_CD(0x15, read_stream_cue_start_offset(), 0);
        unicorn_effect_load_done[0] = 0;
        Control_CD(0xFF, set_byte_one, unicorn_effect_load_done);
        select_nearby_target_and_initialize_slot(NODE_HEADER(actor), position, 8, 0x300);
        action->action_timer = 0x10;
        action->action_phase++;
    }

    case 3:
    {
        u16 old_timer = action->action_timer;
        u16 timer = old_timer - 1;
        ActorEffectColor *target_color;

        action->action_timer = timer;
        if ((s32)(timer << 16) <= 0) {
            u8 cd_done = unicorn_effect_load_done[0];
            action->action_timer = old_timer;
            if (cd_done == 0) {
                return;
            }
            action->action_phase++;
            play_sound_if_enabled(AUDIO_PLAY_CD_CUE);
            return;
        }

        target_color = actor_effect_color_targets[lookup_masked_byte_table(actor)];
        work->view.tint.parts.tint_r +=
            (target_color->r - work->view.tint.parts.tint_r) /
            action->action_timer;
        work->view.tint.parts.tint_g +=
            (target_color->g - work->view.tint.parts.tint_g) /
            action->action_timer;
        work->view.tint.parts.tint_b +=
            (target_color->b - work->view.tint.parts.tint_b) /
            action->action_timer;
        return;
    }

    case 4:
        node = allocate_flagged_object_node(0x12);
        if (node == NULL) {
            return;
        }
        node->update_callback = D_801745D8;
        register_node(node, D_80173F68);
        color = 0x00808080;
        action->unk_AC.address = node;
        node->position->x.v = position->x.v;
        node->position->y.v = position->y.v;
        node->position->z.v = position->z.v;
        {
            ObjectPosition *effect_pos = node->position;
            s32 pos_z = position->z.v;

            unicorn_sprite_vertex_y_offset[0] = -0x10;
            effect_pos->z.v = pos_z;
        }
        effect_sprite = node->sprite;
        effect_sprite->scale_y = 0x1000;
        effect_sprite->scale_x = 0x1000;
        effect_sprite->color.word = color;
        {
            s16 effect_index = lookup_masked_byte_table(actor) - 1;

            if (effect_index < 0) {
                effect_index = rand() % 3;
            }
            select_record_entry_and_value(effect_sprite, dungeon_resource_buffer + unicorn_effect_sprite_record_offsets[effect_index], 0);
        }
        entity->flags |= 0x80;
        action->action_timer = 0;
        next_state = action->action_phase + 1;
        action->action_phase = next_state;
        return;

    case 5:
    {
        u16 old_timer = action->action_timer;
        action->action_timer = old_timer + 1;
        if ((s16)old_timer < 30) {
            s32 angle_step = action->unk_B0.halves.low;

            create_orbiting_tinted_sprite(action, position, entity, actor,
                          (s16)(angle_step << 7), 0);
            action->unk_B0.halves.low++;
        }
    }
        node = action->unk_AC.address;
        effect_sprite = node->sprite;
        if (effect_sprite->flags & 0xE000) {
            action->action_timer = 0x10;
            action->action_phase++;
            decrement_monster_entry_count(actor->species, 3);
            update_map_cell_flags_with_item_limit(entity->tile_x, entity->tile_y, 0x300);
            unlink_entity_node((struct EntityLinkNode *)actor);
            node = NODE_HEADER(actor);
            /* Active node dispatch tests the sign bit of this callback word. */
            *(u32 *)&node->update_callback |= 0x80000000;
        }

    case 6:
        if (action->action_phase != 6) {
            return;
        }
        if (create_status_linked_render_effect(position, unicorn_transition_sprite_source[0], unicorn_sprite_vertex_y_offset[0], &staged_spawn_count) == 0) {
            return;
        }
        action->action_timer = 0x10;
        action->action_phase++;
        decrement_monster_entry_count(actor->species, 3);
        update_map_cell_flags_with_item_limit(entity->tile_x, entity->tile_y, 0x300);
        unlink_entity_node((struct EntityLinkNode *)actor);
        node = NODE_HEADER(actor);
        *(u32 *)&node->update_callback |= 0x80000000;
        return;

    case 7:
    {
        ActorRecord *replacement = advance_staged_entity_load(entity, actor);
        actor->target = replacement;
        if (replacement == NULL) {
            return;
        }
        action->action_timer = 0x10;
        action->action_phase++;
        actor->target->facing = actor->facing;
        {
            ActorRecord *replacement_actor = actor->target;
            s32 direction;
            u8 *direction_frames;
            SpriteFrameState *replacement_sprite;

            replacement_sprite = NODE_HEADER(replacement_actor)->sprite;
            direction = ((g_game_work.view.camera_rotation.parts.viewAngle + replacement_actor->facing + 0x100) >> 9) & 7;
            direction_frames = replacement_sprite->frameTable;
            select_indirect_table_entry(replacement_sprite, direction_frames[direction], replacement_sprite->frame_index);
            replacement_sprite->flags &= 0xFFFE;
        }
    }

    case 8:
    {
        u16 timer = action->action_timer - 1;
        action->action_timer = timer;
        if ((s32)(timer << 16) > 0) {
            return;
        }
    }
        {

            actor->target->facing = actor->unk_8A;
            NODE_HEADER(action)->flags |= 0x8000;
            object_flag_block.flags |= OBJECT_REMOVE_PENDING;
            g_dungeon_status.activity_counts.parts.pending_action_count--;
            actor->pending_turn_updates = 0;
        }

        return;
    }
}
