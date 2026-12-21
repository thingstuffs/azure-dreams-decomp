#ifndef SHARED_TOWN_LOOKUP_DATA_H
#define SHARED_TOWN_LOOKUP_DATA_H

/* A lookup copies four IDs at once. List readers stop at the first zero. */
typedef struct {
    unsigned char ids[4];
} TownLookupList;

/* These entry addresses are passed to the town lookup routines. Caller code
 * does not establish their allocation extents or internal field layout. */
extern unsigned char level_10_fallback_entries;
extern unsigned char level_20_fallback_entries;
extern unsigned char level_30_fallback_entries;

#endif
