#include "dungeon/actor.h"
#include "dungeon/monster/kid.h"
#include "shared/audio_commands.h"
#include "shared/sound_state.h"
#include "dungeon/globals.h"
#include "shared/dungeon_image_buffer.h"
#include "sdk/libc.h"
#include "dungeon/system.h"
#include "engine/texture.h"

struct ObjectPosition;
#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"
#include "common.h"
#include "engine/node/registration.h"
#include "shared/slus_cd_callback.h"
#include "shared/dungeon_effect_status.h"
#include "shared/slus_callbacks.h"
#include "shared/game_work.h"
#include "shared/object_flags.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "slus.h"
#include "engine/graphics.h"
#include "dungeon/effect.h"
#include "dungeon/actor/effect.h"
#include "dungeon/item.h"
#include "dungeon/data.h"

struct S_8003E2D8;
typedef struct S_8003E2D8 S_8003E2D8;
extern s16 D_80174F48[];
#include "dungeon/level/unlink_entity_node_api.h"
#include "dungeon/level/update_map_cell_flags_with_item_limit_api.h"
#include "dungeon/actor/state_ids.h"
#include "dungeon/effect/camera_follow.h"
#include "dungeon/level/map_cell_flags.h"
#include "engine/cd_commands.h"

void create_cylindrical_effect(); /* Unprototyped: retail passes an unused sprite; dropping it changes bytes. */
s32 lookup_masked_byte_table(ActorRecord *actor);

/* Replaces Nyuel by the staged monster: turns it, tints the view, plays the overlay, removes the old actor and loads
 * the new one with the old facing. */
void update_nyuel_replacement(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
    ActorRecord *actor) {
    s16 direction;
    u16 previous_ticks;
    u8 status;
    ActorEffectColor *target_color;
    GameWork *scene_color = &g_game_work;
    SpriteFrameState *model_sprite;
    u8 *direction_frames;
    ObjectNodeHeader *node;
    SpriteFrameState *effect_sprite;
    ActorRecord *model;

    switch (body->action_phase) {
    case ACTOR_REPLACE_DELAY:
        body->action_phase++;
        return;
    case ACTOR_REPLACE_LOAD_IMAGES:
        run_cd_image_commands(&nyuel_image_commands, nyuel_image_load_done, 0);
        body->tail.scratch.common.unk_A8 = 0;
        body->action_phase++;
        actor->action_param = actor->facing;
    /* fallthrough */
    case ACTOR_REPLACE_TURN_AND_WAIT:
        direction = VIEW_DIRECTION(actor->facing);
        if (nyuel_image_load_done[0] == 0 || direction != 2) {
            if (direction == 2) {
                return;
            }
            actor->facing += ANGLE_STEP;
            return;
        }

        run_cd_image_commands(&nyuel_image_commands, nyuel_image_load_done, 1);
        sound_set_cd_cue_parameters(0, cd_cue_base, 0x04000AD4, 0x05000CC4);
        Control_CD(CdlSeekL, read_stream_cue_start_offset(), NULL);
        nyuel_effect_load_done[0] = 0;
        Control_CD(CD_QUEUE_CALLBACK, (s32)set_byte_one, &nyuel_effect_load_done);
        select_nearby_target_and_initialize_slot(NODE_HEADER(actor), position, CAMERA_FOLLOW_FRAMES, CAMERA_FOLLOW_DEPTH);
        body->action_timer = 0x10;
        body->action_phase++;
    /* fallthrough */
    case ACTOR_REPLACE_TINT_VIEW:
        previous_ticks = body->action_timer;
        if (--body->action_timer <= 0) {
            status = nyuel_effect_load_done[0];
            body->action_timer = previous_ticks;
            if (status == 0) {
                return;
            }
            body->action_phase++;
            play_sound_if_enabled(AUDIO_PLAY_CD_CUE);
            return;
        }
        target_color = actor_effect_color_targets[lookup_masked_byte_table(actor)];
        scene_color->view.tint.parts.tint_r +=
            (target_color->r - scene_color->view.tint.parts.tint_r) / body->action_timer;
        scene_color->view.tint.parts.tint_g +=
            (target_color->g - scene_color->view.tint.parts.tint_g) / body->action_timer;
        scene_color->view.tint.parts.tint_b +=
            (target_color->b - scene_color->view.tint.parts.tint_b) / body->action_timer;
        return;
    case ACTOR_REPLACE_CREATE_OVERLAY:
    {
        s16 effect_index;

        node = allocate_flagged_object_node(0x12);
        if (node == NULL) {
            return;
        }
        node->update_callback = &func_8017487C;
        register_node(node, project_sprite_chain);
        body->action_data.child_nodes[0] = node;
        node->position->x.v = position->x.v;
        node->position->y.v = position->y.v;
        node->position->z.v = position->z.v;
        effect_sprite = node->sprite;
        effect_sprite->scale_x = effect_sprite->scale_y = ONE;
        effect_sprite->color.word = COLOR_NEUTRAL;
        effect_index = lookup_masked_byte_table(actor) - 1;
        if (effect_index < 0) {
            effect_index = rand() % 3;
        }
        select_record_entry_and_value(effect_sprite, &dungeon_resource_buffer[(&nyuel_cd_effect_resource_offsets)[effect_index]], 0);
        sprite->flags |= SPRITE_HIDDEN;
        body->action_timer = 0;
        body->action_phase++;
        create_cylindrical_effect(body, position, sprite);
        return;
    }
    case ACTOR_REPLACE_PLAY_OVERLAY:
        node = body->action_data.child_nodes[0];
        effect_sprite = node->sprite;
        if (effect_sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) {
            body->action_phase++;
        }
    /* fallthrough */
    case ACTOR_REPLACE_REMOVE_OLD:
        if (body->action_phase != ACTOR_REPLACE_REMOVE_OLD) {
            return;
        }
        if (create_status_linked_render_effect(position, nyuel_transition_sprite_source[0], D_80174F48[0],
            &staged_spawn_count) == 0) {
            return;
        }
        body->action_timer = 0x10;
        body->action_phase++;
        decrement_monster_entry_count(actor->species, 3);
        update_map_cell_flags_with_item_limit(sprite->tile_x, sprite->tile_y, TILE_PLAYER_SIDE_COUNT_MASK);
        unlink_entity_node(actor);
        node = NODE_HEADER(actor);
        /* Active node dispatch tests the sign bit of this callback word. */
        *(u32 *)&node->update_callback |= 0x80000000;
        return;
    case ACTOR_REPLACE_LOAD_NEW:
        actor->target = advance_staged_entity_load(sprite, actor);
        if (actor->target == NULL) {
            return;
        }
        body->action_timer = 0x10;
        body->action_phase++;
        actor->target->facing = actor->facing;
        model = actor->target;
        model_sprite = NODE_HEADER(model)->sprite;
        direction = VIEW_DIRECTION(model->facing);
        direction_frames = model_sprite->frameTable;
        select_indirect_table_entry(model_sprite, direction_frames[direction], model_sprite->frame_index);
        model_sprite->flags &= ~SPRITE_FLIP_X;
    /* fallthrough */
    case ACTOR_REPLACE_FINISH:
        if (--body->action_timer > 0) {
            return;
        }
        actor->target->facing = actor->action_param;
        NODE_MARK_REMOVE(body);
        g_dungeon_status.activity_counts.parts.pending_action_count--;
        actor->pending_turn_updates = 0;
        return;
    }
}
