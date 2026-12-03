/*
 * DOOM-79: compact first-person ASCII shooter for PDP-11/70 + UNIX V7.
 * K&R C style; fixed-point math; no floating point, malloc, curses or ANSI C.
 * Terminal: 80x24 (VT100-compatible control sequences; monochrome fallback).
 * Build on V7: cc -O doom79_v7.c -o doom79
 */
#include <stdio.h>
#include <signal.h>
#include <sgtty.h>
#include <sys/types.h>

extern int read();

#define MW 16
#define MH 16
#define SW 64
#define SH 17
#define EN 6
#define IT 8
#define ONE 1024
#define MAXR 30

struct sgttyb oldtty, newtty;
int tty_saved;
int px, py, angle;
int health, armor, ammo, shells, kills, weapon, flash, tickno;
int ex[EN], ey[EN], ehp[EN], etype[EN], estate[EN];
int ox[IT], oy[IT], otype[IT], alive[IT];
int zbuf[SW];
char world[MH][MW+1] = {
 "################",
 "#......#.......#",
 "#......#.......#",
 "#..##..D..##...#",
 "#..#.......#...#",
 "#..#..##...#...#",
 "#.....##.......#",
 "###D########...#",
 "#..............#",
 "#..####..####..#",
 "#..#..........D#",
 "#..#..##..##...#",
 "#.....##.......#",
 "#..D...........#",
 "#..............#",
 "################"
};
int sintab[64] = {
 0,100,200,297,392,483,569,650,724,792,851,903,946,980,1004,1019,
 1024,1019,1004,980,946,903,851,792,724,650,569,483,392,297,200,100,
 0,-100,-200,-297,-392,-483,-569,-650,-724,-792,-851,-903,-946,-980,-1004,-1019,
 -1024,-1019,-1004,-980,-946,-903,-851,-792,-724,-650,-569,-483,-392,-297,-200,-100
};
char *density = "$@B%8&WM#*oahkbdpqwmZO0QLCJUYXzcvunxrjft/\\|()1{}[]?-_+~<>i!lI;:,. ";

int sn(a) int a; { return sintab[a & 63]; }
int cs(a) int a; { return sintab[(a + 16) & 63]; }

int inside(x,y)
int x,y;
{
    if (x < 0 || x >= MW || y < 0 || y >= MH) return 0;
    return 1;
}

int blocked(x,y)
int x,y;
{
    if (!inside(x,y)) return 1;
    return world[y][x] == '#' || world[y][x] == 'D';
}

tick()
{
    signal(SIGALRM,tick);
}

restore()
{
    if (tty_saved) stty(0, &oldtty);
    printf("\033[0m\033[?25h\033[H\nDOOM-79 stopped.\n");
    fflush(stdout);
}

quit()
{
    restore();
    exit(0);
}

