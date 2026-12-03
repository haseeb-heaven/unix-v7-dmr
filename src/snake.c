#include <stdio.h>
#include <signal.h>
#include <sgtty.h>

#define W 40
#define H 18
#define MAXLEN 200

struct sgttyb orig_tty, raw_tty;
int sx[MAXLEN], sy[MAXLEN], slen;
int dx, dy, fx, fy, score, alive;
long seed;

int rnd(m)
int m;
{
    seed = seed * 1103515245L + 12345L;
    return ((int)(seed >> 16) & 077777) % m;
}

tick()
{
    signal(SIGALRM, tick);
}

cleanup()
{
    stty(0, &orig_tty);
    printf("\033[?25h\033[%d;1H\nGame Over! Final Score: %d\n", H + 4, score);
    exit(0);
}

spawn_food()
{
    int i, ok;
    while (1) {
        fx = rnd(W - 2) + 1;
        fy = rnd(H - 2) + 1;
        ok = 1;
        for (i = 0; i < slen; i++)
            if (sx[i] == fx && sy[i] == fy) ok = 0;
        if (ok) return;
    }
}

draw()
{
    int x, y, i;
    char grid[H][W + 1];
    for (y = 0; y < H; y++) {
        for (x = 0; x < W; x++)
            grid[y][x] = (y == 0 || y == H - 1 || x == 0 || x == W - 1) ? '#' : ' ';
        grid[y][W] = '\0';
    }
    grid[fy][fx] = '*';
    for (i = 1; i < slen; i++) grid[sy[i]][sx[i]] = 'o';
    grid[sy[0]][sx[0]] = '@';
    printf("\033[H1979 UNIX V7 SNAKE | Score: %d | WASD/HJKL, Q=Quit\n", score);
    for (y = 0; y < H; y++) printf("%s\n", grid[y]);
}

main()
{
    char ch;
    int i, nx, ny;
    long t;
    time(&t);
    seed = t;
    gtty(0, &orig_tty);
    raw_tty = orig_tty;
    raw_tty.sg_flags |= CBREAK;
    raw_tty.sg_flags &= ~ECHO;
    stty(0, &raw_tty);
    signal(SIGINT, cleanup);
    signal(SIGALRM, tick);
    slen = 4; dx = 1; dy = 0; score = 0; alive = 1;
    for (i = 0; i < slen; i++) { sx[i] = 10 - i; sy[i] = 9; }
    spawn_food();
    printf("\033[2J\033[?25l");
    while (alive) {
        draw();
        alarm(1);
        if (read(0, &ch, 1) == 1) {
            alarm(0);
            if ((ch == 'w' || ch == 'k') && dy != 1) { dx = 0; dy = -1; }
            else if ((ch == 's' || ch == 'j') && dy != -1) { dx = 0; dy = 1; }
            else if ((ch == 'a' || ch == 'h') && dx != 1) { dx = -1; dy = 0; }
            else if ((ch == 'd' || ch == 'l') && dx != -1) { dx = 1; dy = 0; }
            else if (ch == 'q' || ch == 'Q') break;
        }
        nx = sx[0] + dx; ny = sy[0] + dy;
        if (nx <= 0 || nx >= W - 1 || ny <= 0 || ny >= H - 1) break;
        for (i = 0; i < slen; i++) if (sx[i] == nx && sy[i] == ny) alive = 0;
        if (!alive) break;
        if (nx == fx && ny == fy) {
            score += 10;
            if (slen < MAXLEN) slen++;
            spawn_food();
        }
        for (i = slen - 1; i > 0; i--) { sx[i] = sx[i - 1]; sy[i] = sy[i - 1]; }
        sx[0] = nx; sy[0] = ny;
    }
    cleanup();
}
