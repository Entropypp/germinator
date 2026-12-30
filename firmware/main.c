#include <stdio.h>

#include "pico/stdlib.h"
#include "wally_core.h"

int main(void)
{
    uint32_t version = 0;

    stdio_init_all();

    if (wally_init(0) != WALLY_OK ||
        wally_get_build_version(&version) != WALLY_OK) {
        return 1;
    }

    printf("SeedMate Pico firmware: libwally build 0x%lx\n",
           (unsigned long)version);

    while (true) {
        tight_loop_contents();
    }
}