/* Render one low-resolution frame.  Each ray uses integer arithmetic. */
render()
{
    char frame[SH][SW+1];
    char ink[SH][SW];
    int x,y,r,a,dist,wx,wy,h,top,bot,shade;
    int i,dx,dy,forward,side,sx,sh,sw,eyy,exx;
    char c;

    for (y=0; y<SH; y++) {
        for (x=0; x<SW; x++) {
            if (y < SH/2) {
                frame[y][x] = (y < 2) ? '.' : ' ';
                ink[y][x] = 36;
            } else {
                frame[y][x] = (y % 3 == 0) ? ':' : '.';
                ink[y][x] = 34;
            }
        }
        frame[y][SW] = 0;
    }

    for (x=0; x<SW; x++) {
        a = (angle - 16 + (x * 32 / SW)) & 63;
        dist = MAXR;
        for (r=1; r<MAXR; r++) {
            wx = (px + cs(a) * r / 4) / ONE;
            wy = (py + sn(a) * r / 4) / ONE;
            if (blocked(wx,wy)) { dist = r; break; }
        }
        zbuf[x] = dist;
        h = (SH * 7) / (dist + 1);
        if (h > SH) h = SH;
        top = (SH-h)/2;
        bot = top+h;
        shade = dist * 2;
        if (shade > 63) shade = 63;
        c = density[shade];
        if (dist < 4) c = '#';
        for (y=top; y<bot; y++) {
            frame[y][x] = c;
            ink[y][x] = (dist < 5) ? 33 : ((dist < 12) ? 37 : 90);
        }
    }

    /* Enemies: large, colored ASCII demon billboards, clipped by wall depth. */
    for (i=0; i<EN; i++) {
        static char *demon[7] = {
            " /^^^\\\\ ",
            "/(@ @)\\\\",
            "|  W  |",
            "| /#\\\\ |",
            " \\###/ ",
            "  / \\\\  ",
            " /   \\\\ "
        };
        if (ehp[i] <= 0) continue;
        dx = ex[i]-px; dy = ey[i]-py;
        forward = (int)(((long)dx*cs(angle) + (long)dy*sn(angle))/ONE);
        side = (int)((-(long)dx*sn(angle) + (long)dy*cs(angle))/ONE);
        if (forward <= ONE/2) continue;
        sx = SW/2 + (int)(((long)side * 18) / (forward + ONE));
        sh = (SH*7) / (forward/ONE + 2);
        if (sh > SH-1) sh = SH-1;
        if (sh < 3) sh = 3;
        sw = sh/2;
        top = (SH-sh)/2;
        for (exx=sx-sw; exx<=sx+sw; exx++) {
            if (exx < 0 || exx >= SW || forward/ONE > zbuf[exx]) continue;
            for (eyy=top; eyy<top+sh; eyy++) {
                int sr, sc;
                char ec;
                sr = ((eyy-top)*7)/sh;
                sc = ((exx-(sx-sw))*7)/(2*sw+1);
                if (sr < 0) sr=0;
                if (sr > 6) sr=6;
                if (sc < 0) sc=0;
                if (sc > 6) sc=6;
                ec = demon[sr][sc];
                if (ec != ' ' && eyy >= 0 && eyy < SH) {
                    frame[eyy][exx] = ec;
                    ink[eyy][exx] = (ehp[i] > 2) ? 31 : 91;
                }
            }
        }
    }

    /* Pickups and explosive barrels. */
    for (i=0; i<IT; i++) {
        if (!alive[i]) continue;
        dx = ox[i]-px; dy = oy[i]-py;
        forward = (int)(((long)dx*cs(angle) + (long)dy*sn(angle))/ONE);
        side = (int)((-(long)dx*sn(angle) + (long)dy*cs(angle))/ONE);
        if (forward <= 0) continue;
        sx = SW/2 + (int)(((long)side*18)/(forward+ONE));
        if (sx < 1 || sx >= SW-1) continue;
        if (forward/ONE > zbuf[sx]) continue;
        y = SH/2 + 3/(forward/ONE+1);
        if (y < 0 || y >= SH) continue;
        if (otype[i] == 3) {
            frame[y][sx-1]='('; frame[y][sx]='O'; frame[y][sx+1]=')';
            ink[y][sx-1]=33; ink[y][sx]=91; ink[y][sx+1]=33;
        } else if (otype[i] == 1) { frame[y][sx] = '+'; ink[y][sx]=32; }
        else if (otype[i] == 2) { frame[y][sx] = 'A'; ink[y][sx]=93; }
        else { frame[y][sx] = 'K'; ink[y][sx]=36; }
    }

    /* Crosshair and weapon sprite. */
    frame[SH/2][SW/2] = '+'; ink[SH/2][SW/2] = 97;
    if (weapon == 1) {
        frame[SH-3][SW/2] = '|'; frame[SH-2][SW/2] = '#'; frame[SH-1][SW/2] = '#';
    } else if (weapon == 2) {
        frame[SH-4][SW/2-1] = '|'; frame[SH-4][SW/2+1] = '|';
        frame[SH-3][SW/2-1] = '['; frame[SH-3][SW/2] = '='; frame[SH-3][SW/2+1] = ']';
        frame[SH-2][SW/2-2] = '/'; frame[SH-2][SW/2+2] = '\\';
        frame[SH-1][SW/2-2] = '/'; frame[SH-1][SW/2+2] = '\\';
    } else {
        frame[SH-3][SW/2-2] = '='; frame[SH-3][SW/2+2] = '=';
        frame[SH-2][SW/2-2] = '['; frame[SH-2][SW/2] = '@'; frame[SH-2][SW/2+2] = ']';
        frame[SH-1][SW/2-3] = '/'; frame[SH-1][SW/2+3] = '\\';
    }
    for (y=SH-4; y<SH; y++)
        for (x=SW/2-4; x<=SW/2+4; x++)
            if (frame[y][x] != ' ' && frame[y][x] != '.' && frame[y][x] != ':')
                ink[y][x] = 96;
    if (flash) {
        frame[SH-6][SW/2-2] = '*'; frame[SH-6][SW/2] = '*'; frame[SH-6][SW/2+2] = '*';
        ink[SH-6][SW/2-2] = 93; ink[SH-6][SW/2] = 97; ink[SH-6][SW/2+2] = 93;
        flash = 0;
    }

    printf("\033[H");
    for (y=0; y<SH; y++) printf("%s\n", frame[y]);
    printf("+----------------------------------------------------------------+");
    printf("\n HEALTH:%3d  ARMOR:%3d  BULLETS:%3d  SHELLS:%3d  KILLS:%d/%d\n",
        health,armor,ammo,shells,kills,EN);
    printf(" FACE:%s  WEAPON:%d  E1M1: HANGAR\n",
        health>70 ? "(^_^)" : (health>30 ? "(o_O)" : "(x_X)"),weapon);
    printf(" W/S move  A/D turn  ,/. strafe  E use  SPACE fire  1-3 weapon  M map  Q quit\n");
    fflush(stdout);
}

