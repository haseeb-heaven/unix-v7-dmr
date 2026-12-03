#include <stdio.h>

main()
{
    int x, y, i, started;

    openpl();
    erase();
    space(-350, -250, 350, 250);

    /* 1. Coordinate Grid & Principal Axes */
    line(-340, 0, 340, 0);
    line(0, -240, 0, 240);

    /* Tick marks along X and Y axes */
    for (i = -300; i <= 300; i += 50) {
        if (i != 0) {
            line(i, -6, i, 6);
            line(-6, i, 6, i);
        }
    }

    /* 2. Diagonal Asymptotes (y = x and y = -x) */
    for (i = -220; i <= 220; i += 20) {
        line(i, i, i + 8, i + 8);
        line(i, -i, i + 8, -(i + 8));
    }

    /* 3. Rectangular Hyperbola: y = 8000 / x (Left Branch: x < 0) */
    started = 0;
    for (x = -320; x <= -35; x += 5) {
        y = 8000 / x;
        if (y >= -230 && y <= 230) {
            if (!started) { move(x, y); started = 1; }
            else cont(x, y);
        }
    }

    /* 4. Rectangular Hyperbola: y = 8000 / x (Right Branch: x > 0) */
    started = 0;
    for (x = 35; x <= 320; x += 5) {
        y = 8000 / x;
        if (y >= -230 && y <= 230) {
            if (!started) { move(x, y); started = 1; }
            else cont(x, y);
        }
    }

    /* 5. Conjugate Hyperbola Branch: y = -8000 / x (Quadrants II & IV) */
    started = 0;
    for (x = -320; x <= -35; x += 5) {
        y = -8000 / x;
        if (y >= -230 && y <= 230) {
            if (!started) { move(x, y); started = 1; }
            else cont(x, y);
        }
    }
    started = 0;
    for (x = 35; x <= 320; x += 5) {
        y = -8000 / x;
        if (y >= -230 && y <= 230) {
            if (!started) { move(x, y); started = 1; }
            else cont(x, y);
        }
    }

    /* 6. Overlay Parabola: y = (x * x) / 180 - 200 */
    started = 0;
    for (x = -270; x <= 270; x += 10) {
        y = (int)(((long)x * x) / 180L) - 200;
        if (y >= -230 && y <= 230) {
            if (!started) { move(x, y); started = 1; }
            else cont(x, y);
        }
    }

    /* Mark Foci & Labels */
    circle(126, 126, 8);
    circle(-126, -126, 8);
    move(-330, 232);
    label("1979 Bell Labs libplot: Hyperbola (xy=+-k) + Parabola + Asymptotes");
    closepl();
    return 0;
}

// Run with this 
// cc curves.c -lplot -o curves && ./curves | plot -Tdumb
