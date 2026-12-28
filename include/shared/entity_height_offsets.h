#ifndef SHARED_ENTITY_HEIGHT_OFFSETS_H
#define SHARED_ENTITY_HEIGHT_OFFSETS_H
/* Unsigned height offsets indexed by the entity byte at +0x13. Consumers add
 * or subtract the value (or its half) from z, including 16.16 coordinates.
 * That byte is the species of the actor; the length of the table is not known here. */
typedef unsigned char EntityHeightOffset;
extern EntityHeightOffset entity_height_offsets[];

/* The Town actor selects one of three resident sprite sources by height band. */
typedef struct HeightBandValues {
    void *sources[3];
} HeightBandValues;

#endif