showmap()
{
    int x,y,i;
    char c;
    printf("\033[H\n             AUTOMAP - E1M1\n\n");
    for (y=0; y<MH; y++) {
        for (x=0; x<MW; x++) {
            if ((px/ONE)==x && (py/ONE)==y) putchar('@');
            else {
                c = world[y][x];
                for (i=0; i<EN; i++)
                    if (ehp[i]>0 && ex[i]/ONE==x && ey[i]/ONE==y) c='E';
                putchar(c);
            }
        }
        putchar('\n');
    }
    printf("\n@ YOU  E ENEMY  # WALL  D DOOR  Q RETURN\n");
    fflush(stdout);
}

use_door()
{
    int x,y;
    x = (px + cs(angle)*2)/ONE;
    y = (py + sn(angle)*2)/ONE;
    if (inside(x,y) && world[y][x]=='D') world[y][x]='.';
}

fire_weapon()
{
    int r,x,y,i,damage,cost;
    cost = weapon==3 ? 2 : 1;
    if (weapon==2) {
        if (shells < 1) return;
        shells--;
        damage=3;
    } else {
        if (ammo < cost) return;
        ammo -= cost;
        damage = weapon==3 ? 4 : 1;
    }
    flash=1;
    for (r=1; r<MAXR; r++) {
        x = (px + cs(angle)*r/4)/ONE;
        y = (py + sn(angle)*r/4)/ONE;
        if (blocked(x,y)) return;
        for (i=0; i<IT; i++) {
            if (alive[i] && otype[i]==3 && ox[i]/ONE==x && oy[i]/ONE==y) {
                alive[i]=0;
                /* Barrel blast damages nearby enemies. */
                for (cost=0; cost<EN; cost++)
                    if (ehp[cost]>0 && ((long)(ex[cost]-ox[i])*(ex[cost]-ox[i]) +
                        (long)(ey[cost]-oy[i])*(ey[cost]-oy[i])) < 4L*ONE*ONE) {
                        ehp[cost]-=3;
                        if (ehp[cost]<=0) kills++;
                    }
            }
        }
        for (i=0; i<EN; i++) {
            if (ehp[i]>0 && ex[i]/ONE==x && ey[i]/ONE==y) {
                ehp[i] -= damage;
                if (ehp[i] <= 0) kills++;
                return;
            }
        }
    }
}

move_enemies()
{
    int i,nx,ny,dx,dy;
    for (i=0; i<EN; i++) {
        if (ehp[i]<=0) continue;
        dx = px-ex[i]; dy = py-ey[i];
        if (dx > ONE/4) nx=ex[i]+ONE/8;
        else if (dx < -ONE/4) nx=ex[i]-ONE/8;
        else nx=ex[i];
        if (dy > ONE/4) ny=ey[i]+ONE/8;
        else if (dy < -ONE/4) ny=ey[i]-ONE/8;
        else ny=ey[i];
        if (!blocked(nx/ONE,ey[i]/ONE)) ex[i]=nx;
        if (!blocked(ex[i]/ONE,ny/ONE)) ey[i]=ny;
        if (ex[i]/ONE==px/ONE && ey[i]/ONE==py/ONE) {
            if (armor>0) { armor-=4; if (armor<0) armor=0; health-=3; }
            else health-=7;
            if (health<=0) { health=0; render(); printf("\n YOU DIED. PRESS Q.\n"); }
        }
    }
}

