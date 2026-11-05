/* Host-only shim so src/gfx.c compiles on macOS for tools/screens (never used at runtime). */
#ifndef SHIM_LINUX_FB_H
#define SHIM_LINUX_FB_H
struct fb_var_screeninfo { unsigned xres, yres, xres_virtual, yres_virtual, bits_per_pixel; };
struct fb_fix_screeninfo { unsigned line_length; unsigned long smem_len; };
#define FBIOGET_VSCREENINFO 0x4600
#define FBIOGET_FSCREENINFO 0x4602
#endif
