#include <stdio.h>
#include <sys/types.h>
#include <sys/stat.h>

main()
{
    printf("=== 1979 Unix V7 System & Kernel Types ===\n");
    printf("daddr_t     : %d bytes\n", sizeof(daddr_t));
    printf("caddr_t     : %d bytes\n", sizeof(caddr_t));
    printf("ino_t       : %d bytes\n", sizeof(ino_t));
    printf("time_t      : %d bytes\n", sizeof(time_t));
    printf("dev_t       : %d bytes\n", sizeof(dev_t));
    printf("off_t       : %d bytes\n", sizeof(off_t));
    printf("label_t     : %d bytes\n", sizeof(label_t));
    printf("struct stat : %d bytes\n", sizeof(struct stat));
    printf("FILE        : %d bytes\n", sizeof(FILE));
    return 0;
}
