#include "shared/sprite_frame_state.h"
#include "shared/actor_status_flags.h"
#include "dungeon/effect.h"
#include "shared/actor_property_flags.h"
#include "shared/actor_status_ids.h"
#include "common.h"
#include "dungeon/item/actor_target.h"
#include "shared/tile_object.h"
#include "shared/entity_objects.h"
#include "shared/record_ptrs.h"
#include "shared/slus_callbacks.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "dungeon/level.h"
#include "shared/object_node.h"
#include "dungeon/actor/status.h"
#include "engine/entity.h"
#include "engine/node.h"
#include "dungeon/monster/manoeva.h"
#include "dungeon/actor.h"
#include "engine/util.h"
#include "dungeon/data.h"
#include "dungeon/player.h"
#include "dungeon/level/tile.h"


/* ActorRecord.action_phase of the fade-in after a change of form. */
enum ManoevaFadeInPhase {
    MANOEVA_FADE_IN_BEGIN = 0, /* set the ticks */
    MANOEVA_FADE_IN_FADE = 1, /* fade in */
    MANOEVA_FADE_IN_CREATE_EFFECT = 2, /* after eight ticks draw it normally again and create the effect */
    MANOEVA_FADE_IN_FINISH = 3, /* give control back, or start the defeat without HP */
};

/* Fades Manoeva in over 16 steps, restores normal drawing and returns it to its behavior, then starts a pending
 * defeat or familiar recall. */
void update_actor_fade_in_transition(ActorRecord *actor_state, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor_data) {
    ObjectNodeHeader *node;
    s32 actor_flags;
    s32 entry_index;
    s32 tile_mask;
    u8 brightness;
    u8 fade_delay;
    u8 tile_x;
    u8 tile_y;
    s16 fade_ticks;

    switch (actor_state->action_phase) {
    case MANOEVA_FADE_IN_BEGIN:
        node = NODE_HEADER(actor_state);
        actor_state->action_timer = 0x10;
        register_node(node, draw_linked_sprites_with_zero_depth_adjustment);
        sprite->color.word = 0x08000000;
        sprite->tpage_abr = BLEND_ADD;
        sprite->clut -= CLUT_ROWS(SPRITE_STP_PALETTE_ROWS);
        sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
        actor_data->creature.state_flags |= ACTOR_REFRESH_GROUND;
        actor_state->action_phase++;
                        /* fall through */

    case MANOEVA_FADE_IN_FADE:
        fade_ticks = actor_state->action_timer;
        if (fade_ticks == 0) {
            actor_state->action_phase++;
            break;
        }
        brightness = sprite->color.c.r;
        brightness += (COLOR_NEUTRAL_LEVEL - brightness) / fade_ticks;
        sprite->color.c.r = brightness;
        sprite->color.c.b = brightness;
        sprite->color.c.g = brightness;
        actor_state->action_timer--;
        break;

    case MANOEVA_FADE_IN_CREATE_EFFECT:
        node = NODE_HEADER(actor_state);
        fade_delay = sprite->color.c.cd;
        if (fade_delay >= 2) {
            sprite->color.c.cd = fade_delay - 1;
            break;
        }
        unlink_node(node);
        register_node(node, project_sprite_chain);
        sprite->color.word = COLOR_NEUTRAL;
        sprite->tpage_abr = 0;
        sprite->clut += CLUT_ROWS(SPRITE_STP_PALETTE_ROWS);
        sprite->flags &= (~(SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS));
        create_terrain_scaled_actor_effect(node, &actor_data->creature.facing,
                      &actor_state->action_id, &actor_state->action_state_flags);
        actor_state->action_phase++;
        break;

    case MANOEVA_FADE_IN_FINISH:
        actor_state->action_callback.handler = update_manoeva_behavior;
        actor_flags = actor_data->creature.state_flags;
        actor_data->creature.state_flags = actor_flags & ~ACTOR_NO_STATUS_TINT;
        if (!(actor_data->creature.state_flags & ACTOR_LEAVE_PENDING)) {
            tile_x = sprite->tile_x;
            tile_y = sprite->tile_y;
            tile_mask = TILE_OTHER_SIDE_COUNT_MASK;
            if (actor_flags & ACTOR_PLAYER_SIDE) {
                tile_mask = TILE_PLAYER_SIDE_COUNT_MASK;
            }
            set_tile_flags_or_count_occupant(tile_x, tile_y, tile_mask);
        }
        g_dungeon_status.activity_counts.parts.pending_action_count--;
        if (actor_data->creature.hp == 0) {
            g_dungeon_status.pending_display_owner = NODE_HEADER(actor_data);
            begin_actor_defeat_with_frames(actor_state, position, sprite, manoeva_defeat_direction_frames);
            break;
        }
        if ((actor_data->creature.property_flags & ACTOR_PARTY_MEMBER) &&
            (actor_data->creature.state_flags & ACTOR_UNAVAILABLE)) {
            entry_index = find_player_familiar_slot(actor_data);
            if (entry_index < 0) {
                break;
            }
            try_begin_familiar_removal(dungeon_player_actor, &view_reference_entity,
                    &reference_tile_object,
                    dungeon_player_actor->familiar_items[entry_index]);
            actor_data->creature.state_flags &= ~ACTOR_UNAVAILABLE;
            break;
        }
        if (get_entity_effect_value(&actor_data->creature, STATUS_FROG) != 0) {
            set_or_clear_actor_status_slot(actor_data, STATUS_FROG, take_status_slot_value(actor_data, STATUS_FROG));
        }
        break;
    }
}
