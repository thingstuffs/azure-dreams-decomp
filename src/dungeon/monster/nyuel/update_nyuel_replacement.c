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
#include "dungeon/level/unlink_entity_node_api.h"
#include "dungeon/level/update_map_cell_flags_with_item_limit_api.h"
#include "dungeon/actor/state_ids.h"
#include "dungeon/effect/camera_follow.h"
#include "dungeon/level/map_cell_flags.h"
#include "engine/cd_commands.h"
#include "dungeon/monster/nyuel.h"
#include "shared/disc_layout.h"

/* Turn Nyuel toward the camera, tint the view, play the overlay and unlink Nyuel. The replacement inherits the
 * facing after the turn. */
void update_nyuel_replacement(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                              ActorRecord *actor) {
    s16 direction;
    u16 previous_ticks;
    u8 cue_seek_done;
    CVECTOR *target_color;
    GameWork *game_work = &g_game_work;
    SpriteFrameState *new_sprite;
    u8 *direction_frames;
    ObjectNodeHeader *node;
    SpriteFrameState *effect_sprite;
    ActorRecord *new_actor;

    switch (body->action_phase) {
    case ACTOR_REPLACE_DELAY:
        body->action_phase++;
        return;
    case ACTOR_REPLACE_LOAD_IMAGES:
        run_cd_image_commands(&nyuel_image_commands, nyuel_image_load_done, IMAGE_QUEUE_READ);
        body->tail.scratch.nyuel.unk_A8 = 0;
        body->action_phase++;
        actor->creature.action_param = actor->creature.facing;
    /* fallthrough */
    case ACTOR_REPLACE_TURN_AND_WAIT:
        direction = VIEW_DIRECTION(actor->creature.facing);
        if (nyuel_image_load_done[0] == 0 || direction != VIEW_DIRECTION_FRONT) {
            if (direction == VIEW_DIRECTION_FRONT) {
                return;
            }
            actor->creature.facing += ANGLE_STEP;
            return;
        }

        run_cd_image_commands(&nyuel_image_commands, nyuel_image_load_done, IMAGE_EXECUTE_STREAM);
        sound_set_cd_cue_parameters(CD_CUE_FULL_LEVEL, cd_cue_base, TOWER_SOUND_REPLACE_FROM, TOWER_SOUND_REPLACE_TO);
        Control_CD(CdlSeekL, (void *)get_stream_cue_seek_sector(), NULL);
        nyuel_cue_seek_done[0] = 0;
        Control_CD(CD_QUEUE_CALLBACK, set_byte_one, &nyuel_cue_seek_done);
        start_camera_tracking_if_near(NODE_HEADER(actor), position, CAMERA_FOLLOW_FRAMES, CAMERA_FOLLOW_DEPTH);
        body->action_timer = 16;
        body->action_phase++;
    /* fallthrough */
    case ACTOR_REPLACE_TINT_VIEW:
        previous_ticks = body->action_timer;
        if (--body->action_timer <= 0) {
            cue_seek_done = nyuel_cue_seek_done[0];
            body->action_timer = previous_ticks;
            if (cue_seek_done == 0) {
                return;
            }
            body->action_phase++;
            play_sound_if_enabled(AUDIO_PLAY_CD_CUE);
            return;
        }
        target_color = actor_effect_color_targets[get_actor_element_index(actor)];
        game_work->view.tint.parts.r +=
            (target_color->r - game_work->view.tint.parts.r) / body->action_timer;
        game_work->view.tint.parts.g +=
            (target_color->g - game_work->view.tint.parts.g) / body->action_timer;
        game_work->view.tint.parts.b +=
            (target_color->b - game_work->view.tint.parts.b) / body->action_timer;
        return;
    case ACTOR_REPLACE_CREATE_OVERLAY: {
        s16 effect_index;

        node = alloc_flagged_object_node(NODE_WITH_SPRITE);
        if (node == NULL) {
            return;
        }
        node->update_callback = &play_replacement_effect_and_restore_tint;
        register_node(node, project_sprite_chain);
        body->action_data.nodes[0] = node;
        node->position->x.v = position->x.v;
        node->position->y.v = position->y.v;
        node->position->z.v = position->z.v;
        effect_sprite = node->sprite;
        effect_sprite->scale_x = effect_sprite->scale_y = ONE;
        effect_sprite->color.word = COLOR_NEUTRAL;
        effect_index = get_actor_element_index(actor) - 1;
        if (effect_index < 0) {
            effect_index = rand() % REPLACEMENT_EFFECT_COUNT;
        }
        select_record_entry_and_value(
            effect_sprite, &dungeon_resource_buffer.image_pack[(&nyuel_cd_effect_resource_offsets)[effect_index]], 0);
        sprite->flags |= SPRITE_HIDDEN;
        body->action_timer = 0;
        body->action_phase++;
        create_cylindrical_effect(body, position, sprite);
        return;
    }
    case ACTOR_REPLACE_PLAY_OVERLAY:
        node = body->action_data.nodes[0];
        effect_sprite = node->sprite;
        if (effect_sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) {
            body->action_phase++;
        }
    /* fallthrough */
    case ACTOR_REPLACE_REMOVE_OLD:
        if (body->action_phase != ACTOR_REPLACE_REMOVE_OLD) {
            return;
        }
        if (create_status_linked_render_effect(position, nyuel_transition_sprite_source[0],
                                               nyuel_transition_vertex_y_offset[0],
                                               &monster_replacement_complete) == NULL) {
            return;
        }
        body->action_timer = 16;
        body->action_phase++;
        decrement_monster_entry_count(actor->creature.species, MONSTER_SLOT_FAMILIAR);
        update_map_cell_flags_with_item_limit(sprite->tile_x, sprite->tile_y, TILE_PLAYER_SIDE_COUNT_MASK);
        unlink_entity_node(actor);
        node = NODE_HEADER(actor);
        /* Active node dispatch tests the sign bit of this callback word. */
        *(u32 *)&node->update_callback |= NODE_CALLBACK_RUNS;
        return;
    case ACTOR_REPLACE_LOAD_NEW:
        actor->creature.target = load_and_replace_actor(sprite, actor);
        if (actor->creature.target == NULL) {
            return;
        }
        body->action_timer = 16;
        body->action_phase++;
        actor->creature.target->creature.facing = actor->creature.facing;
        new_actor = actor->creature.target;
        new_sprite = NODE_HEADER(new_actor)->sprite;
        direction = VIEW_DIRECTION(new_actor->creature.facing);
        direction_frames = new_sprite->frameTable;
        set_sprite_group_frame(new_sprite, direction_frames[direction], new_sprite->frame_index);
        new_sprite->flags &= ~SPRITE_FLIP_X;
    /* fallthrough */
    case ACTOR_REPLACE_FINISH:
        if (--body->action_timer > 0) {
            return;
        }
        actor->creature.target->creature.facing = actor->creature.action_param;
        NODE_MARK_REMOVE(body);
        g_dungeon_status.activity_counts.parts.pending_action_count--;
        actor->creature.pending_turn_updates = 0;
        return;
    }
}
