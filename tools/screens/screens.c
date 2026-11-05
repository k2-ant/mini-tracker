/* tools/screens — render Mini Tracker screens to PNGs on the host (macOS/Linux),
 * so layout changes can be checked without a device. Includes gui.c directly
 * (its main is renamed) and calls the draw_* functions against a tracker DB.
 *
 *   make screens DB=sample-data/tracker.sqlite OUT=/tmp/mt-screens
 *
 * Copies the DB first; never writes to the one you pass. Box art paths point at
 * the device, so covers render as "no art" placeholders. */
#define main gui_main
#include "../../src/gui.c"
#undef main

int input_press_code = -1, input_press_btn = 0;
FILE *input_log = NULL;
int input_open(void) { return -1; }
void input_close(int fd) { (void)fd; }
int input_get(int fd, int timeout_ms) { (void)fd; (void)timeout_ms; return PAD_NONE; }

static Gfx G; static uint32_t *fbscratch; static const char *OUT;
static void shot(const char *name) {
    char p[600]; snprintf(p, sizeof p, "%s/%s-%s.png", OUT, name, g_bigtext ? "large" : "normal");
    if (!png_write(p, &G)) fprintf(stderr, "write failed: %s\n", p);
}

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: screens <tracker.sqlite> <outdir> [w h]\n"); return 2; }
    OUT = argv[2];
    char cp[600]; snprintf(cp, sizeof cp, "%s/_db_copy.sqlite", OUT);
    { FILE *a = fopen(argv[1], "rb"), *b = fopen(cp, "wb"); if (!a || !b) { perror("db copy"); return 1; }
      char buf[65536]; size_t n; while ((n = fread(buf, 1, sizeof buf, a)) > 0) fwrite(buf, 1, n, b);
      fclose(a); fclose(b); }
    Tracker t; if (trk_open(&t, cp) != 0) return 1;
    g_now = (long)time(NULL);
    load(&t); load_status_names(&t);
    G.w = argc >= 5 ? atoi(argv[3]) : 640; G.h = argc >= 5 ? atoi(argv[4]) : 480;
    G.line_bytes = G.w * 4;
    G.back = calloc((size_t)G.w * G.h, 4); fbscratch = calloc((size_t)G.w * G.h, 4);
    G.fbmem = (uint8_t *)fbscratch;
    g_scrw = G.w; g_scrh = G.h;
    apply_theme();
    /* demo custom statuses so the layouts with 8 statuses get exercised */
    snprintf(g_stname[ST_CUSTOM], sizeof g_stname[0], "Wishlist");
    snprintf(g_stname[ST_CUSTOM + 1], sizeof g_stname[0], "On Hold");
    snprintf(g_stname[ST_CUSTOM + 2], sizeof g_stname[0], "Replaying it");
    snprintf(g_stname[ST_CUSTOM + 3], sizeof g_stname[0], "Co-op w/ Sam");
    int beaten = -1, backlog = -1;
    for (int i = 0; i < ngames; i++) {
        if (games[i].hidden) continue;
        if (beaten < 0 && games[i].status == ST_BEATEN) beaten = i;
        if (backlog < 0 && games[i].status == ST_BACKLOG && strlen(games[i].name) > 20) backlog = i;
    }
    if (backlog < 0) backlog = 0;
    if (beaten >= 0 && !games[beaten].rating) games[beaten].rating = 5;
    games[backlog].status = ST_CUSTOM + 1;          /* show a custom status in the list */
    build_thumbs();
    for (int big = 0; big < 2; big++) {
        g_bigtext = big; apply_text_size();
        draw_home(&G, 0, 0); shot("01-home");
        g_onbanner = 1; draw_home(&G, 0, 0); shot("02-home-banner"); g_onbanner = 0;
        build_view(-1); draw_list(&G, -1, 0, 0); shot("03-list-all");
        if (ncons) { build_view(0); draw_list(&G, 0, 0, 0); shot("04-list-console"); }
        build_view(-1); draw_grid(&G, -1, 0, 0); shot("05-grid");
        draw_detail(&G, &games[backlog], 1); shot("06-detail-custom");
        if (beaten >= 0) { draw_detail(&G, &games[beaten], 2); shot("07-detail-beaten"); }
        draw_home(&G, 0, 0); g_settop = 0; draw_settings(&G, 0); shot("08-settings-top");
        draw_home(&G, 0, 0); draw_settings(&G, N_SETTINGS - 1); shot("09-settings-bottom");
        draw_status_editor(&G, 5, ""); shot("10-status-editor");
        draw_osk(&G, "Rename status", "Wishl", ST_NAME_MAX, 1, 2, 1); shot("11-keyboard");
        draw_overview(&G, -1); shot("12-overview");
        draw_stats(&G, -1, 1); shot("13-tierlist");
        draw_surprise(&G, backlog); shot("14-roll");
        draw_home(&G, 0, 0); draw_help(&G); shot("15-help");
        draw_home(&G, 0, 0); draw_about(&G); shot("16-about");
        draw_home(&G, 0, 0); draw_favsync_confirm(&G, 3, 2); shot("17-favsync");
        draw_launching(&G, games[backlog].name); shot("18-launching");
    }
    trk_close(&t);
    printf("wrote screens to %s\n", OUT);
    return 0;
}
