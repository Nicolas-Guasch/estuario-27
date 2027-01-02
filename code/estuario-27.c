// TODO: Replace stdio.h with a more "handmade" file handling.
#include <stdio.h>
#include <sys/mman.h>
#include <errno.h>
#include "estuario-27.h"

constexpr uint32 POSTCARD_WIDTH = 320;
constexpr uint32 POSTCARD_HEIGHT = 180;

typedef struct Framebuffer {
    uint32 height;
    uint32 width;
    uint32 bytesPerPixel;
    uint32 pitch;

    uint32 *pixels;
} Framebuffer;

internal void 
resizeFramebuffer(Framebuffer *buffer, uint32 width, uint32 height) {
    if (buffer->pixels != nullptr) {
        size_t bufferLength = 
            (((size_t)buffer->height) * buffer->pitch);
        if (munmap(buffer->pixels, bufferLength) != 0) {
            // TODO: Log error. Is stderr the closest we have to OutputDebugString?
            // int32 munmapErr = errno;
            // fprintf(stderr, "previous framebuffer munmap failed (%d): %s\n",
            //      munmapErr, strerror(munmapErr));
            // TODO: Gracefully exit?
        }
        buffer->pixels = nullptr;
    }
    buffer->height = height;
    buffer->width = width;
    buffer->bytesPerPixel = 4;
    buffer->pitch =  buffer->width * buffer->bytesPerPixel;

    size_t bufferLength = 
        (((size_t)buffer->height) * buffer->pitch);
    void * address = mmap(nullptr, bufferLength, PROT_READ | PROT_WRITE,
            MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    if (address != (void *) -1) {
        buffer->pixels = (uint32 *) address;
    } else {
        // TODO: Log error. Is stderr the closest we have to OutputDebugString?
        // int32 mmapErr = errno;
        // fprintf(stderr, "nex framebuffer mmap failed (%d): %s\n",
        //      mmapErr, strerror(mmapErr));
        // TODO: Gracefully exit?
    }
}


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

// NOTE: Fillable region bounded by (INTMAX, INTMAX). Noted, expected behavior.
internal void
framebufferFillRectangle(Framebuffer *buffer,
        int32 minX, int32 minY,
        int32 maxX, int32 maxY,
        uint8 red, uint8 green, uint8 blue) {
    uint32 color =
        ((uint32)(red) << 16)  |
        ((uint32)(green) << 8) |
        ((uint32)(blue) << 0);

    uint32 clipMinX = (uint32)((minX < 0) ? 0 : minX);
    uint32 clipMinY = (uint32)((minY < 0) ? 0 : minY);
    uint32 clipMaxX = (uint32)((maxX < 0) ? 0 : maxX);
    uint32 clipMaxY = (uint32)((maxY < 0) ? 0 : maxY);
    clipMaxX = ((clipMaxX > buffer->width) ? buffer->width : clipMaxX);
    clipMaxY = ((clipMaxY > buffer->height) ? buffer->height : clipMaxY);
    // NOTE: I don't believe this warrants a clamping utility yet.

    uint8 *row = ((uint8 *)buffer->pixels +
            clipMinY * buffer->pitch +
            clipMinX * buffer->bytesPerPixel);
    for (uint32 y = clipMinY; y < clipMaxY; y++) {
        uint32 *pixel = (uint32 *)row;
        for (uint32 x = clipMinX; x < clipMaxX; x++) {
            *(pixel++) = color;
        }
        row += buffer->pitch; // NOTE: pointer past buffer limits is UB.
    }
}

internal void framebufferWriteAsPPM(Framebuffer *buffer, FILE *outputFile) {
    // TODO: Handle write failure.
    // TODO: Now that all calls to putc are isolated here,
    // it will be simpler to replace them with my own file I/O.
    putc('P', outputFile);
    putc('6', outputFile);
    putc('\n', outputFile);
    printUint32(buffer->width, outputFile);
    putc(' ', outputFile);
    printUint32(buffer->height, outputFile);
    putc('\n', outputFile);
    printUint32(255, outputFile);
    putc('\n', outputFile);

    uint8 *row = (uint8 *)buffer->pixels;
    for (uint32 y = 0; y < buffer->height; y++) {
        uint32 *pixel = (uint32 *)row;
        for (uint32 x = 0; x < buffer->width; x++) {
            uint8 red = (*pixel >> 16) & 0xff;
            uint8 green = (*pixel >> 8) & 0xff;
            uint8 blue = (*pixel >> 0) & 0xff;
            putc(red, outputFile);
            putc(green, outputFile);
            putc(blue, outputFile);
            pixel++;
        }
        row += buffer->pitch; // NOTE: pointer past buffer limits is UB.
    }
}

int main() {
    // TODO: Handle file opening failure.
    FILE * postcard = fopen("postcard.ppm", "w");

    Framebuffer buffer = {0};
    resizeFramebuffer(&buffer, POSTCARD_WIDTH, POSTCARD_HEIGHT);

    constexpr uint8 backgroundR = 0; 
    constexpr uint8 backgroundG = 0; 
    constexpr uint8 backgroundB = 0; 

    framebufferFillRectangle(&buffer, 0, 0, (int32)POSTCARD_WIDTH, (int32)POSTCARD_HEIGHT,
            backgroundR, backgroundG, backgroundB);
    int32 lightX = (int32)POSTCARD_WIDTH / 2;
    int32 lightY = (int32)POSTCARD_HEIGHT / 4;
    uint8 lightR = 255;
    uint8 lightG = 255;
    uint8 lightB = 255;
    framebufferFillRectangle(&buffer, lightX, lightY, lightX + 1, lightY +1,
            lightR, lightG, lightB);

    framebufferWriteAsPPM(&buffer, postcard);

    fclose(postcard); 
    // NOTE: Is it mandatory to close a file, when I'm about to end the program?
    // feels like the start of "uneeded operations slow down close" antipattern.
    // TODO: Check fclose for errors on final flush.
    // NOTE: Not unammapping current framebuffer on purpose. There's no need.
}
