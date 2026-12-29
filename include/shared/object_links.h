#ifndef SHARED_OBJECT_LINKS_H
#define SHARED_OBJECT_LINKS_H



/* Two-byte view of the flags before an object payload, initialized by allocate_list_node.
 * Effect completion callbacks set bit 0x8000; [-1] addresses these preceding bytes. */
typedef struct ObjectRetirementFlags {
    unsigned short flags;
} ObjectRetirementFlags;

#endif
