#ifndef DUNGEON_MENU_CACHE_LINKED_ACTOR_H
#define DUNGEON_MENU_CACHE_LINKED_ACTOR_H

#include "dungeon/menu_cache_close.h"

struct OutlinedGradientCommands;
/* Body of the linked actor menu node; its two parts are the actor selector and the command panel. */
typedef struct CachedLinkedActorMenu {
    CachedMenuOwnerLink owner_link;
    s32 preserve_owner;
    ObjectNodeHeader *actor_choice;
    ObjectNodeHeader *command_panel;
} CachedLinkedActorMenu;

/* Number of pointers in CachedLinkedActorPanel.resources. */
enum CommandResourceCapacity {
    COMMAND_RESOURCE_SLOTS = 12, /* Clear and search every resource pointer owned by the command panel */
};

/* Row capacity of each group of parts in CachedLinkedActorPanel. */
enum CommandRowCapacity {
    COMMAND_ROW_CAPACITY = 12, /* Reserve a highlight and a transform for each command row and clear all row labels */
};

/* The 50-part command panel uses two controls and four groups of twelve rows. */
typedef struct CachedLinkedActorPanel {
    ObjectNodeHeader *owner;
    struct OutlinedGradientCommands *panel_packets;
    u8 pad_08[3];
    /* The first slot stays zero for the disabled row. Choices start at one. */
    u8 action_ids[13];
    u8 row_highlight[COMMAND_ROW_CAPACITY];
    u16 saved_action_flags[2];
    s16 action_count;
    s16 ability_count;
    s16 has_primary_action;
    s16 has_secondary_action;
    s16 transition_frames;
    s16 transition_tick;
    s16 selected_row;
    s16 previous_row;
    s16 repeat_delay;
    s16 animation_step;
    s32 actor_index;
    ActorRecord *actor;
    MenuDisplayBlock display;
    ItemMenuDisplayPosition position;
    ItemMenuDisplayPosition part_vectors;
    ItemMenuDisplayLinks links;
    ItemMenuPart **parts;
    void *resources[COMMAND_RESOURCE_SLOTS];
} CachedLinkedActorPanel;

typedef struct CachedActorActionText {
    s16 species;
    s16 variant;
    const char *row_label;
    const char *hint_text;
} CachedActorActionText;

extern char cached_no_linked_actor_notice[];
extern const char cached_linked_actor_strings[];
extern CachedActorActionText cached_linked_actor_action_text[28];

void show_cached_linked_actor_notice(void);
void initialize_linked_actor_panel_packets(struct OutlinedGradientCommands *packets);
void poll_cached_linked_actor_cancel(CachedLinkedActorMenu *menu);
void check_cached_linked_actor_close_signal(CachedLinkedActorMenu *menu);
void release_cached_linked_actor_children(CachedLinkedActorMenu *menu);
void *ensure_cached_linked_actor_close(CachedMenuOwnerLink *link);
void start_cached_linked_actor_close(CachedLinkedActorMenu *menu);
void finish_cached_linked_actor_cleanup(CachedLinkedActorMenu *menu);
ObjectNodeHeader *create_linked_actor_menu(ObjectNodeHeader *owner, s32 actor_index, s32 preserve_owner);
ObjectNodeHeader *open_linked_actor_menu(ObjectNodeHeader *owner, s32 position);
ObjectNodeHeader *create_linked_actor_submenu(ObjectNodeHeader *owner, s32 position);
ObjectNodeHeader *create_cached_linked_actor_selector(ObjectNodeHeader *owner, s32 actor_index);
ObjectNodeHeader *create_cached_linked_actor_panel(ObjectNodeHeader *owner, s32 actor_index);
void release_cached_linked_actor_panel(ObjectNodeHeader *node);
void begin_actor_command_update(ObjectNodeHeader *node, s32 actor_index);
void commit_actor_command_panel(ObjectNodeHeader *node);
#include "dungeon/menu_cache_actor_choice.h"
void commit_linked_actor_menu_command(ObjectNodeHeader *node);
const CachedActorActionText *find_cached_actor_action_text(const ActorRecord *actor, s32 variant);
const char *get_species_command_hint(const ActorRecord *actor, s32 variant);
const char *get_species_command_label(const ActorRecord *actor, s32 variant);
ItemMenuPart *link_cached_actor_grid_parts(ItemMenuPart **parts);
ItemMenuPart *link_cached_actor_panel_parts(ItemMenuPart **parts);

void update_cached_actor_command_row_motion(CachedLinkedActorPanel *panel);
void schedule_cached_linked_actor_close(ObjectNodeHeader *node);
void schedule_cached_linked_actor_cleanup(ObjectNodeHeader *node);
s32 find_actor_command_row(CachedLinkedActorPanel *panel, ActorRecord *actor);
void poll_actor_command_panel(CachedLinkedActorPanel *panel);
void finish_actor_command_grid_opening(CachedLinkedActorPanel *panel);
void animate_actor_command_change(CachedLinkedActorPanel *panel);
void apply_actor_command(CachedLinkedActorPanel *panel);
void initialize_actor_command_request(CachedLinkedActorPanel *panel, ObjectNodeHeader *owner, s32 actor_index);
void initialize_actor_command_row_layout(CachedLinkedActorPanel *panel);
void bind_actor_command_part_vectors(ItemMenuPart **parts, ItemMenuDisplayPosition **banks,
                                            ItemMenuDisplayPosition *common);
#include "slus/menu_count_template.h"
extern const char *const cached_actor_command_labels[6];

void reset_actor_command_row_positions(CachedLinkedActorPanel *panel);
s32 is_actor_command_input_disabled(ActorRecord *actor);
void run_actor_command_input(CachedLinkedActorPanel *panel);
void advance_actor_command_grid_opening(CachedLinkedActorPanel *panel);
s32 prepare_actor_command_parts(CachedLinkedActorPanel *panel, s32 count);
void initialize_actor_command_linked_blocks(CachedLinkedActorPanel *panel, ItemMenuDisplayLinks *links,
                                                MenuDisplayBlock *display, ItemMenuDisplayPosition *position);
void *create_actor_command_label(s32 action, ActorRecord *actor);
void populate_actor_command_rows(CachedLinkedActorPanel *panel, ActorRecord *actor);
s32 build_actor_command_options(CachedLinkedActorPanel *panel, u8 *actions, ActorRecord *actor);
s32 count_actor_command_abilities(ActorRecord *actor);
void configure_actor_command_panel(CachedLinkedActorPanel *panel, ObjectNodeHeader *owner, s32 actor_index);
void clear_actor_command_labels(CachedLinkedActorPanel *panel);
void clear_actor_command_parts(CachedLinkedActorPanel *panel);
void restart_actor_command_panel(CachedLinkedActorPanel *panel);

const char *get_actor_command_hint(s32 action, ActorRecord *actor);
extern const char *const cached_actor_direct_attack_hint;
extern const char *const cached_actor_current_direction_move_hint;
extern const char *const cached_actor_stay_hint;
extern const char *const cached_actor_command_unavailable_hint;

void save_cached_linked_actor_action_flags(CachedLinkedActorPanel *panel);
void restore_cached_linked_actor_action_flags(CachedLinkedActorPanel *panel);

#endif
