#ifndef SHARED_OBJECT_LINKS_H
#define SHARED_OBJECT_LINKS_H



/* Exact access views shared across registered binary consumers. */
/* Two bytes immediately before an object; bit 0x8000 marks retirement, preserving [-1] stride. */
/* Two-byte view of the flags before an object payload, initialized by allocate_list_node.
 * Effect completion callbacks set bit 0x8000; [-1] addresses these preceding bytes. */
typedef struct ObjectRetirementFlags {
    unsigned short flags; /* object flags immediately before the payload; 0x8000 marks retirement */
} ObjectRetirementFlags;

/* Two-byte object completion flags immediately before an effect payload.
 * This is an interior prefix view; [-1] must retain its two-byte stride. */
/* Two-byte view of the flags before an object payload, initialized by allocate_list_node.
 * Effect completion callbacks set bit 0x8000; [-1] addresses these preceding bytes. */
typedef struct ObjectStatusPrefix16 {
    unsigned short flags; /* object completion flags immediately before the payload; 0x8000 marks completion */
} ObjectStatusPrefix16;

/* Byte-pointer backlink in the 0x14 bytes before the actor working record. */
/* Byte-pointer form of the sprite-link slice 0x14 bytes before actor work.
 * allocate_list_node supplies this header word; targeted actor actions follow it to the sprite tile. */

#endif
