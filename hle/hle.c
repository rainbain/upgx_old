#include "hle.h"

#include <stdlib.h>

#include "frontend.h"

uint8_t* hle_memory;

uint8_t* hle_initialize() {
    hle_memory = (uint8_t*)calloc(HLE_RAM_SIZE, 1);

    if(hle_memory == NULL) {
        return NULL;
    }

    return hle_memory;
}

void hle_cleanup(uint8_t* memory) {
    free(memory);
}

void hle_submit_command_buffer(const uint8_t* buffer, size_t length) {
    frontend_command_buffer(buffer, length);
}

void hle_reset() {
    frontend_reset();
}