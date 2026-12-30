#include "common.h"
#include "engine/node.h"
#include "dungeon/effect.h"
#include "dungeon/actor.h"
#include "shared/object_flags.h"
#include "shared/dungeon_status.h"
#include "shared/object_node.h"
#include "dungeon/player/object.h"

#include "dungeon/level/unlink_entity_node_api.h"
#include "dungeon/level/update_map_cell_flags_with_item_limit_api.h"
#include "shared/actor_status_flags.h"
#include "dungeon/level/map_cell_flags.h"

/* ActorRecord.action_phase of the fade-out. */
enum ActorFadeOutPhase {
    ACTOR_FADE_OUT_BEGIN = 0, /* draw it semi-transparent */
    ACTOR_FADE_OUT_FADE = 1, /* draw it black for eight ticks, then remove */
};

/* Fades the actor to black, frees its place on the tile and marks it for removal. */
void fade_out_and_remove_actor(ActorRecord *actor_data, s32 unused, SpriteFrameState *visual,
                               ActorRecord *current_actor) {
    s32 actor_status;
    s32 actor_flags;
    s32 tile_mask;
    u8 brightness;
    u8 tile_x;
    u8 tile_y;
    ObjectNodeHeader *draw_node;

    switch (actor_data->action_phase) {
    case ACTOR_FADE_OUT_BEGIN:
        draw_node = NODE_HEADER(actor_data);
        unlink_node(draw_node);
        visual->clut -= CLUT_ROWS(SPRITE_STP_PALETTE_ROWS);
        visual->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
        register_node(draw_node, draw_linked_sprites_with_zero_depth_adjustment);
        visual->color.c.cd = 0;
        actor_data->action_phase++;
        return;
    case ACTOR_FADE_OUT_FADE:
        break;
    default:
        return;
    }
    if (visual->color.c.cd < 8) {
        brightness = visual->color.c.b;
        visual->color.c.cd++;
        brightness += -brightness / visual->color.c.cd;
        visual->color.c.r = visual->color.c.g = visual->color.c.b = brightness;
        return;
    }

    if (g_dungeon_status.pending_display_owner == NODE_HEADER(current_actor)) {
        g_dungeon_status.pending_display_owner = DISPLAY_OWNER_DONE(g_dungeon_status.pending_display_owner);
    }
    detach_record_and_update_slot_state(current_actor);
    actor_status = current_actor->creature.state_flags;
    tile_x = visual->tile_x;
    tile_y = visual->tile_y;
    tile_mask = TILE_OTHER_SIDE_COUNT_MASK;
    if (actor_status & ACTOR_PLAYER_SIDE) {
        tile_mask = TILE_PLAYER_SIDE_COUNT_MASK;
    }
    update_map_cell_flags_with_item_limit(tile_x, tile_y, tile_mask);
    actor_flags = current_actor->creature.property_flags;
    if (actor_flags & ACTOR_LEAVE_AFTER_FADE) {
        current_actor->creature.property_flags = actor_flags & ~ACTOR_LEAVE_AFTER_FADE;
        current_actor->creature.state_flags |= ACTOR_LEAVE_PENDING;
    }
    unlink_entity_node(current_actor);
    NODE_MARK_REMOVE(current_actor);
}
