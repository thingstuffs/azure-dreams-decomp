#ifndef TOWN_DEVKIT_PAGE_TRACE_METHODS_DATA_H
#define TOWN_DEVKIT_PAGE_TRACE_METHODS_DATA_H

#include "common.h"

/* Callback table in the KSEG1-linked town devkit image. */
typedef struct {
    u8 pad64[0x64];
    void (*print)(char *format, char *name, s32 value);
    u8 pad68[4];
    void (*flush)(s32 mode);
    void (*callback70)(s32);
} DevkitPageTraceMethods;

extern DevkitPageTraceMethods *devkit_page_trace_methods;

extern u8 D_807028B0[];
extern u8 D_807028BC[];
extern u8 D_807028C4[];
extern u8 D_807028D4[];
extern u8 D_807028E8[];
extern u8 D_A0700150[];
extern u8 D_A0700158[];
extern u8 D_A0700168[];
extern u8 D_A070017C[];
typedef struct {
    s32 value;
    u8 pad04[8];
} IntGlobal;

typedef struct {
    u8 v[4];
} ValueList;

extern IntGlobal D_807030A8;
extern ValueList D_A0700100[4];

#endif
