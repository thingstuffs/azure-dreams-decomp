#ifndef DUNGEON_MENU_CACHE_ACTOR_CHOICE_H
#define DUNGEON_MENU_CACHE_ACTOR_CHOICE_H

#include "dungeon/menu_cache_close.h"
#include "engine/menu/animated_selection_body.h"
#include "shared/menu_display.h"

/* The linked actor selectors share a capacity for their actors and display entries. */
#define PARTY_CHOICE_CAPACITY 2 /* The two linked familiars */

enum ActorChoiceMode { ACTOR_CHOICE_NOTIFY_OWNER = 0, ACTOR_CHOICE_FUSION = 1 };

/* The two actor selectors have different node bodies and the same linked actor list. */
typedef struct CachedActorChoice {
    void (*animate)(struct CachedActorChoice *choice);
    ObjectNodeHeader *entries[PARTY_CHOICE_CAPACITY];
    ActorRecord *actors[PARTY_CHOICE_CAPACITY];
    s32 fusion_mode; /* ActorChoiceMode */
    s32 actor_count;
    s32 transition_frames;
    s32 transition_tick;
    s32 selected_index;
    s32 previous_index;
    s32 spacing;
    s32 origin_y;
    s32 repeat_ticks;
    s32 directional_enabled;
    ObjectNodeHeader *owner;
} CachedActorChoice;

/* Moves one coordinate of an entry on its way from its old key to its new one. `row` holds the keys of the entry, `unit` is the
 * length of a key step, and `base` and `extra` are added. For both actor selectors; a statement of its own inside braces. */
#define SET_KEY_POSITION(value, choice, row, unit, base, extra) { \
    s32 start = (row)[(choice)->previous_index]; \
    s32 delta = (row)[(choice)->selected_index] - start; \
    s32 weight = (choice)->transition_tick * (unit); \
    s32 offset = delta * weight / (choice)->transition_frames + (extra); \
    (value) = start * (unit) + (base) + offset; \
}

typedef struct CachedActorMessage {
    ObjectNodeHeader *owner;
} CachedActorMessage;

enum FamiliarBehaviorRow {
    BEHAVIOR_ROW_STAND = 0,
    BEHAVIOR_ROW_FOLLOW = 1,
    BEHAVIOR_ROW_SUPPORT = 2,
    BEHAVIOR_ROW_ATTACK = 3,
    BEHAVIOR_ROW_USE_ALL = 4,
};

/* Number of selectable rows in CachedFamiliarBehaviorPanel. */
#define BEHAVIOR_ROW_COUNT 5 /* Size the behavior labels and highlights and limit the cursor to available rows */

typedef struct CachedFamiliarBehaviorPackets {
    PanelRectangleCommands backdrop;
    SpritePartTexture labels[BEHAVIOR_ROW_COUNT];
} CachedFamiliarBehaviorPackets;

/* Number of pointers in CachedFamiliarBehaviorPanel.resources. */
#define BEHAVIOR_RESOURCE_SLOTS 12 /* Pointers in the panel's list of resources */

/* Chooses one of five behavior modes for the selected familiar. */
typedef struct CachedFamiliarBehaviorPanel {
    ObjectNodeHeader *owner;
    ActorRecord *actor;
    FrameState cursor;
    s32 cursor_idle;
    u8 pad_18[8];
    s32 transition_frames;
    s32 transition_tick;
    s32 selected_index;
    s32 previous_index;
    s32 repeat_delay;
    u8 highlight[BEHAVIOR_ROW_COUNT];
    u8 pad_39[3];
    CachedFamiliarBehaviorPackets *packets;
    MenuDisplayBlock display;
    ItemMenuDisplayPosition position;
    ItemMenuDisplayPosition part_vectors;
    ItemMenuDisplayLinks links;
    ItemMenuPart **parts;
    void *resources[BEHAVIOR_RESOURCE_SLOTS];
} CachedFamiliarBehaviorPanel;

