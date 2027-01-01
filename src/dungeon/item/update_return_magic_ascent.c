#include "sdk/line_primitives.h"
#include "shared/gpu_packets.h"
#include "dungeon/item_callbacks_api.h"
#include "dungeon/item/return_magic_sprite_data.h"
#include "shared/runtime_dispatch.h"
#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"
#include "common.h"
#include "shared/transition_slots.h"
#include "shared/tile_object.h"
#include "shared/entity_objects.h"
#include "shared/record_ptrs.h"
#include "shared/game_work.h"
#include "shared/entity.h"
#include "dungeon/player/item.h"
#include "engine/scene.h"
#include "slus.h"
#include "sdk/libc.h"
#include "engine/graphics.h"
#include "dungeon/data.h"
#include "dungeon/spell/thunder_finger.h"

#include "engine/graphics/line_packet.h"
#include "dungeon/effect/screen.h"
#include "dungeon/player/action_handlers_data.h"
#include "sdk/libgpu.h"
#include "town/player/overlay_height_data.h"
#include "shared/monster_ids.h"
#include "dungeon/player.h"

/* Values of ReturnMagicAscentBody.phase. */
enum ReturnAscentPhase {
    /* Start the player's return pose when ascent_clock reaches 33 on the 17th update */
    RETURN_ASCENT_WAIT = 0,
    /* Dim, narrow and rise faster each tick, saving the party and requesting town when the player pose ends */
    RETURN_ASCENT_RISE = 1,
    /* Keep drawing streaks after requesting town without repeating the ascent or transition */
    RETURN_ASCENT_TOWN_REQUESTED = 2,
};

/* Draws the Return Magic streaks as the sprite rises; when the player's pose ends, saves inventory and familiars and
 * goes to town. */
void update_return_magic_ascent(ReturnMagicAscentBody *obj, ObjectPosition *position, SpriteFrameState *sprite) {
    GpuContext *area_state;
    ReturnMagicClipDraw draw_data;
    s16 use_alt_buffer;
    GpuContext **render_state_slot;
    GpuContext *render_state;
    DR_AREA *area;
    u32 *prim_list;
    s32 index_or_phase;

    draw_data.clip.words[0] = RECT_WORD(832, 384);
    draw_data.clip.words[1] = RECT_WORD(64, 64);
    render_state_slot = &g_game_work.draw_buffer;
    render_state = g_game_work.draw_buffer;
    area = render_state->packetCursor;
    render_state->packetCursor = area + 1;
    use_alt_buffer = render_state != upper_draw_context;
    prim_list = &render_state->orderTag[GPU_ORDER_BEFORE_SCENE];
    SetDrawArea(area, &g_game_work.draw_buffer->draw.clip);
    AddPrim(prim_list, area);

    for (index_or_phase = 0; index_or_phase < obj->streak_count; index_or_phase++) {
        s32 y_offset;
        GpuContext *streak_state = *render_state_slot;
        FlatLinePacket *prim;
        prim = streak_state->packetCursor;
        streak_state->packetCursor = prim + 1;
        prim->second_xy.parts.x = (rand() & 0x3F) + 0x340;
        prim->first_xy.parts.x = prim->second_xy.parts.x;
        y_offset = rand() & 0x3F;
        prim->first_xy.parts.y = 384 - y_offset;
        prim->second_xy.parts.y = 447 - y_offset;
        if (use_alt_buffer) {
            prim->first_xy.parts.y -= OVERLAY_BUFFER_HEIGHT;
            prim->second_xy.parts.y -= OVERLAY_BUFFER_HEIGHT;
        }
        prim->color.word = 0;
        SetLineF2(prim);
        AddPrim(prim_list, prim);
    }
    if (obj->streak_count < 0x60) {
        obj->streak_count++;
    }
    area_state = *render_state_slot;
    area = area_state->packetCursor;
    area_state->packetCursor = area + 1;
    SetDrawArea(area, &draw_data.clip.rect);
    AddPrim(prim_list, area);
    draw_data.screen_x = 864;
    draw_data.screen_y = 440;
    draw_transformed_sprite_with_clip_rect(obj->owner, &draw_data.clip, &draw_data.screen_x, CLIP_CLEAR_BACKGROUND,
                                           CLIP_KEEP_PRIORITY);

    obj->ascent_clock++;
    index_or_phase = obj->phase;
    if (index_or_phase == RETURN_ASCENT_WAIT) {
        if (obj->ascent_clock >= 0x21) {
            if (obj->owner->creature.species == MONSTER_PLAYER) {
                begin_deferred_player_item_effect(obj->owner, &view_reference_entity, &reference_tile_object, NULL);
                dungeon_player_actor->actor.action_phase = PLAYER_ITEM_EFFECT_HOLD;
                reference_tile_object.frameTable = return_magic_frames;
                set_sprite_animation_frame(
                    &reference_tile_object,
                    return_magic_frames[VIEW_DIRECTION(dungeon_player_actor->actor.creature.facing)],
                    1,
                    PLAYER_SPRITE_SLOT);
            }
            obj->phase++;
        } else {
            return;
        }
    } else if (index_or_phase == RETURN_ASCENT_RISE) {
        ObjectPosition *node_position;
        sprite->color.c.r -= sprite->color.c.r >> 3;
        sprite->color.c.g -= sprite->color.c.g >> 3;
        sprite->color.c.b -= sprite->color.c.b >> 3;
        sprite->scale_x += (0x400 - sprite->scale_x) >> 2;
        node_position = NODE_HEADER(obj)->position;
        position->z.v += position->velocity_z.v;
        node_position->z.v = position->z.v;
        position->velocity_z.v -= WORLD_UNITS(4);
        if (obj->owner->creature.species == MONSTER_PLAYER &&
            (NODE_HEADER(dungeon_player_actor)->sprite->flags & SPRITE_ANIM_DONE)) {
            s16 entry_index = reserve_transition_slot(SCREEN_FADE_OUT, 32);
            transition_runtime_slot_index = entry_index;
            runtime_transition_slots[entry_index].blend_mode = SCREEN_FADE_ADD;
            snapshot_inventory_and_familiars(dungeon_player_actor);
            snapshot_inventory_familiar_records();
            runtime_dispatch_state.entry_flags = TOWN_ENTRY_FROM_DUNGEON;
            request_scene_state_with_parameters(SCENE_TOWN_ENTRY, 0, 0, 0, TOWN_ENTRY_FROM_DUNGEON);
            obj->phase++;
        }
    }
}
