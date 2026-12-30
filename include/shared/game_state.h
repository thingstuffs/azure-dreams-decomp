#ifndef SHARED_GAME_STATE_H
#define SHARED_GAME_STATE_H

/* The resident game state block at 0x80010000, below the executable. One record covers +0x0 .. +0x5C84. The save file
 * is its first 0x6000 bytes (0xC0 card units of 128 bytes), so the card image runs 0x37C bytes past the cleared block
 * (+0x5C84 .. +0x5FFF are written and checksummed but never accessed). The block is reset by one bzero of 0x5C84 bytes;
 * the toggle flags, option color, draw mode, message speed and the first familiar direction and AI mode survive the
 * reset. Addresses inside the block are written as integer constants on purpose; a linked symbol does not match. */

#include "common.h"
#include "shared/actor_status.h"
#include "dungeon/player/familiar_record_entry.h"
#include "shared/dungeon_item_entries.h"
#include "shared/resident_resources.h"
#include "shared/town_pointees.h"
#include "shared/vector.h"

#define GAME_STATE ((GameState *)0x80010000)

/* Resident item-data slot (19-byte stride). */
typedef struct ItemDataSlotRecord {
    char bytes[0x13];
} ItemDataSlotRecord;

/* The 84-byte encoded slot snapshot written by build_entity_slot_snapshot: ActorRecord +0x00..+0x4B copied as 0x13
 * words, then the two items[] indices of the equipped item pointers (+0x4C, +0x4D) and the +0x54 word. */
typedef struct TownSlotSnapshot {
    unsigned char  attack;
    unsigned char  defense;
    unsigned char  agility;
    unsigned char  luck;
    unsigned char  level_max_mp;
    unsigned char  level_max_hp;
    unsigned short exp_reward;
    ActorAbility   abilities[ACTOR_ABILITY_COUNT];
    unsigned char  level;
    unsigned char  ai_mode;
    unsigned char  species;
    unsigned int   property_flags;
    int            experience;
    unsigned int   state_flags;
    short          attack_power;
    short          defense_power;
    unsigned char  mp_fraction;
    unsigned char  mp;
    unsigned char  current_attack;
    unsigned char  current_defense;
    unsigned char  hp;
    unsigned char  max_hp;
    short          facing;
    ActorStatusSlot status[ACTOR_STATUS_SLOT_COUNT];
    unsigned char  name[13];
    unsigned char  pad41[2];
    unsigned char  town_monster_slot;
    unsigned char  taken_from_hut;
    unsigned char  pad45[7];
    unsigned char  weapon_index;
    unsigned char  shield_index;
    unsigned char  pad4E[2];
    int talent_flags;
} TownSlotSnapshot;

/* The 12-byte header of the action log: going to the next floor saves a copy in saved_log_header and clears all of it
 * but the seed. */
typedef struct ActionLogHeader {
    s32 seed;      /* floor random seed, restored, advanced and rewritten when a floor is built */
    u16 flags;     /* general session flag word (system_update_flags); enum ActionLogFlags (shared/action_log_codes.h) */
    u16 write_index;    /* index of the current or next entry, a repeated action stays in one; append_packed_action_record writes at data + write_index * 2 */
    u16 repeat;    /* repeats inside the current script entry: read_next_action_log_entry counts them up to the payload, step_back_action_log takes them back */
    u16 cursor;
} ActionLogHeader;                    /* 0x0C */

/* Recorded actions and timed scripts use pairs of bytes. Some commands
 * carry an extra payload in the following entry. */
typedef struct ActionLogEntry {
    u8 payload;
    u8 action;
} ActionLogEntry;

typedef struct ActionLog {
    ActionLogHeader head;
    ActionLogEntry *data;      /* entries, or a boss script's own table */
    ActionLogEntry entries[0x1000];
} ActionLog;                          /* 0x2010 */

typedef struct GameOptions {
    u32 option_color;  /* options rows 4..6, three 0..255 channels in the low 24 bits */
    u8 draw_mode;       /* options menu stores shade << 5, shade cycled 0..3; render_shaded_map_tiles copies it into its draw_mode local */
    u8 blend_enabled;       /* reset to 1; render_map_cell_mesh reads it as draw flags */
    u8 toggle_flags;       /* bit 0 = inverse of the options row-0 toggle */
    u8 pad_3187;
} GameOptions;                        /* 0x08 */

