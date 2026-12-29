/* The Next's names for the C on this computer. Nothing here does anything. */
#ifndef HOST_ZXN_H
#define HOST_ZXN_H
#define ZXN_NEXTREG(r, v) ((void)0)
#define ZXN_NEXTREGA(r, v) ((void)(v))
#define ZXN_READ_REG(r) 0
extern unsigned char host_port;
#define IO_SPRITE_SLOT host_port
#define IO_SPRITE_ATTRIBUTE host_port
#define IO_SPRITE_PATTERN host_port
#define RPC_SELECT_TILEMAP_PALETTE_0 0x30
#define RPC_SELECT_SPRITES_PALETTE_0 0x20
#endif
