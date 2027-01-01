#ifndef SHARED_RUNTIME_DISPATCH_H
#define SHARED_RUNTIME_DISPATCH_H

/* runtime_dispatch_state: the scene and resource dispatch state shared by all programs. The size 0x1C keeps it above 8
 * bytes on purpose; the real end of the object is not known. */
/* RuntimeDispatchState.entry_flags: how the town is entered. dispatch_town_transition loads the map and the player's things by it
 * and then clears these bits and bit 0x4, which it tests too and which nothing sets. Without any of them a new game starts. */
enum TownEntryFlags {
    /* Place setup sets this bit and town setup clears it. A dungeon uses it for spawn coordinates */
    TOWN_ENTRY_PLACE_MAP = 1,
    TOWN_ENTRY_SAVE_LOADED = 0x2,  /* a saved game was loaded */
    TOWN_ENTRY_SECOND_HOUSE = 4, /* Load the second house map and reserve the town resources */
    TOWN_ENTRY_KEEP_MAP_FLAGS = 0x3FF9, /* Preserve the low map bit when clearing the four town entry reasons */
    TOWN_ENTRY_DEFEATED = 0x4000,  /* with the next bit: the player was defeated and loses the items carried */
    TOWN_ENTRY_FROM_DUNGEON = 0x8000, /* back from the tower */
    TOWN_ENTRY_CLEAR_PLACE_MAP = 0xFFFE /* Clear the place bit while preserving the other entry flags */
};

#define DUNGEON_ENTRY_USE_SPAWN_TILE 0x1

/* SlotTransitionState.status_flags */
#define SCENE_IS_LOADING 0x1 /* from the end of the fade out to the next fade in: the wait for the disc is animated */
#define SCENE_LOADING_STILL 0x2 /* no animation; the soft reset clears it, nothing that sets it was found */

/* RuntimeDispatchState.control_flags */
#define SCENE_LOOP_ENDS 0x01 /* main leaves the loop of the scene; nothing that sets it was found */
#define SCENE_RESET_LOCKED 0x80 /* START and SELECT do not restart the game: a memory card screen is open */

/* Resident scene/resource dispatch state shared by the engine and overlays.
 * select_and_load_startup_scene resets transient state and load_scene_resource_group selects its resource category. */
/* The resource table at 0x8006ce44 selects one of three resident void callbacks. */
typedef void (*SceneUpdateCallback)(void);

typedef struct SlotTransitionState {
    /* 0x00 */ int status_flags; /* SCENE_IS_LOADING and SCENE_LOADING_STILL */
    /* 0x04 */ SceneUpdateCallback update; /* installed by load_scene_resource_group and called by main */
    /* 0x08 */ unsigned short next_entry;
    /* 0x0A */ unsigned char mode; /* enum SceneCategory: the category of the resources last loaded for a scene other than a movie; the same category is not loaded again */
    /* 0x0B */ unsigned char current_entry; /* current dispatch entry index used by image, file and callback loaders */
    /* 0x0C */ unsigned char field_C;
    /* 0x0D */ unsigned char field_D;
    /* 0x0E */ unsigned char transition_requested; /* nonzero permits the next fade transition; zero keeps the confirmation update running */
    /* 0x0F */ unsigned char control_flags; /* SCENE_LOOP_ENDS, SCENE_RESET_LOCKED */
    /* 0x10 */ short spawn_x;
    /* 0x12 */ short spawn_y;
    /* 0x14 */ short spawn_z; /* given beside spawn_x and spawn_y, 0 or -0x100; no routine that reads it was found */
    /* 0x16 */ unsigned short entry_flags;  /* TownEntryFlags plus bit 0. Most town map requests toggle that bit,
                                             * but the building cursor preserves it. In the dungeon it selects the
                                             * supplied spawn coordinates. */
    /* 0x18 */ unsigned char previous_entry;
    /* 0x19 */ unsigned char pad_19[3];
} RuntimeDispatchState;
extern RuntimeDispatchState runtime_dispatch_state;

