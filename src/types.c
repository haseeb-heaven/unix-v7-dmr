#include <stdio.h>

main()
{
    printf("=== 1979 Bell Labs Unix V7 (DEC PDP-11/70) Data Types ===\n");
    printf("char        : %d byte\n", sizeof(char));
    printf("short       : %d bytes\n", sizeof(short));
    printf("int         : %d bytes\n", sizeof(int));
    printf("unsigned    : %d bytes\n", sizeof(unsigned));
    printf("long        : %d bytes\n", sizeof(long));
    printf("float       : %d bytes\n", sizeof(float));
    printf("double      : %d bytes\n", sizeof(double));
    printf("char *      : %d bytes\n", sizeof(char *));
    printf("int *       : %d bytes\n", sizeof(int *));
    printf("int (*)()   : %d bytes\n", sizeof(int (*)()));
    return 0;
}