/* GameOptions.toggle_flags stores the saved attack restriction and its startup defaults. */
enum OptionToggleFlags {
    OPTION_PROTECT_PARTY = 1, /* Block ordinary attacks on party members unless blind, confused or replaying */
    OPTION_TOGGLE_DEFAULTS = 3, /* Enable party protection and set the other startup bit */
};

typedef struct MapViewSettings {
    PackedScreenPoint corner; /* 0xD5, 0x38 after a reset: the top left of the viewport */
    PackedScreenPoint size;   /* 0x6B, 0x70: its width and height */
    s16 center_x;        /* 0x100 */
    s16 center_y;        /* 0x78 */
    s32 scale;         /* 0x4000 */
} MapViewSettings;                    /* 0x10 */

#define TEXT_RECORD_COUNT 64
typedef struct TextRecord {
    char text[0x11];
    u8 subtype;        /* +0x11; for type 19 this overwrites the last of the 18 text bytes copied in */
    u8 type;           /* +0x12 */
} TextRecord;                         /* 0x13 */

#define CARRIED_ITEM_COUNT 20
#define FAMILIAR_RECORD_COUNT CARRIED_ITEM_COUNT /* room for a record of every thing carried */
#define FAMILIAR_RECORD_LIFTED 20 /* One past the table: the familiar that is being carried */
#define TOWN_MONSTER_COUNT 64

/* Written at each floor exit (snapshot_inventory_and_familiars), read back by floor setup. */
typedef struct FloorCarry {
    TownSlotSnapshot player;                      /* 0x000 build_entity_slot_snapshot(0x80012194, player) */
    DungeonItemEntry items[CARRIED_ITEM_COUNT];   /* 0x054 */
    u8 item_list[CARRIED_ITEM_COUNT];            /* 0x0A4 items[] index of each list entry, 0xFF none */
    u8 familiar_slots[CARRIED_ITEM_COUNT];       /* 0x0B8 familiar_record_storage index, 0xFF none */
    FamiliarRecord familiar_records[FAMILIAR_RECORD_COUNT]; /* 0x0CC copy of familiar_record_storage (0xAF0) */
    u16 luck_phase;                                /* 0xBBC the player's luck_phase, carried to the next floor */
    u8 familiar_items[2];                         /* 0xBBE items[] index held by each familiar slot */
    u8 unk_BC0[4];
    s32 dungeon_money;                            /* 0xBC4 gold picked up in the tower (player +0xFC); added to town_money on return */
} FloorCarry;                                     /* 0xBC8 */

/* GameState.item_mark_bits holds eight bytes for each item category through eggs. */
enum ItemMarkLayout {
    ITEM_MARK_GROUP_COUNT = 0x13, /* Scan all categories whose unknown names are saved in the bitmap */
};

/* GameState.building_slots and town_building_slot_rectangles share the same lot count. */
enum TownLotCount {
    TOWN_LOT_COUNT = 0x22, /* Visit every lot including the monster hut when processing all buildings */
};

