#ifndef FRONTEND_LIBCARD_COMMAND_PANEL_H
#define FRONTEND_LIBCARD_COMMAND_PANEL_H
#include "shared/sprite_part_command.h"
#include "shared/object_node.h"
#include "slus/display_commands.h"
#include "frontend/libcard/paired_choice.h"

/* The constructor binds all eighteen slots. The three visible rows
 * use the first three entries in each four-slot column. */
enum {
    CARD_COMMAND_HEADING = 0,
    CARD_COMMAND_MARKER = 1,
    CARD_COMMAND_LEFT = 2,
    CARD_COMMAND_RIGHT = 6,
    CARD_COMMAND_HIGHLIGHT = 10,
    CARD_COMMAND_LABELS = 14,
    CARD_COMMAND_ENTRIES = 18
};

/* The boot command panel and its cursor use the same number of visible rows. */
#define CARD_COMMAND_ROWS 3 /* Lay out and navigate the load, copy and delete commands */

typedef struct CardCommandPanelBody {
    struct ObjectNodeHeader *owner;
    OutlinedGradientCommands highlight_packets;
    u8 pad_64[0x18];
    u8 row_offsets[CARD_COMMAND_ROWS];
    u8 pad_7F;
    s32 transition_frames;
    s32 transition_tick;
    s32 selected_entry;
    s32 previous_selection;
    SpritePartTexture label_text[CARD_COMMAND_ROWS][6];
    MenuDisplayBlock display_block;
    DisplayPositionWords display_vector;
    DisplayPositionWords node_vector;
    CardChoiceDisplayNode display;
    CardChoiceDisplayNode *entries[CARD_COMMAND_ENTRIES];
    CardChoiceDisplayNode nodes[CARD_COMMAND_ENTRIES];
    MenuDisplayBlock blocks[CARD_COMMAND_ENTRIES];
} CardCommandPanelBody;

typedef struct CardCommandPanelNode {
    ObjectNodeHeader header;
    CardCommandPanelBody body;
} CardCommandPanelNode;
extern CardCommandPanelNode card_command_panel_object;

/* The routines that release the slot details, a slot window and the heading. */
void card_boot_destroy_slot_details(struct ObjectNodeHeader *);
void card_boot_destroy_slot_window(struct ObjectNodeHeader *);
void card_boot_destroy_save_heading(struct ObjectNodeHeader *);

#endif