pickup()
{
    int i;
    for (i=0; i<IT; i++) {
        if (!alive[i] || otype[i]==3) continue;
        if (ox[i]/ONE==px/ONE && oy[i]/ONE==py/ONE) {
            alive[i]=0;
            if (otype[i]==1) { health+=25; if (health>100) health=100; }
            if (otype[i]==2) { ammo+=12; shells+=4; }
            if (otype[i]==0) { armor+=25; if (armor>100) armor=100; }
        }
    }
}

main()
{
    char key;
    int nx,ny,strafe;
    int i;

    if (gtty(0,&oldtty) == 0) {
        tty_saved=1;
        newtty=oldtty;
        newtty.sg_flags |= CBREAK;
        newtty.sg_flags &= ~ECHO;
        stty(0,&newtty);
    }
    signal(SIGINT,quit);
    signal(SIGTERM,quit);
    signal(SIGALRM,tick);

    px=2*ONE+ONE/2; py=2*ONE+ONE/2; angle=0;
    health=100; armor=50; ammo=40; shells=12; weapon=1;
    ex[0]=5*ONE+512; ey[0]=2*ONE+512; ehp[0]=1;
    ex[1]=12*ONE+512; ey[1]=2*ONE+512; ehp[1]=2;
    ex[2]=5*ONE+512; ey[2]=8*ONE+512; ehp[2]=2;
    ex[3]=12*ONE+512; ey[3]=9*ONE+512; ehp[3]=3;
    ex[4]=8*ONE+512; ey[4]=12*ONE+512; ehp[4]=2;
    ex[5]=2*ONE+512; ey[5]=13*ONE+512; ehp[5]=3;
    for (i=0; i<EN; i++) estate[i]=0;
    ox[0]=3*ONE+512; oy[0]=4*ONE+512; otype[0]=1; alive[0]=1;
    ox[1]=10*ONE+512; oy[1]=4*ONE+512; otype[1]=2; alive[1]=1;
    ox[2]=4*ONE+512; oy[2]=10*ONE+512; otype[2]=0; alive[2]=1;
    ox[3]=11*ONE+512; oy[3]=3*ONE+512; otype[3]=3; alive[3]=1;
    ox[4]=7*ONE+512; oy[4]=11*ONE+512; otype[4]=2; alive[4]=1;
    ox[5]=13*ONE+512; oy[5]=12*ONE+512; otype[5]=1; alive[5]=1;
    ox[6]=2*ONE+512; oy[6]=8*ONE+512; otype[6]=0; alive[6]=1;
    ox[7]=12*ONE+512; oy[7]=13*ONE+512; otype[7]=3; alive[7]=1;

    printf("\033[2J\033[?25l");
    for (;;) {
        render();
        alarm(1);
        i=read(0,&key,1);
        alarm(0);
        if (i != 1) { move_enemies(); tickno++; continue; }
        nx=px; ny=py;
        if (key=='q' || key=='Q') quit();
        if (key=='w' || key=='W' || key=='k') { nx+=cs(angle)/2; ny+=sn(angle)/2; }
        else if (key=='s' || key=='S' || key=='j') { nx-=cs(angle)/2; ny-=sn(angle)/2; }
        else if (key==',') { strafe=(angle-16)&63; nx+=cs(strafe)/2; ny+=sn(strafe)/2; }
        else if (key=='.') { strafe=(angle+16)&63; nx+=cs(strafe)/2; ny+=sn(strafe)/2; }
        else if (key=='a' || key=='A' || key=='h') angle=(angle-2)&63;
        else if (key=='d' || key=='D' || key=='l') angle=(angle+2)&63;
        else if (key=='e' || key=='E') use_door();
        else if (key==' ') fire_weapon();
        else if (key=='1' || key=='2' || key=='3') weapon=key-'0';
        else if (key=='m' || key=='M') showmap();
        if (!blocked(nx/ONE,ny/ONE)) { px=nx; py=ny; }
        pickup();
        move_enemies();
        if (health<=0) {
            printf("\nGAME OVER - press Q to quit\n");
        }
        if (kills>=EN) {
            render(); printf("\n E1M1 COMPLETE! YOU ARE THE DOOM SLAYER.\n");
        }
    }
}
