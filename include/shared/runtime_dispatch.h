#ifndef SHARED_RUNTIME_DISPATCH_H
#define SHARED_RUNTIME_DISPATCH_H

/* runtime_dispatch_state: shared state used by SLUS, MAIN, TOWN and DUNGEON. The SlotTransitionState tag and
 * field spellings are kept so that its users need no edits. field_0 is a flag word and field_4 holds the
 * dispatch value (including callback addresses). +0x08 is a halfword with one low-byte read, which keeps an
 * explicit byte cast. +0x0A selects the resource/CD processing mode. +0x10..+0x16 are reached from this same
 * base, and splitting them off does not match. The size 0x1C keeps it above 8 bytes on purpose; the real end
 * of the object is not known. The older standalone D_80082E6A, 6F and 76 declarations remain. */
/* Resident scene/resource dispatch state shared by the engine and overlays.
 * select_next_scene_mode resets transient state and load_scene_resource_group selects its resource category. */
/* The resource table at 0x8006ce44 selects one of three resident void callbacks. */
typedef void (*SceneUpdateCallback)(void);

typedef struct SlotTransitionState {
    /* 0x00 */ int status_flags; /* scene status flags; bit 0 is cleared during the fade transition and set when it finishes */
    /* 0x04 */ SceneUpdateCallback update; /* installed by load_scene_resource_group and called by main */
    /* 0x08 */ unsigned short next_entry;
    /* 0x0A */ unsigned char mode; /* loaded scene resource category; repeated category loads are skipped */
    /* 0x0B */ unsigned char current_entry; /* current dispatch entry index used by image, file and callback loaders */
    /* 0x0C */ unsigned char field_C;
    /* 0x0D */ unsigned char field_D;
    /* 0x0E */ unsigned char transition_requested; /* nonzero permits the next fade transition; zero keeps the confirmation update running */
    /* 0x0F */ unsigned char flags0F;
    /* 0x10 */ short spawn_x;
    /* 0x12 */ short spawn_y;
    /* 0x14 */ short spawn_z; /* given beside spawn_x and spawn_y, 0 or -0x100; no routine that reads it was found */
    /* 0x16 */ unsigned short flags16;
    /* 0x18 */ unsigned char previous_entry;
    /* 0x19 */ unsigned char pad_19[3];
} RuntimeDispatchState;
extern RuntimeDispatchState runtime_dispatch_state;

/* One row of a dispatch entry's vram_rows list (a zero source address ends it): upload_vram_entry_array passes the
 * source address, VRAM address and block count to upload_vram_row_and_cache. */
typedef struct DispatchVramRow {
    /* 0x00 */ void *src_addr;
    /* 0x04 */ unsigned short vram_addr;
    /* 0x06 */ unsigned short block_count;
    /* 0x08 */ int unk_08;
} DispatchVramRow;

struct CdReadCommand;
/* One image of a dispatch entry's images list (decode_and_upload_image_array.c defines it). */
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
    /* 0x00 */ unsigned short mode; /* resource category load_scene_resource_group selects; 4 is a movie */
    /* 0x02 */ unsigned short next_entry; /* entry play_scene_movie selects after the movie */
    /* 0x04 */ DispatchEntryHandlers *handlers;
    /* 0x08 */ DispatchMovieSource *movie;
} DispatchResourceRecord;

extern DispatchResourceRecord dispatch_resource_records[35];
/* Byte at +0x0B, addressed independently by scene and overlay dispatchers. */
extern unsigned char scene_mode_code;



#endif
