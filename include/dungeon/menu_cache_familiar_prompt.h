#ifndef DUNGEON_MENU_CACHE_FAMILIAR_PROMPT_H
#define DUNGEON_MENU_CACHE_FAMILIAR_PROMPT_H

#include "dungeon/menu_cache_close.h"
#include "dungeon/menu_cache_selection.h"
#include "sdk/libgpu_types.h"
#include "shared/sprite_frame_state.h"
#include "shared/sprite_part_command.h"

struct CachedFamiliarPromptPackets;

/* CachedFamiliarPrompt.resources holds the allocations for the parts and packet buffer. */
enum FamiliarPromptResources {
    PROMPT_RESOURCE_SLOTS = 9, /* Pointers in the prompt's list of resources */
};

/* The prompt creator allocates the 27 part pointers and their backing resources. */
typedef struct CachedFamiliarPrompt {
    s32 opening_step;
    s32 repeat_delay;
    s32 selected_actor_index;
    s32 actor_count;
    s32 current_page;
    s32 last_page;
    s32 input_enabled;
    s32 assignment_slot;
    s32 available_slot_mask;
    u8 pad_24[0xc];
    ActorRecord *actors[20];
    ActorRecord *selected_actor;
    ObjectNodeHeader *owner;
    struct CachedFamiliarPromptPackets *packets;
    MenuDisplayBlock display;
    ItemMenuDisplayPosition position;
    ItemMenuDisplayPosition part_common;
    ItemMenuDisplayLinks links;
    ItemMenuPart **parts;
    void *resources[PROMPT_RESOURCE_SLOTS];
    void (*previous_update)();
} CachedFamiliarPrompt;

/* CachedFamiliarPrompt.available_slot_mask records which collar slots can be selected. */
enum PromptAvailableSlots {
    PROMPT_R2_AVAILABLE = 1, /* Allow selection of the first collar with R2 */
    PROMPT_L2_AVAILABLE = 2, /* Allow selection of the second collar with L2 */
    PROMPT_BOTH_AVAILABLE = 3, /* Choose between both collars using occupancy and the requested slot */
};

/* CachedFamiliarPrompt.parts holds the opening graphics, familiar rows and collar controls. */
enum FamiliarPromptPart {
    PROMPT_OPENING_PART = 0, /* Draw the current opening icon as the familiar list expands */
    PROMPT_PANEL = 1, /* Draw the list panel at the height set by the opening animation */
    PROMPT_CURSOR_PART = 2, /* Point to the selected familiar with the fixed cursor */
    PROMPT_ROW_CURSOR = 3, /* The wide cursor follows the selected row */
    PROMPT_ICONS = 4, /* The five familiar species icons start here */
    PROMPT_NAMES = 9, /* First of the five names */
    PROMPT_FAINTED_BASE = 14, /* First marker of a familiar without HP */
    PROMPT_PREVIOUS_PAGE = 19, /* Arrow to the page before */
    PROMPT_NEXT_PAGE = 20, /* Show the right arrow when another page follows */
    PROMPT_R2_BUTTON = 21, /* Show the R2 button when the first collar slot is available */
    PROMPT_L2_BUTTON = 22, /* Show the L2 button when the second collar slot is available */
    PROMPT_R2_MARKER = 23, /* Mark the R2 familiar's row or show the empty slot by its button */
    PROMPT_L2_MARKER = 24, /* Mark the L2 familiar's row or show the empty slot by its button */
    PROMPT_LEAF = 25, /* The leaf decoration */
    PROMPT_BACKDROP = 26, /* Draw the outlined backdrop beside the leaf */
    PROMPT_PART_COUNT = 27, /* The pool and vector list use this size, which also terminates both draw orders */
};

typedef struct CachedFamiliarPromptFlow {
    CachedMenuOwnerLink owner_link;
    ObjectNodeHeader *actor_status;
    ObjectNodeHeader *prompt;
} CachedFamiliarPromptFlow;

ItemMenuPart *link_open_familiar_prompt_parts(ItemMenuPart **parts);
ItemMenuPart *link_familiar_prompt_parts(ItemMenuPart **parts);
void release_familiar_prompt_labels(ItemMenuPart **parts);
void release_familiar_prompt(ObjectNodeHeader *node);
ActorRecord *get_familiar_prompt_selected_actor(ObjectNodeHeader *node);
void enable_familiar_prompt_input(ObjectNodeHeader *node);
void disable_familiar_prompt_input(ObjectNodeHeader *node);
ObjectNodeHeader *create_cached_familiar_prompt_flow(ObjectNodeHeader *owner, s32 index);
void release_familiar_prompt_flow_children(CachedFamiliarPromptFlow *flow);
void *ensure_familiar_prompt_close(CachedMenuOwnerLink *link);
void start_familiar_prompt_close(CachedFamiliarPromptFlow *flow);
void schedule_familiar_prompt_close(ObjectNodeHeader *node);
ObjectNodeHeader *release_familiar_prompt_owner(ObjectNodeHeader *header);
void finish_familiar_prompt_close(CachedFamiliarPromptFlow *flow);
void schedule_familiar_prompt_cleanup(ObjectNodeHeader *node);
ObjectNodeHeader *get_familiar_prompt_actor_status(ObjectNodeHeader *node);
void enable_familiar_prompt_flow_input(ObjectNodeHeader *node);
void disable_familiar_prompt_flow_input(ObjectNodeHeader *node);

