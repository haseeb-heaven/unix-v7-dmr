#include <stdio.h>
#include <a.out.h>
#include <sys/param.h>
#include <sys/filsys.h>

struct nlist nl[] = {
    { "_maxmem" },
    { "_time" },
    { "_boottime" },
    { "" }
};

main()
{
    int kmem, fd;
    unsigned clicks;
    long now, boot, up, total_blk, free_blk;
    struct filsys sb;
    char *logo[11];

    logo[0]  = "       .--------.       ";
    logo[1]  = "      /  BELL    \\      ";
    logo[2]  = "     |   LABS     |     ";
    logo[3]  = "     |  UNIX  V7  |     ";
    logo[4]  = "      \\  (1979)  /      ";
    logo[5]  = "   .---'--------'---.   ";
    logo[6]  = "   | [PDP-11/70] == |   ";
    logo[7]  = "   | [o o o o o] == |   ";
    logo[8]  = "   '----------------'   ";
    logo[9]  = "                        ";
    logo[10] = "                        ";

    nlist("/hptmunix", nl);
    clicks = 0; now = 0; boot = 0;
    if ((kmem = open("/dev/kmem", 0)) >= 0) {
        if (nl[0].n_value) {
            lseek(kmem, (long)nl[0].n_value, 0);
            read(kmem, &clicks, sizeof(clicks));
        }
        if (nl[1].n_value) {
            lseek(kmem, (long)nl[1].n_value, 0);
            read(kmem, &now, sizeof(now));
        }
        if (nl[2].n_value) {
            lseek(kmem, (long)nl[2].n_value, 0);
            read(kmem, &boot, sizeof(boot));
        }
        close(kmem);
    }

    total_blk = 0; free_blk = 0;
    if ((fd = open("/dev/rp3", 0)) >= 0) {
        lseek(fd, 512L, 0);
        if (read(fd, &sb, sizeof(sb)) == sizeof(sb)) {
            total_blk = sb.s_fsize / 2L;
            free_blk = sb.s_tfree / 2L;
        }
        close(fd);
    }

    up = (now > boot) ? (now - boot) : 0L;
    printf("\n");
    printf("%s\033[1;36mroot@pdp11\033[0m\n", logo[0]);
    printf("%s----------\n", logo[1]);
    printf("%s\033[1;33mOS:\033[0m Research Unix 7th Edition (1979)\n", logo[2]);
    printf("%s\033[1;33mHost:\033[0m DEC PDP-11/70 (SIMH)\n", logo[3]);
    printf("%s\033[1;33mKernel:\033[0m /hptmunix (16-bit Split I/D)\n", logo[4]);
    printf("%s\033[1;33mUptime:\033[0m %ld mins %ld secs\n", logo[5], up / 60L, up % 60L);
    printf("%s\033[1;33mShell:\033[0m Bourne Shell (/bin/sh)\n", logo[6]);
    printf("%s\033[1;33mEditor:\033[0m Bill Joy's vi (2BSD 1979)\n", logo[7]);
    printf("%s\033[1;33mUser RAM:\033[0m %ld KB / 2048 KB Total\n", logo[8], ((long)clicks * 64L) / 1024L);
    printf("%s\033[1;33mDisk (/usr):\033[0m %ld KB used / %ld KB (RP06)\n", logo[9], total_blk - free_blk, total_blk);
    printf("%s\033[41m   \033[42m   \033[43m   \033[44m   \033[45m   \033[46m   \033[0m\n\n", logo[10]);
    return 0;
}
