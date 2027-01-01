#include "shared/dungeon_actor_callbacks.h"
#include "shared/entity.h"
#include "shared/object_node.h"
#include "common.h"
#include "shared/game_work.h"
#include "dungeon/player.h"
#include "dungeon/player/item.h"
#include "dungeon/actor/effect.h"
#include "engine/graphics.h"
#include "dungeon/system.h"

#include "dungeon/data.h"
#include "dungeon/player/familiar_frames.h"
#include "dungeon/player/action_handlers_data.h"
#include "shared/item_ids.h"
#include "dungeon/level/movement_limits.h"
#include "dungeon/level/terrain_surface_height_api.h"
#include "shared/audio_commands.h"

/* Start the pickup by moving the collected item's sprite from ground level at tile center to the player and playing
 * the pickup sound. */
void begin_player_pickup_animation(PlayerRecord *player, ObjectPosition *target_position, SpriteFrameState *sprite,
                                   ActorRecord *actor) {
    ObjectNodeHeader *effect;
    ObjectPosition *transform;
    HeldItemAttachment *effect_state;
    s32 sound_id;

    player->actor.action_id = PLAYER_STATE_PICKUP;
    player->actor.action_phase = 0;
    player->actor.action_callback.handler = NULL;

    player->actor.action_work.player.input_flags &= ~PLAYER_PICKUP_DUE;

    sprite->frameTable = &player_carry_frames[0];

    set_sprite_animation_frame(sprite, player_carry_frames[VIEW_DIRECTION(actor->creature.facing)], 0,
                               PLAYER_SPRITE_SLOT);

    effect = create_item_render_object(&NODE_HEADER(&player->actor)->next, player->action_item, 0, 0, 0);
    /* This field temporarily stores the pickup sprite's node header. */
    player->carried_or_pushed_object = (ActorRecord *)effect;
    if (effect != NULL) {
        effect->update_callback = update_held_item_attachment;
        transform = effect->position;
        transform->x.w.i = tile_center(sprite->tile_x);
        transform->y.w.i = tile_center(sprite->tile_y);
        effect_state = NODE_BODY(effect);
        transform->z.w.i = actor->creature.ground_height;
        effect_state->attachment_mode = HELD_REMOVE_IF_MISSING_UNLESS_PULSING;
        effect_state->lifetime = 30;
        effect_state->source_sprite = sprite;
        effect_state->target_position = target_position;
        effect_state->item = &effect_state->item_copy;

        sound_id = AUDIO_PICKUP_OR_PERFECT_ROUND;
        if (player->action_item->kind == ITEM_KIND_COIN) {
            sound_id = AUDIO_COINS;
        }
        play_sound_if_enabled(sound_id);

        effect_state->pulse = actor->creature.action_flags == 1;
        player->actor.creature.action_flags = 0;
        return;
    }
    player->actor.action_callback.player_handler = handle_player_input;
}
