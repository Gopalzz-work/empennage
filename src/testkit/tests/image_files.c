#include "image_files.h"

#include <stdio.h>
#include <stdlib.h>

bool has_image_file(const char *name, const char *kind)
{
    const char *folder = getenv("EMP_TEST_OUTPUT_DIR");
    if (folder == NULL) {
        return false;
    }
    char path[1024];
    (void)snprintf(path, sizeof(path), "%s/software/%s.%s.png", folder, name, kind);
    FILE *file = fopen(path, "rb");
    if (file == NULL) {
        return false;
    }
    (void)fclose(file);
    return true;
}
