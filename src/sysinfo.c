#include <stdio.h>
#include <a.out.h>
#include <sys/param.h>
#include <sys/filsys.h>

struct nlist nl[] = {
    { "_maxmem" },
    { "_physmem" },
    { "" }
};

struct mtab {
    char file[32];
    char spec[32];
} mt[16];

main()
{
    int kmem, fd, i, n;
    unsigned memclicks, physclicks;
    long membytes, total_blk, free_blk, t;
    struct filsys sb;
    union { short s; char c[2]; } end;
    char devpath[40];

    time(&t);
    printf("==================================================\n");
    printf("   1979 BELL LABS RESEARCH UNIX V7 SYSTEM INFO    \n");
    printf("==================================================\n");
    printf("OS / Kernel  : Research Unix 7th Edition (1979)\n");
    printf("System Date  : %s", ctime(&t));

    end.s = 0x0102;
    printf("Architecture : DEC PDP-11/70 (%d-bit word, %d-bit ptr)\n",
        sizeof(int) * 8, sizeof(char *) * 8);
    printf("Byte Order   : %s (0x0102 -> %02x %02x)\n",
        end.c[0] == 2 ? "Little-Endian (PDP-11)" : "Big-Endian",
        end.c[0] & 0377, end.c[1] & 0377);

    nlist("/hptmunix", nl);
    if (nl[0].n_type == 0) nlist("/unix", nl);
    if ((kmem = open("/dev/kmem", 0)) >= 0 && nl[0].n_value != 0) {
        lseek(kmem, (long)nl[0].n_value, 0);
        read(kmem, &memclicks, sizeof(memclicks));
        membytes = (long)memclicks * 64L;
        printf("User RAM     : %ld bytes (%ld KB) [%u clicks]\n",
            membytes, membytes / 1024L, memclicks);
        if (nl[1].n_value != 0) {
            lseek(kmem, (long)nl[1].n_value, 0);
            read(kmem, &physclicks, sizeof(physclicks));
            printf("Physical RAM : %ld bytes (%ld KB)\n",
                (long)physclicks * 64L, ((long)physclicks * 64L) / 1024L);
        }
        close(kmem);
    }

    printf("\n--- Mounted Disks & Superblocks (/etc/mtab) ---\n");
    if ((fd = open("/etc/mtab", 0)) >= 0) {
        n = read(fd, mt, sizeof(mt)) / sizeof(struct mtab);
        close(fd);
        for (i = 0; i < n; i++) {
            if (mt[i].file[0] == '\0') continue;
            sprintf(devpath, "/dev/%s", mt[i].spec);
            if ((fd = open(devpath, 0)) >= 0) {
                lseek(fd, 512L, 0);
                if (read(fd, &sb, sizeof(sb)) == sizeof(sb)) {
                    total_blk = sb.s_fsize;
                    free_blk = sb.s_tfree;
                    printf("%-12s on %-8s : %ld/%ld blks free (%ld KB total)\n",
                        devpath, mt[i].file, free_blk, total_blk, total_blk / 2L);
                }
                close(fd);
            }
        }
    }
    printf("==================================================\n");
    return 0;
}