s32 find_familiar_prompt_actor(ActorRecord **actors, ActorRecord *actor, s32 count);
s32 prepare_familiar_prompt(CachedFamiliarPrompt *prompt, s32 count);
void initialize_familiar_prompt_request(CachedFamiliarPrompt *prompt, ObjectNodeHeader *owner, ActorRecord *actor);
void populate_familiar_prompt_parts(CachedFamiliarPrompt *prompt, ItemMenuPart **parts);
void configure_familiar_prompt_links(CachedFamiliarPrompt *prompt, ItemMenuDisplayLinks *links,
                                          MenuDisplayBlock *block, ItemMenuDisplayPosition *vector,
                                          MenuPartCoordinate x, MenuPartCoordinate y);
void setup_familiar_prompt(CachedFamiliarPrompt *prompt, ObjectNodeHeader *owner, ActorRecord *actor, s32 x, s32 y);

typedef struct CachedFamiliarCursorShape {
    u8 flags;
    u8 command;
    s8 x;
    s8 y;
    u8 red;
    u8 green;
    u8 blue;
    u8 color_code;
    u8 unused[2];
    u8 width;
    u8 height;
} CachedFamiliarCursorShape;

void initialize_familiar_cursor_shape(CachedFamiliarCursorShape *shape);
void set_familiar_previous_page_indicator(ItemMenuPart **parts, s32 show);
void set_familiar_next_page_indicator(ItemMenuPart **parts, s32 show);
void position_familiar_prompt_cursors(ItemMenuPart **parts, s32 index);
void build_familiar_backdrop(OutlinedGradientCommands *backdrop);
void update_familiar_prompt_page(ItemMenuPart **parts, CachedFamiliarPrompt *prompt);
extern u8 cached_familiar_fainted_text[];
extern SpritePartTexture cached_familiar_slot_one_button[];
extern SpritePartTexture cached_familiar_slot_two_button[];
SpritePartCommand *get_assigned_familiar_marker(s32 slot);

void populate_familiar_page_labels(ItemMenuPart **parts, CachedFamiliarPrompt *prompt);
void refresh_familiar_slot_markers(ItemMenuPart **parts, CachedFamiliarPrompt *prompt);
void update_familiar_prompt_description(CachedFamiliarPrompt *prompt);
void run_familiar_prompt_input(CachedFamiliarPrompt *prompt);
void advance_familiar_prompt_opening(CachedFamiliarPrompt *prompt);
void poll_familiar_prompt_input(CachedFamiliarPrompt *prompt);
void set_item_panel_height(void *packet, s32 height);
extern char cached_familiar_empty_description[];

void shade_familiar_slot(ItemMenuPart *part, s32 highlight);
void shade_familiar_assignment_slots(ItemMenuPart **parts, s32 slot);
s32 select_familiar_assignment_slot(ActorRecord *actor, s32 requested_slot, s32 available_mask);

struct CachedFamiliarPromptPackets {
    u8 pad_00[0x48];
    CachedFamiliarCursorShape cursor;
    OutlinedGradientCommands backdrop;
    u8 pad_B4[0x0C];
    SpritePartTexture fainted_marker[1];
};

struct DungeonItemEntry;
ObjectNodeHeader *create_familiar_assignment_menu(ObjectNodeHeader *owner, s32 list_index, s32 selected_row,
                                                        s32 x, s32 y, struct DungeonItemEntry *item, s32 slot);
struct DungeonItemEntry *find_familiar_assignment_item(ActorRecord *actor);
ObjectNodeHeader *begin_familiar_assignment(CachedFamiliarPrompt *prompt);
void retry_familiar_assignment(CachedFamiliarPrompt *prompt);
s32 collect_familiar_actors(struct DungeonItemEntry **items, ActorRecord **actors);
void move_familiar_prompt_selection(CachedFamiliarPrompt *prompt, s32 index);
extern SpritePartCommand cached_available_slot_markers[2];
extern SpritePartCommand cached_unavailable_slot_markers[2];

SpritePartCommand *get_familiar_slot_marker(s32 slot);
s32 find_familiar_assignment_actor(s32 slot, s32 fallback, s32 count, ActorRecord **actors);

ObjectNodeHeader *create_familiar_prompt(ObjectNodeHeader *owner, ActorRecord *actor,
                                                        s32 x, s32 y);
ObjectNodeHeader *open_familiar_prompt(ObjectNodeHeader *owner, ActorRecord *actor,
                                                      s32 x, s32 y);

#endif
