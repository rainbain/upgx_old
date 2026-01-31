#include "emulator.h"

#include "hle/hle.h"

#include <stdio.h>

emulator_t hle = {
    .name = "HLE",
    .init = hle_initialize,
    .cleanup = hle_cleanup,
    .cmd = hle_submit_command_buffer,
    .reset = hle_reset,
    .memory = NULL,
    .memory_size = HLE_RAM_SIZE
};

int emulator_initialize(emulator_t* emulator) {
    emulator->memory = emulator->init();
    if(emulator->memory == NULL) {
        printf("Failed to initialize %s.", emulator->name);
        return -1;
    }

    return 0;
}

void emulator_cleanup(emulator_t* emulator) {
    emulator->cleanup(emulator->memory);   
}