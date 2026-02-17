#include <spine/spine.h>
#include <spine/extension.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

/* Minimal spine extension stubs — no rendering needed */
void _spAtlasPage_createTexture(spAtlasPage *self, const char *path) {
    (void)self; (void)path;
}

void _spAtlasPage_disposeTexture(spAtlasPage *self) {
    (void)self;
}

char *_spUtil_readFile(const char *path, int *length) {
    FILE *file = fopen(path, "rb");
    if (!file) { *length = 0; return NULL; }
    fseek(file, 0, SEEK_END);
    *length = (int)ftell(file);
    fseek(file, 0, SEEK_SET);
    char *data = (char *)malloc(*length);
    if (fread(data, 1, *length, file) != (size_t)*length) {
        free(data);
        fclose(file);
        *length = 0;
        return NULL;
    }
    fclose(file);
    return data;
}

static double time_seconds(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return ts.tv_sec + ts.tv_nsec / 1e9;
}

int main(int argc, char **argv) {
    const char *atlasFile = "data/TGSoT_Character.atlas.txt";
    const char *skelFile  = "data/TGSoT_Character.skel.bytes";
    int iterations = 10000;

    if (argc > 1) iterations = atoi(argv[1]);

    spAtlas *atlas = spAtlas_createFromFile(atlasFile, 0);
    if (!atlas) {
        fprintf(stderr, "Failed to load atlas: %s\n", atlasFile);
        return 1;
    }

    /* Pre-read binary data into memory so we benchmark parsing, not I/O */
    int binLength = 0;
    const char *binData = _spUtil_readFile(skelFile, &binLength);
    if (!binData || binLength == 0) {
        fprintf(stderr, "Failed to load skeleton: %s\n", skelFile);
        return 1;
    }

    printf("Benchmarking %d iterations of load+dispose...\n", iterations);

    double start = time_seconds();
    for (int i = 0; i < iterations; i++) {
        spSkeletonBinary *binary = spSkeletonBinary_create(atlas);
        binary->scale = 1.0f;
        spSkeletonData *skeletonData = spSkeletonBinary_readSkeletonData(binary, (const unsigned char *)binData, binLength);
        if (!skeletonData) {
            fprintf(stderr, "Failed to parse skeleton on iteration %d: %s\n", i, binary->error);
            return 1;
        }
        spSkeletonData_dispose(skeletonData);
        spSkeletonBinary_dispose(binary);
    }
    double end = time_seconds();

    double elapsed = end - start;
    printf("Total:    %.4f s\n", elapsed);
    printf("Per iter: %.3f us\n", (elapsed / iterations) * 1e6);

    free((void *)binData);
    spAtlas_dispose(atlas);
    return 0;
}
