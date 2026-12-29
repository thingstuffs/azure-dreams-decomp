#ifndef ENGINE_MENU_ANIMATED_SELECTION_BODY_H
#define ENGINE_MENU_ANIMATED_SELECTION_BODY_H

#include "common.h"
#include "shared/menu_display.h"
#include "shared/object_node.h"

struct ActorRecord;

/* The display chain of a menu entry. allocate_menu_entry_object stores the head of the chain in the sprite slot of the node
 * and registers the drawer that walks it, so the slot holds no frame state here. */
static inline MenuDisplayNode *menu_entry_display_head(ObjectNodeHeader *entry)
{
    return (MenuDisplayNode *)entry->sprite;
}

/* The destructor releases three entries. The constructor lists the actors at
 * +0x10 and fills the node slots according to the selected three-byte row. */
typedef struct AnimatedSelectionMenuBody {
    void (*animate)(struct AnimatedSelectionMenuBody *);
    struct ObjectNodeHeader *entries[3]; /* status panels: the sprite slot of each node holds the head of its display chain */
    struct ActorRecord *actors[3];
    u8 pad_1C[4];
    s32 spacing;
    s32 count;
    s32 transition_frames;
    s32 transition_tick;
    s32 selected_index;
    s32 previous_index;
    s32 repeat_ticks;
} AnimatedSelectionMenuBody;

s32 compare_selection_menu_entry_order(void *left, void *right);

#endif