typedef struct CachedPartyChoice {
    void (*animate)(struct CachedPartyChoice *choice);
    void (*after_animate)(struct CachedPartyChoice *choice);
    s32 focus_ticks;
    s32 focus_step;
    s32 focus_column;
    s32 pending_delta;
    ObjectNodeHeader *entries[PARTY_CHOICE_CAPACITY];
    ActorRecord *actors[PARTY_CHOICE_CAPACITY];
    s32 actor_count;
    s32 transition_frames;
    s32 transition_tick;
    s32 selected_index;
    s32 previous_index;
    s32 repeat_ticks;
    s32 spacing;
    s32 directional_enabled;
    ObjectNodeHeader *owner;
} CachedPartyChoice;

static inline void fill_cached_choice_actors(ActorRecord **actors, s32 *count) {
    *count = list_menu_linked_actor_records(actors);
}

void init_actor_choice(CachedActorChoice *choice);
s32 find_actor_choice(CachedActorChoice *choice, s32 actor_index);
void shade_actor_choices(CachedActorChoice *choice);

void init_party_choice(CachedPartyChoice *choice);
s32 find_party_choice(CachedPartyChoice *choice, s32 actor_index);
void shade_party_choices(CachedPartyChoice *choice);

void idle_actor_choice(CachedActorChoice *choice);
void reorder_actor_choices(CachedActorChoice *choice);
void begin_actor_choice_change(CachedActorChoice *choice, s32 delta);
void poll_actor_choice_input(CachedActorChoice *choice);
void update_actor_choice(CachedActorChoice *choice);

/* These entries retain the status node's renderable header. */
void release_actor_choice(ObjectNodeHeader *node);
ItemMenuPart *link_familiar_behavior_parts(ItemMenuPart **parts);
extern char cached_floor_exit_prompt[];
void set_cached_actor_preview_target(ObjectNodeHeader *node, s32 actor_index);

void idle_party_choice(CachedPartyChoice *choice);
void reorder_party_choices(CachedPartyChoice *choice);
ObjectNodeHeader *begin_party_choice_change(CachedPartyChoice *choice, s32 delta);
ObjectNodeHeader *refresh_party_choice_preview(ObjectNodeHeader *node);
s32 get_party_preview_mode(ObjectNodeHeader *node);
void update_party_preview_target(ObjectNodeHeader *node, s32 actor_index);
void resume_party_choice_transition(CachedPartyChoice *choice);
void poll_party_choice_input(CachedPartyChoice *choice);
void update_party_choice(CachedPartyChoice *choice);
s32 get_party_choice_selection(ObjectNodeHeader *node);
void enable_party_choice_directions(ObjectNodeHeader *node);
void disable_party_choice_directions(ObjectNodeHeader *node);
void ease_cached_party_choice_focus(CachedPartyChoice *choice);
void start_party_choice_focus(ObjectNodeHeader *node, s32 column);
ActorRecord *get_party_choice_actor(ObjectNodeHeader *node);

/* Both selectors use the same directional repeat and actor shortcuts. */
#define READ_CACHED_CHOICE_DIRECTION(choice, input, delta) do { \
    s32 repeat_ticks; \
    s32 held_buttons; \
 \
    if (choice->directional_enabled && (input->controller.held & 0xa000)) { \
        if (input->controller.pressed & 0x2000) { \
            delta = 1; \
            choice->repeat_ticks = 0; \
            choice->transition_frames = 4; \
        } else if (input->controller.pressed & 0x8000) { \
            delta = -1; \
            choice->repeat_ticks = 0; \
            choice->transition_frames = 4; \
        } else { \
            repeat_ticks = choice->repeat_ticks; \
            if (repeat_ticks >= 9) { \
                choice->repeat_ticks = repeat_ticks - 2; \
                held_buttons = input->controller.held; \
                if (held_buttons & 0x2000) { \
                    delta = 1; \
                    choice->transition_frames = 3; \
                } else if (held_buttons & 0x8000) { \
                    delta = -1; \
                    choice->transition_frames = 3; \
                } \
            } else { \
                choice->repeat_ticks = repeat_ticks + 1; \
            } \
        } \
    } \
    if (delta == 0) { \
        if (input->controller.pressed & 1) { \
            if (choice->selected_index != 0) { \
                choice->transition_frames = 4; \
                delta = -1; \
            } \
        } else if (input->controller.pressed & 2) { \
            if (choice->actor_count == PARTY_CHOICE_CAPACITY && choice->selected_index != 1) { \
                choice->transition_frames = 4; \
                delta = 1; \
            } \
        } \
    } \
} while (0)

