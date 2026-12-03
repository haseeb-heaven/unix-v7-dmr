#include <stdio.h>
#include <signal.h>

int stab[64] = {
    0, 100, 200, 297, 392, 483, 569, 650,
    724, 792, 851, 903, 946, 980, 1004, 1019,
    1024, 1019, 1004, 980, 946, 903, 851, 792,
    724, 650, 569, 483, 392, 297, 200, 100,
    0, -100, -200, -297, -392, -483, -569, -650,
    -724, -792, -851, -903, -946, -980, -1004, -1019,
    -1024, -1019, -1004, -980, -946, -903, -851, -792,
    -724, -650, -569, -483, -392, -297, -200, -100
};

int isin(a) int a; { return stab[a & 63]; }
int icos(a) int a; { return stab[(a + 16) & 63]; }

int catmull(p0, p1, p2, p3, t)
int p0, p1, p2, p3, t;
{
    long t2, t3, a, b, c, d;
    t2 = (long)t * t;
    t3 = t2 * t;
    a = -p0 + 3L * p1 - 3L * p2 + p3;
    b = 2L * p0 - 5L * p1 + 4L * p2 - p3;
    c = -p0 + p2;
    d = 2L * p1;
    return (int)((a * t3 + b * t2 * 8L + c * t * 64L + d * 512L) >> 10);
}

stop()
{
    printf("\033[?25h\033[23;1H\n");
    exit(0);
}

main()
{
    char g[17][49], color[17][49], liss[17][25];
    int ctrl[9], ysub[48], env[48];
    int r, c, k, seg, t, sy, row, half, prev_r, lx, ly, ph, wait;
    char *trail;

    trail = ".,:+*#@";
    signal(SIGINT, stop);
    printf("\033[2J\033[?25l");
    ph = 0;

    for (;;) {
        /* 1. Initialize Scope Graticule (Left: 48 cols) & X-Y Scope (Right: 24 cols) */
        for (r = 0; r < 17; r++) {
            for (c = 0; c < 48; c++) {
                g[r][c] = (r == 8) ? '-' : ((c % 12 == 0) ? ':' : ' ');
                color[r][c] = 0;
            }
            g[r][48] = '\0';
            for (c = 0; c < 24; c++)
                liss[r][c] = (r == 8 && c == 12) ? '+' : ((r == 8) ? '-' : (c == 12 ? '|' : ' '));
            liss[r][24] = '\0';
        }

        /* 2. Sample 9 Damped Harmonic Knots & Evaluate Cubic Catmull-Rom Spline */
        for (k = 0; k < 9; k++) {
            long damp;
            damp = 9 - k;
            ctrl[k] = (int)((((long)isin(k * 10 + ph) * 3L
                + (long)icos(k * 21 - ph * 2)) * damp) / 36L);
        }

        for (c = 0; c < 48; c++) {
            seg = c / 8;
            t = c % 8;
            if (seg > 5) seg = 5;
            sy = catmull(ctrl[seg], ctrl[seg + 1], ctrl[seg + 2], ctrl[seg + 3], t);
            ysub[c] = 17 - ((sy * 15) / 1024);
            if (ysub[c] < 0) ysub[c] = 0;
            if (ysub[c] > 33) ysub[c] = 33;

            /* Exponential Decay Envelope (Channel B) */
            env[c] = ((48 - c) * 7) / 48;
            if (8 - env[c] >= 0 && g[8 - env[c]][c] == ' ') {
                g[8 - env[c]][c] = '.';
                color[8 - env[c]][c] = 2;
            }
            if (8 + env[c] < 17 && g[8 + env[c]][c] == ' ') {
                g[8 + env[c]][c] = '.';
                color[8 + env[c]][c] = 2;
            }
        }

        /* 3. Sub-Cell Anti-Aliased Spline Rasterizer (Channel A) */
        for (c = 1; c < 48; c++) {
            row = ysub[c] / 2;
            half = ysub[c] % 2;
            prev_r = ysub[c - 1] / 2;

            if (row < prev_r) {
                for (r = prev_r; r >= row; r--) {
                    g[r][c] = (r == row) ? (half ? '.' : '\'') : '/';
                    color[r][c] = 1;
                }
            } else if (row > prev_r) {
                for (r = prev_r; r <= row; r++) {
                    g[r][c] = (r == row) ? (half ? ',' : '-') : '\\';
                    color[r][c] = 1;
                }
            } else {
                g[row][c] = half ? '_' : '-';
                color[row][c] = 1;
            }
        }

        /* 4. Parametric 3:2 Lissajous Phase Orbit with 28-Step Phosphor Persistence */
        for (k = 0; k < 28; k++) {
            int ang;
            ang = ph - (27 - k) * 2;
            lx = 12 + (isin(ang * 3 + ph) * 10) / 1024;
            ly = 8 - (isin(ang * 2) * 7) / 1024;
            if (lx >= 0 && lx < 24 && ly >= 0 && ly < 17)
                liss[ly][lx] = trail[k / 4];
        }

        /* 5. Composite Dual-Viewport Frame Render */
        printf("\033[H\033[1;37m1979 BELL LABS PDP-11/70 DUAL SCOPE | SPLINE + ENVELOPE   | LISSAJOUS X-Y\033[0m\n");
        for (r = 0; r < 17; r++) {
            printf("%2d |", 8 - r);
            for (c = 0; c < 48; c++) {
                if (color[r][c] == 1) printf("\033[1;36m%c\033[0m", g[r][c]);
                else if (color[r][c] == 2) printf("\033[33m%c\033[0m", g[r][c]);
                else putchar(g[r][c]);
            }
            printf("| \033[1;32m%s\033[0m\n", liss[r]);
        }
        printf("   +------------------------------------------------+ +------------------------+\n");

        ph = (ph + 1) & 63;
        for (wait = 0; wait < 2200; wait++) ;
    }
}
