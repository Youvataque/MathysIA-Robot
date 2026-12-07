#pragma once

#include <cstddef>
#include <cstdint>

constexpr size_t CHUNK_SIZE = 256;

////////////////////////////////////////////////////////////////////////////////
// Bloc audio PCM 16-bit de taille fixe transmis via les Queues FreeRTOS.
struct AudioChunk {
    int16_t samples[CHUNK_SIZE];
    size_t size;
};
