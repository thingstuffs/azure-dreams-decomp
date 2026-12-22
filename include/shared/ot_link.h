#ifndef SHARED_OT_LINK_H
#define SHARED_OT_LINK_H

/* Ordering-table links through explicit address and tag masks, shaped like getaddr, setaddr and addPrim of
 * PsyQ's libgpu, with the masks held in locals because the original keeps them in registers across loops.
 * OT_SETADDR(p, OT_GETADDR(ot, m), t, m) masks the address twice, exactly as setaddr(p, getaddr(ot)) expands.
 * The second AND is folded by the compiler. */
#define OT_GETADDR(p, amask)            (*(u32 *)(p) & (amask))
#define OT_SETADDR(p, a, tmask, amask)  (*(u32 *)(p) = (*(u32 *)(p) & (tmask)) | ((u32)(a) & (amask)))

#endif