typedef struct GameState {
    u8 card_header[0x200];        /* 0x0000 card file header: magic word, title +0x04, CLUT +0x60, 3 icon frames +0x80 */
    u8 slot_header[4];            /* 0x0200 marker word of the save slot's 128-byte header (CardSaveSlot), which runs on from here */
    s32 checksum;                 /* 0x0204 XOR of 0x177E words from +0x208 */
    s16 dungeon_save_marker;      /* 0x0208 1 when the save mode is 2 (card title "D" or "T"); a load clears it in the card file */
    s16 dungeon_exit_pending;        /* 0x020A same (mode == 2) value; when a loaded save enters the town with it set, dispatch_town_transition clears it and calls delete_items_and_reset_state */
    char player_name[16];         /* 0x020C default "Koh" */
    u32 ticks;                    /* 0x021C main() adds animation_tick_scale once per frame; the card screen shows it as play time (1/60 second) */
    u8 unk_0220[4];
    s32 saved_money;              /* 0x0224 town_money at save time */
    s32 saved_building_total;     /* 0x0228 */
    s32 tower_entry_count;        /* 0x022C ++ on a fresh tower visit; trailing number of the card title */
    s32 saved_flag_mask;          /* 0x0230 eight event flags: seven Ft_*_love and F_veld_kill */
    u32 dungeon_floor;            /* 0x0234 */
    char kewne_name[16];          /* 0x0238 default "Kewne" */
    DungeonItemEntry items[CARRIED_ITEM_COUNT];   /* 0x0248 */
    DungeonItemEntry pickup_item; /* 0x0298 */
    DungeonItemEntry *item_list[CARRIED_ITEM_COUNT + 1]; /* 0x029C up to 20 entries plus a terminator slot */
    TownSlotSnapshot item_monsters[FAMILIAR_RECORD_COUNT]; /* 0x02F0 */
    DungeonItemEntry town_monster_entries[TOWN_MONSTER_COUNT]; /* 0x0980 */
    TownSlotSnapshot town_monsters[TOWN_MONSTER_COUNT]; /* 0x0A80 monster hut records */
    DungeonItemEntry storage_items[64];      /* 0x1F80 stored item entries: find_stored_item scans them, collect_storage_item_pointers lists them */
    ActionLogHeader saved_log_header;   /* 0x2080 */
    s32 ending_requested;         /* 0x208C set on floor 40 while resident bit 0xA2 (F_end_ending) is clear */
    s32 dungeon_mode_state;       /* 0x2090 */
    u16 familiar_direction[2];    /* 0x2094 */
    u16 familiar_ai_mode[2];    /* 0x2098 */
    u16 fruit_counter_saved;      /* 0x209C */
    u16 fruit_counter;            /* 0x209E */
    s16 camera_depth_index;       /* 0x20A0 */
    s16 camera_pitch_index;       /* 0x20A2 */
    u16 unk_20A4;
    u8 unk_20A6[0xEE];
    FloorCarry carry;             /* 0x2194 */
    u32 town_money;               /* 0x2D5C the money brought back from the tower is added with a cap of one billion; every price test compares it unsigned */
    u32 deepest_floor;            /* 0x2D60 */
    u8 unk_2D64[4];
    u32 unk_2D68;                 /* an amount the town compares with 10000 and 20000 */
    u8 familiar_slot_state[2];        /* 0x2D6C the player's familiar_slot_state, saved with the floor snapshot and
                                       * read back by floor setup */
    u8 message_speed;             /* 0x2D6E */
    u8 pad_2D6F;
    u32 event_flags[0x104];       /* 0x2D70 resident flag bitmap; script ids reach 5327 (word 166), the rest is an upper bound */
    GameOptions options;          /* 0x3180 */
    TownProgressEntry town_progress[66]; /* 0x3188 one entry per scene entry index; fixed slots 13, 22 and 34 */
    u8 unk_3398[4];
    s16 old_mole_best_score;      /* 0x339C: only the older town games use this and the next, the released game does not */
    s16 old_tako_best_score;      /* 0x339E */
    s32 tower_display_style;      /* 0x33A0 what the tower screen shows, 0 to 2 (Triangle + R2; advance_wrapped_cycle_index). The older town games keep the snowball record here as an s16 */
    u8 building_slots[TOWN_LOT_COUNT][2];     /* 0x33A4 */
    ItemDataSlotRecord item_data[20]; /* 0x33E8 */
    ResourceCategoryPair item_data_keys[20]; /* 0x3564 */
    s32 keima_best_time;          /* 0x35B4 */
    u8 unk_35B8[4];
    s16 high_display_best_score;  /* 0x35BC */
    s16 tako_best_score;          /* 0x35BE */
    s16 snowball_best_score;      /* 0x35C0 */
    s16 gym_high_score;           /* 0x35C2 */
    SpeakerSoundEntry speaker_resource_states[17]; /* 0x35C4 query count and per-speaker sound selection */
    u8 recent_building_ids[2][2];    /* 0x3608: [0] the two finished last, [1] the two ordered last; homes and huts are not entered */
    u8 unk_360C[4];               /* 0x360C */
    u8 ghosh_counter_high;        /* 0x3610 */
    u8 ghosh_counter_low;         /* 0x3611 */
    u8 ghosh_second_counter_high;  /* 0x3612 */
    u8 ghosh_second_counter_low;   /* 0x3613 */
    u8 catalog_flags[16];         /* 0x3614 two bits per entry */
    u16 egg_counter_saved;        /* 0x3624 */
    u16 egg_counter;              /* 0x3626 */
    s32 dungeon_seed;             /* 0x3628 */
    s32 saved_turn_counter;       /* 0x362C */
    MapViewSettings map_view;     /* 0x3630 */
    u8 goods_history[16][12];     /* 0x3640 last twelve goods of each group, newest first */
    u8 goods_history_heads[16];   /* 0x3700 per-group counter, wrapped at the group's limit */
    ActionLog log;                /* 0x3710, its entries from 0x3720 */
    /* 0x5720 one bit per item of each item category group (item flag 0x400), eight bytes for each group */
    u8 item_mark_bits[ITEM_MARK_GROUP_COUNT * 8];
    u8 unk_57B8[8];
    TextRecord text_records[TEXT_RECORD_COUNT];  /* 0x57C0 */
    s32 text_record_next;         /* 0x5C80 wraps at 64 */
} GameState;                                      /* 0x5C84 */

