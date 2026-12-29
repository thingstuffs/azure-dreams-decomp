#ifndef DUNGEON_OVL_D54C_H
#define DUNGEON_OVL_D54C_H
#include "common.h"
#include "shared/resident_resources.h"
#include "sdk/memory.h"
#include "engine/resource.h"
#include "shared/resource_descriptor_table_data.h"
#include "engine/scene/command_words.h"
extern s32 func_8008AC84(s32);
void copy_words_backward_from_offset(u8 *dest_addr, u8 *src_addr, s32 byte_count);
s32 sum_resource_bytes(s32 entry_count);
void shift_resource_entries_and_data(s32 count, s32 data_offset);
void move_resource_to_front(s32 entry_index);

/* What find_resource_index_by_key returns. */
enum ResourceLookupBits {
    RESOURCE_INDEX_FRONT = 0, /* At the front of the cache nothing is to be moved */
    /* Mask off the miss flag to recover the number of cached entries before making room for a new one */
    RESOURCE_INDEX_MASK = 0x7FFFFFFF,
    /* The high bit marks a cache miss while the remaining bits keep the end index */
    RESOURCE_INDEX_MISS_FLAG = 0x80000000,
};

/* The cache buffer size limits allocations and the scratch copy used to reorder entries. */
enum ResourceCacheSize {
    RESOURCE_CACHE_MAX_BEFORE_RESET = 0x7FFF, /* An allocation above this size discards all preceding cache entries */
    /* Reserve space for a full cache copy and count free bytes against the same capacity */
    RESOURCE_CACHE_BYTES = 0x8000,
};

/* The fields of PackedResourceEntry.packed_key. */
enum PackedResourceBits {
    RESOURCE_BANK_VALUE_MASK = 1, /* The resource lookup reads the bank as zero or one after shifting the key */
    /* Shift the masked seven-bit ID down from bit 16 to match the resource and cache its ID */
    RESOURCE_ID_SHIFT = 16,
    RESOURCE_BANK_SHIFT = 23, /* The bank: one bit */
    RESOURCE_GROUP_SHIFT = 24, /* The six bits starting at bit 24 select the resource group */
    RESOURCE_ID_MASK = 0x7F0000, /* Select bits 16 through 22 for the resource ID in descriptor and cache lookups */
    /* Isolate bits 24 through 29 to identify the resource group before shifting it down */
    RESOURCE_GROUP_MASK = 0x3F000000,
};

#endif
