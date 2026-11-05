/* Host-only shim for tools/screens. */
#ifndef SHIM_LINUX_KD_H
#define SHIM_LINUX_KD_H
#define KDGKBMODE 0x4B44
#define KDSKBMODE 0x4B45
#define KDSETMODE 0x4B3A
#define K_OFF 0x04
#define KD_GRAPHICS 0x01
#define KD_TEXT 0x00
#endif