/* GameState.items and its inventory list have the same last usable item index. */
enum CarriedItemIndex {
    CARRIED_ITEM_LAST_INDEX = 19, /* Start a reverse inventory scan here or stop shifting when this slot is reached */
};

/* The newest entry of this goods group picks the town's map entry lists and texture sets (0xB, 0xC or 0xD). */
#define TOWN_MAP_GOODS_GROUP 10

/* The counters that decide when a floor holds a fruit or an egg: GAME_STATE->fruit_counter and egg_counter. */
enum FloorDropCounter {
    /* Vary the increment by zero to three and give each counter a separate one-in-four eligibility roll */
    DROP_COUNTER_JITTER_MASK = 3,
    FRUIT_DROP_REMAINDER_MASK = 0xF, /* Keep the low four bits after choosing a fruit override */
    /* Generating a floor's items adds 51 plus zero to three extra points to each drop counter */
    DROP_COUNTER_BASE_INCREMENT = 0x33,
    EGG_DROP_REMAINDER_MASK = 0x3F, /* Keep the low six bits after choosing an egg override */
    /* A fresh dungeon starts the saved egg and fruit counters at independent values from 0 to 255 */
    DROP_COUNTER_SEED_MASK = 0xFF,
    /* On a successful chance roll, allow a fruit or egg override once its counter reaches 257 */
    DROP_COUNTER_READY = 0x101,
};

/* A zero species in a stored monster snapshot marks a vacant record. */
enum TownSlotSpecies {
    TOWN_SLOT_EMPTY_SPECIES = 0, /* Free the monster snapshot so a later familiar can occupy the slot */
};

/* TextRecord comparisons and menu page slots span the text bytes and the subtype byte. */
enum TextRecordWidth {
    TEXT_RECORD_COPY_BYTES = 18, /* The text of a record up to and with its subtype */
};

/* Missing entries in the saved FloorCarry inventory and equipment indices. */
enum CarryIndex {
    CARRY_INDEX_NONE = 0xFF, /* Leave the corresponding familiar, item or equipment pointer empty */
};

/* TownSlotSnapshot begins with the actor fields copied in both directions. */
enum SlotSnapshotSize {
    /* Copy the common stats before handling equipment indices and talents separately */
    SLOT_SNAPSHOT_PREFIX_WORDS = 0x13,
};

/* The second index of GameState.building_slots selects a building ID on the lot. */
enum BuildingSlotColumn {
    BUILDING_SLOT_CURRENT = 0, /* Read the building standing on the lot or install the completed order */
    BUILDING_SLOT_PENDING = 1, /* Hold the ordered building until completion, with zero for no order */
};

/* A name row copies a fixed span starting at TextRecord.text. */
enum NamePageRowSize {
    NAME_PAGE_ROW_BYTES = 0x12, /* One row of the page of saved names */
};

#endif
