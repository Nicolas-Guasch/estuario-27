#!/bin/bash

if [ ! -f "build.sh" ]; then
    echo "Run from the code/ subdirectory."
    exit 1
fi


# Configuration
SOURCE_FILE="../code/estuario-27.c"
BUILD_DIR="../build"
EXE_NAME="estuario-27"

# Core Flags (i7 3770K targeted Optimization)
CLANG_FLAGS="-g -std=gnu23 -DDEBUG"
CLANG_WARN_FLAGS="-Wall -Wextra -Wshadow -Wconversion -Wsign-conversion -Wtautological-unsigned-zero-compare -Wpedantic -Werror -Wno-unused-parameter"
CLANG_SANITIZE="-fsanitize=address,undefined -fno-omit-frame-pointer -fno-sanitize-recover=undefined"
CLANG_FLAGS_OPT="-std=c23 -O3 -march=ivybridge"

LINK_FLAGS="-flto=thin -fuse-ld=lld"

DIAG_FLAGS="-Wprofile-instr-out-of-date -Wprofile-instr-missing -fdiagnostics-show-hotness -Rpass=inline"

set -e

# Setup directory
mkdir -p "$BUILD_DIR"
pushd "$BUILD_DIR" &>/dev/null

case "$1" in
    "debug")
        echo "Building standard Debug executable..."
        clang $CLANG_FLAGS $CLANG_WARN_FLAGS "$SOURCE_FILE" -o "$EXE_NAME" 
        ;;

    "sanitize")
        echo "Building standard sanitized executable..."
        clang $CLANG_FLAGS $CLANG_WARN_FLAGS $CLANG_SANITIZE "$SOURCE_FILE" -o "$EXE_NAME" 
        ;;

    "release")
        echo "Building standard release executable..."
        clang $CLANG_FLAGS_OPT "$SOURCE_FILE" -o "$EXE_NAME" $LINK_FLAGS
        ;;

    "train")
        echo "Building PGO Instrumented executable..."
        clang $CLANG_FLAGS_OPT -fprofile-instr-generate "$SOURCE_FILE" -o "$EXE_NAME""-PGO" $LINK_FLAGS
        if [ -f "$EXE_NAME""-PGO" ]; then
            echo "Launching instrumented program for training..."
            echo "--> Run the program, then exit CLEANLY to save data."

            # Run the executable locally in the build directory
            ./"$EXE_NAME""-PGO"

            echo "Program closed. Merging raw profile data..."
            if [ -f "default.profraw" ]; then
                llvm-profdata merge -output=estuario.profdata default.profraw
                echo "Successfully generated estuario.profdata!"
                rm -f default.profraw # Clean up raw file to avoid stale data next time
            else
                echo "Error: default.profraw not generated. Did the program crash or close unexpectedly?"
                exit 1
            fi
        else
            echo "Error: $EXE_NAME-PGO not found! Run './build.sh instrument' first."
            exit 1
        fi
        ;;

    "optimize")
        echo "Building final optimized executable with optimized PGO..."
        if [ -f "estuario.profdata" ]; then
            clang $CLANG_FLAGS_OPT -fprofile-use=estuario.profdata $DIAG_FLAGS "$SOURCE_FILE" -o "$EXE_NAME" $LINK_FLAGS
        else
            echo "Error: estuario.profdata not found! Run './build.sh train' first."
            exit 1
        fi
        ;;

    *)
        echo "Usage: ./build.sh [debug | sanitize | release | train | optimize]"
        exit 1
        ;;
esac

popd &>/dev/null

