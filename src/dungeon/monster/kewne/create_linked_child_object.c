#include "dungeon/item/owner_attached_color_effect.h"
#include "common.h"
#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"
#include "shared/slus_callbacks.h"
#include "engine/node/allocation.h"
#include "dungeon/monster/kewne.h"
#include "engine/node.h"
#include "dungeon/effect/screen.h"
#include "dungeon/item.h"

/* Creates a sprite attached to Kewne that stays for 48 ticks and then fades, draws its ellipse texture, and keeps
 * Kewne's facing. */
void create_linked_child_object(ActorRecord *parent_state) {
    void *allocation_head_address;
    ObjectNodeHeader **allocation_head;
    GpuRectBuffer ellipse_rect;
    s32 packed_xy;
    s32 packed_size;
    ObjectNodeHeader *child;
    SpriteFrameState *visual;
    OwnerAttachedColorBody *child_state;

    allocation_head_address = NODE_HEADER(parent_state);
    allocation_head = allocation_head_address;
    child = allocate_list_node(NODE_SPRITE | NODE_EVICTABLE, allocation_head);
    if (child != 0) {
        child->update_callback = update_owner_attached_color_effect;
        register_node(child, project_sprite_chain);
        packed_xy = 0x01000340;
        packed_size = 0x200020;
        visual = child->sprite;
        visual->source = kewne_linked_child_sprite_source;
        visual->scale_x = ONE;
        visual->scale_y = ONE / 2;
        child_state = NODE_BODY(child);
        child_state->owner = parent_state;
        child_state->owner_facing = parent_state->creature.facing;
        child_state->ticks_left = 0x30;
        ellipse_rect.words[1] = packed_size;
        ellipse_rect.words[0] = packed_xy;
        draw_textured_ellipse(kewne_linked_ellipse_parameters, &ellipse_rect, ELLIPSE_CLEAR_RECT, ELLIPSE_OPAQUE);
    }
}
