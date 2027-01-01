// TODO: Replace stdio.h with a more "handmade" file handling.
#include <stdio.h>
#include "estuario-27.h"

constexpr uint32 POSTCARD_WIDTH = 320;
constexpr uint32 POSTCARD_HEIGHT = 180;

internal void printUint32Recursive(uint32 value, FILE *outputFile) {
    if (value) {
        printUint32Recursive(value / 10, outputFile);
        putc('0' + value % 10, outputFile);
    }
}

internal void printUint32(uint32 value, FILE *outputFile) {
    if (value == 0) {
        putc('0', outputFile);
    } else {
        printUint32Recursive(value, outputFile);
    }
}

int main() {
    // TODO: Handle file opening failure.
    FILE * postcard = fopen("postcard.ppm", "w");
    // TODO: Handle write failure.
    putc('P', postcard);
    putc('6', postcard);
    putc('\n', postcard);
    printUint32(POSTCARD_WIDTH, postcard);
    putc(' ', postcard);
    printUint32(POSTCARD_HEIGHT, postcard);
    putc('\n', postcard);
    printUint32(255, postcard);
    putc('\n', postcard);

    constexpr uint8 backgroundR = 0; 
    constexpr uint8 backgroundG = 0; 
    constexpr uint8 backgroundB = 0; 
    // TODO: Store a 320x180 framebuffer full of backgroundBlack.
    // TODO: Write function that writes framebuffer to PPM file.
    // TODO: Account for pitch/stride.
    for (uint32 row = 0; row < POSTCARD_HEIGHT; row++) {
        for (uint32 column = 0; column < POSTCARD_WIDTH; column++) {
            putc(backgroundR, postcard);
            putc(backgroundG, postcard);
            putc(backgroundB, postcard);
        }
    }

    fclose(postcard);
}
