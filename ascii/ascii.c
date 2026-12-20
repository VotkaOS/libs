/* ascii.c - edit the VotkaOS ASCII banner from inside the system.
 *
 *   ascii                 show the current banner
 *   ascii set TEXT [C]    build a banner from TEXT (A-Z, max 12 letters)
 *                         using fill character C (default #)
 *   ascii edit            edit the banner line by line
 *
 * The banner is stored in /etc/ascii.txt. The kernel prints that file
 * at boot (if it exists), so changes stay after a reboot.
 *
 * Build:  ./vkl-build.sh examples/ascii.c
 */
#include "vkl.h"

VKL_PLUGIN("ascii", VK_VER(1, 0, 0), VK_VER(0, 4, 1), "edit the ASCII banner");

#define BANNER "/etc/ascii.txt"

/* 5x5 font, A-Z. Each row is 5 bits, the highest bit is the left pixel. */
static const unsigned char FONT[26][5] = {
    {0x0E,0x11,0x1F,0x11,0x11}, {0x1E,0x11,0x1E,0x11,0x1E},
    {0x0F,0x10,0x10,0x10,0x0F}, {0x1E,0x11,0x11,0x11,0x1E},
    {0x1F,0x10,0x1E,0x10,0x1F}, {0x1F,0x10,0x1E,0x10,0x10},
    {0x0F,0x10,0x13,0x11,0x0F}, {0x11,0x11,0x1F,0x11,0x11},
    {0x1F,0x04,0x04,0x04,0x1F}, {0x07,0x02,0x02,0x12,0x0C},
    {0x11,0x12,0x1C,0x12,0x11}, {0x10,0x10,0x10,0x10,0x1F},
    {0x11,0x1B,0x15,0x11,0x11}, {0x11,0x19,0x15,0x13,0x11},
    {0x0E,0x11,0x11,0x11,0x0E}, {0x1E,0x11,0x1E,0x10,0x10},
    {0x0E,0x11,0x15,0x12,0x0D}, {0x1E,0x11,0x1E,0x12,0x11},
    {0x0F,0x10,0x0E,0x01,0x1E}, {0x1F,0x04,0x04,0x04,0x04},
    {0x11,0x11,0x11,0x11,0x0E}, {0x11,0x11,0x11,0x0A,0x04},
    {0x11,0x11,0x15,0x1B,0x11}, {0x11,0x0A,0x04,0x0A,0x11},
    {0x11,0x0A,0x04,0x04,0x04}, {0x1F,0x02,0x04,0x08,0x1F}
};

static const struct vk_api *V;
static char buf[2048], tmp[2048], in[80], num[8];
static char a1[16], a2[16], a3[4];

static void cp(char *dst, const char *src, int max) {
    int i = 0;
    while (src && src[i] && i < max - 1) { dst[i] = src[i]; i++; }
    dst[i] = 0;
}

static int load(void) {
    int n = V->fread(BANNER, buf, sizeof(buf) - 1);
    if (n < 0) { buf[0] = 0; n = 0; }
    return n;
}

static int save(void) {
    if (V->fwrite(BANNER, buf, vk_strlen(buf), 0) != 0) {
        V->print("error: cannot write " BANNER " (does /etc exist?)\n");
        return -1;
    }
    V->print("saved.\n");
    return 0;
}

static void show(void) {
    if (load() == 0) V->print("(no banner yet, try: ascii set VOTKAOS)\n");
    else V->print(buf);
}

static void gen(const char *t, char fill) {
    int r, i, b, k, o = 0;
    for (r = 0; r < 5; r++) {
        for (i = 0; t[i] && i < 12; i++) {
            int ch = t[i];
            if (ch >= 'a' && ch <= 'z') ch -= 32;
            k = (ch >= 'A' && ch <= 'Z') ? ch - 'A' : -1;
            for (b = 4; b >= 0; b--)
                buf[o++] = (k >= 0 && ((FONT[k][r] >> b) & 1)) ? fill : ' ';
            buf[o++] = ' ';
        }
        buf[o++] = '\n';
    }
    buf[o] = 0;
}

static void edit(void) {
    int i, ln, cur, o, n;
    load();
    for (;;) {
        V->print("\n");
        n = 1; i = 0;
        V->printn(n); V->print(": ");
        while (buf[i]) {
            V->putc(buf[i]);
            if (buf[i] == '\n' && buf[i + 1]) { n++; V->printn(n); V->print(": "); }
            i++;
        }
        V->print("\n");
        V->ask("Line number 1-16 (0 = save and exit): ", num, sizeof(num), 0);
        ln = vk_atoi(num);
        if (ln <= 0 || ln > 16) break;
        V->ask("New text: ", in, sizeof(in), 0);

        o = 0; i = 0; cur = 1;
        while (cur < ln) {                      /* lines before */
            while (buf[i] && buf[i] != '\n') tmp[o++] = buf[i++];
            if (buf[i] == '\n') i++;
            tmp[o++] = '\n'; cur++;
        }
        for (n = 0; in[n]; n++) tmp[o++] = in[n]; /* new line */
        tmp[o++] = '\n';
        while (buf[i] && buf[i] != '\n') i++;   /* skip old line */
        if (buf[i] == '\n') i++;
        while (buf[i]) tmp[o++] = buf[i++];     /* the rest */
        tmp[o] = 0;
        for (i = 0; (buf[i] = tmp[i]); i++) {}
    }
    save();
}

int vkl_main(const struct vk_api *vk, int argc, char **argv) {
    V = vk;
    /* copy argv first: its memory belongs to the shell */
    cp(a1, argc > 1 ? argv[1] : "", sizeof(a1));
    cp(a2, argc > 2 ? argv[2] : "", sizeof(a2));
    cp(a3, argc > 3 ? argv[3] : "", sizeof(a3));

    if (a1[0] == 0) { show(); return 0; }
    if (vk_streq(a1, "set")) {
        if (a2[0] == 0) { V->print("usage: ascii set TEXT [C]\n"); return 1; }
        gen(a2, a3[0] ? a3[0] : '#');
        V->print(buf);
        return save();
    }
    if (vk_streq(a1, "edit")) { edit(); return 0; }
    V->print("usage: ascii | ascii set TEXT [C] | ascii edit\n");
    return 1;
}