s32 create_actor_choice_entries(CachedActorChoice *choice);
ObjectNodeHeader *create_actor_choice(ObjectNodeHeader *owner, s32 actor_index, s32 mode,
                                      s32 origin_y, s32 directional_enabled);
ObjectNodeHeader *create_fusion_actor_selector(ObjectNodeHeader *owner, s32 actor_index, s32 origin_y);
void poll_cached_actor_message_cancel(CachedActorMessage *message);
void start_cached_actor_message_transition(CachedActorMessage *message);
void poll_cached_actor_message_switch(CachedActorMessage *message);
ObjectNodeHeader *create_floor_exit_message(ObjectNodeHeader *owner, s32 unused_argument);

void poll_familiar_behavior_panel(CachedFamiliarBehaviorPanel *panel);
void update_familiar_behavior_motion(CachedFamiliarBehaviorPanel *panel);
void bind_familiar_behavior_vectors(ItemMenuPart **parts, ItemMenuDisplayPosition **banks,
                                    ItemMenuDisplayPosition *common);
extern SpritePartCommand cached_behavior_header_graphic[];
extern SpritePartCommand cached_behavior_row_graphic[];
extern FrameNode cached_behavior_cursor_template;

void style_familiar_behavior_row(ItemMenuPart *part, ItemMenuPart *label, s32 index, s32 highlight);
void confirm_familiar_behavior(ObjectNodeHeader *node);
void update_familiar_behavior_opening(CachedFamiliarBehaviorPanel *panel);
void populate_familiar_behavior_labels(CachedFamiliarBehaviorPanel *panel);
void init_familiar_behavior_display(CachedFamiliarBehaviorPanel *panel,
                                    ItemMenuDisplayLinks *links,
                                    MenuDisplayBlock *display,
                                    ItemMenuDisplayPosition *position);
void position_familiar_behavior_cursor(CachedFamiliarBehaviorPanel *panel, s32 selected_index);
void init_familiar_behavior_parts(CachedFamiliarBehaviorPanel *panel);
void init_familiar_behavior_request(CachedFamiliarBehaviorPanel *panel, ObjectNodeHeader *owner, ActorRecord *actor);
void configure_familiar_behavior_panel(CachedFamiliarBehaviorPanel *panel, ObjectNodeHeader *owner, ActorRecord *actor);
s32 prepare_familiar_behavior_parts(CachedFamiliarBehaviorPanel *panel, s32 count);

void position_cached_actor_choice_entries(CachedActorChoice *choice);

void position_cached_party_choice_entries(CachedPartyChoice *choice);
s32 compare_selection_menu_entry_order_for_party(void *left, void *right);

extern const char *const cached_familiar_behavior_descriptions[BEHAVIOR_ROW_COUNT];

extern const s16 cached_party_focus_targets[2][2];

void update_actor_choice_transition(CachedActorChoice *choice);
void update_party_choice_focus(CachedPartyChoice *choice);
void update_party_choice_transition(CachedPartyChoice *choice);
void spread_actor_choices(CachedActorChoice *choice);
void spread_party_choices(CachedPartyChoice *choice);
void remove_familiar_behavior_panel(struct CachedFamiliarBehaviorPanel *panel);

#endif
