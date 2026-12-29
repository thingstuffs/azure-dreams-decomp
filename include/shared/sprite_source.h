#ifndef SHARED_SPRITE_SOURCE_H
#define SHARED_SPRITE_SOURCE_H
/* Caller-supplied sprite source tables: the frame delay comes from the first entry and the command source from the
 * selected one. In an animation, the source of a kind 1 entry points at the entry to go on with. */
/* Eight-byte entries in caller-supplied sprite source tables.
 * select_record_entry_and_value selects an entry and installs its command source in the sprite part. */
typedef struct SpriteSourceEntry {
    /* 0x00 */ unsigned char frame_ticks; /* table-base animation delay byte copied to sprite +5 when selecting a source entry */
    /* 0x01 */ unsigned char pad_01[3];
    /* 0x04 */ void *source; /* command stream or linked frame entry selected by the animation type */
} SpriteSourceEntry;

void select_record_entry_and_value(void *sprite_alias, void *entry_table, short index);

#endif
