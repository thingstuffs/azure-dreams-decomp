/* Open the fusion preview or explain why fusion is unavailable. Release the panels when the menu closes. */
/* Open the fusion preview or explain why fusion is unavailable. Release the panels when the menu closes. */
#include "engine/cd.h"
#include "engine/node/allocation.h"
#include "dungeon/actor/state.h"
#include "dungeon/menu_cache_fusion.h"
#include "dungeon/system/menu_and_floor_cd_reads.h"
#include "engine/text.h"
#include "dungeon/menu_cache_actor_choice.h"
#include "dungeon/menu_cache_close.h"
#include "dungeon/menu_cache_selection.h"
#include "dungeon/menu/state.h"
#include "slus.h"

/* Release the selection, panel and result, then queue the menu message. */
void release_fusion_children(CachedFusionMenu *menu) {
    release_actor_choice(menu->actor_choice);
    release_menu_entry_object(menu->confirmation_panel);
    set_object_and_global_removal_flag(menu->indicator_node);
    set_menu_display_flag_unless_switched_off();
    enqueue_script_message_command();
}

/* Prepare the preview and open its confirmation panel when both familiars can fuse. */
ObjectNodeHeader *create_cached_fusion_menu(ObjectNodeHeader *owner, s32 index) {
    ObjectNodeHeader *node = alloc_list_node(0, &owner->next);
    CachedFusionMenu *menu;
    ActorRecord *preview;
    u16 node_flags;
    s32 pending;

    do {
        if (node == NULL) {
            break;
        }
        menu = NODE_BODY(node);
        clear_win_sw0_resident_bit();
        menu->owner = owner;
        clear_dungeon_menu_flag();
        if (get_menu_actor_mask() == MENU_ACTOR_MASK_BOTH) {
            menu->actor_choice = create_fusion_actor_selector(node, index, -24);
            if (menu->actor_choice != NULL) {
                submit_control_command_six();
                drain_cd_command_queue();
                preview = (ActorRecord *)&menu->actor_preview;
                if (merge_creature_abilities_and_state(primary_actor_record->tail.player.familiars[COLLAR_SLOT_RED],
                                                       primary_actor_record->tail.player.familiars[COLLAR_SLOT_BLUE],
                                                       preview) == NULL) {
                    node->update_callback = check_fusion_close_signal;
                    show_fusion_invalid_pair();
                    break;
                }
                menu->confirmation_panel = create_menu_entry_object(preview,
                                                                    CACHED_STATUS_PREVIEW_SLOT, 82, -116, 512);
                if (menu->confirmation_panel != NULL) {
                    node->update_callback = poll_fusion_confirmation;
                    menu->indicator_node = create_fusion_indicator();
                    if (menu->indicator_node != NULL) {
                        show_fusion_confirmation();
                        break;
                    }
                }
            }
        } else {
            node->update_callback = check_fusion_close_signal;
            show_fusion_need_two();
            break;
        }
        release_fusion_children(menu);
        node_flags = node->flags;
        pending = object_flag_block.flags;
        node->flags = node_flags | NODE_REMOVE;
        object_flag_block.flags = pending | OBJECT_REMOVE_PENDING;
        return NULL;
    } while (0);
    return node;
}

/* When the owner's selection menu is ready, mark this menu for removal. */
ObjectNodeHeader *ensure_fusion_close(CachedFusionMenu *menu) {
    ObjectNodeHeader *selection = ensure_selection_menu_and_register_draw(menu->owner);

    if (selection != NULL) {
        NODE_MARK_REMOVE(menu);
    }
    return selection;
}

void start_fusion_close(CachedFusionMenu *menu) {
    release_fusion_children(menu);
    if (ensure_fusion_close(menu) == NULL) {
        NODE_HEADER(menu)->update_callback = (void (*)())ensure_fusion_close;
    }
}

/* Close the confirmed fusion menu: release its children and destroy the selection menu that owns it. */
void finish_fusion_cleanup(CachedFusionMenu *menu) {
    ObjectNodeHeader *owner;
    s32 flags;

    release_fusion_children(menu);
    NODE_HEADER(menu)->flags |= NODE_REMOVE;
    flags = object_flag_block.flags;
    owner = menu->owner;
    object_flag_block.flags = flags | OBJECT_REMOVE_PENDING;
    remove_selection_menu_and_owner(owner);
}

void schedule_fusion_close(ObjectNodeHeader *node) {
    if (node != NULL) {
        node->update_callback = start_fusion_close;
    }
}

void schedule_fusion_cleanup(ObjectNodeHeader *node) {
    if (node != NULL) {
        node->update_callback = finish_fusion_cleanup;
    }
}