/* DispatchResourceRecord.mode and RuntimeDispatchState.mode: which program modules a scene needs. */
enum SceneCategory {
    SCENE_CATEGORY_TOWN = 1,
    SCENE_CATEGORY_DUNGEON = 2,
    SCENE_CATEGORY_MENUS = 3, /* SCENE_TITLE, with its settings, and entry 2 */
    SCENE_CATEGORY_MOVIE = 4
};

/* The scenes: entries of dispatch_resource_records, asked for with request_scene_dispatch_state. MapRuntimeState.scene_selector
 * holds SCENE_TOWN or SCENE_PLACE. The entries without a name are movies or are not asked for by a constant. */
enum SceneId {
    SCENE_BOOT_MOVIE = 1,         /* the first movie after the start; SCENE_ATTRACT_MOVIE_1 follows it */
    SCENE_TITLE = 3,
    SCENE_DUNGEON_RESUME = 5,     /* the floor of a saved game */
    SCENE_TOWN_ENTRY = 6,         /* the town, entered as enum TownEntryFlags says */
    SCENE_TOWN = 11,              /* change of the map within the town: loads what stands there, then asks for SCENE_TOWN_RUN */
    SCENE_PLACE = 12,             /* the same for a place with a map of its own, town_map_variants[map_index]; SCENE_PLACE_RUN follows */
    SCENE_DUNGEON_FLOOR = 17,
    SCENE_DEMO_FLOOR_1 = 18,      /* the four floors that play by themselves while the title screen waits */
    SCENE_DEMO_FLOOR_2 = 19,
    SCENE_DEMO_FLOOR_3 = 20,
    SCENE_DEMO_FLOOR_4 = 21,
    SCENE_TOWN_RUN = 22,
    SCENE_PLACE_RUN = 23,
    SCENE_ATTRACT_MOVIE_1 = 30,   /* the two movies among those demos; both lead to SCENE_TITLE */
    SCENE_ATTRACT_MOVIE_2 = 32,
    SCENE_LAST_FLOOR_MOVIE = 33   /* on floor 40; SCENE_DUNGEON_FLOOR follows */
};

/* One row of a dispatch entry's vram_rows list (a zero source address ends it): upload_vram_entry_array passes the
 * source address, VRAM address and block count to upload_vram_row_and_cache. */
typedef struct DispatchVramRow {
    /* 0x00 */ void *src_addr;
    /* 0x04 */ unsigned short vram_addr;
    /* 0x06 */ unsigned short block_count;
    /* 0x08 */ int unk_08;
} DispatchVramRow;

struct CdReadCommand;
/* One image of a dispatch entry's images list (engine/scene/dispatch_image.h defines it). */
struct DispatchImage;

/* Work lists of one dispatch entry, each zero when absent: run_dispatch_entry_callbacks calls the
 * zero-terminated callbacks, upload_dispatch_entry_vram_rows uploads vram_rows, upload_dispatch_entry_images
 * decodes images, load_dispatch_entry_files passes each entry of the zero-terminated files list to file_load_com. */
typedef struct DispatchEntryHandlers {
    /* 0x00 */ SceneUpdateCallback *callbacks;
    /* 0x04 */ DispatchVramRow *vram_rows;
    /* 0x08 */ struct DispatchImage *images;
    /* 0x0C */ struct CdReadCommand **files;
} DispatchEntryHandlers;

/* Movie of a category-4 entry: load_scene_resource_group reads its start sector and frame control. */
typedef struct DispatchMovieSource {
    /* 0x00 */ int *start_sector;
    /* 0x04 */ int frame_control;
} DispatchMovieSource;

/* One record per dispatch entry id (35); the entries' work lists follow the table in memory. Constant ids
 * passed by callers stay below 35; ids read from data are not range-checked. */
typedef struct DispatchResourceRecord {
    /* 0x00 */ unsigned short mode; /* enum SceneCategory: resource category load_scene_resource_group selects; 4 is a movie */
    /* 0x02 */ unsigned short next_entry; /* entry play_scene_movie selects after the movie */
    /* 0x04 */ DispatchEntryHandlers *handlers;
    /* 0x08 */ DispatchMovieSource *movie;
} DispatchResourceRecord;

extern DispatchResourceRecord dispatch_resource_records[35];
/* Byte at +0x0B, addressed independently by scene and overlay dispatchers. */
extern unsigned char current_scene;

#endif
