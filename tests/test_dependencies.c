/* The app gets the minimum versions of the dependencies that the spec names. */

#include <empennage/testkit.h>

#include <SDL3/SDL_version.h>
#include <ft2build.h>
#include <lvgl.h>
#include <mimalloc.h>
#if EMP_HAS_VULKAN
#include <vulkan/vulkan_core.h>
#endif

#include FT_FREETYPE_H

static void check_freetype(void)
{
    FT_Library library = NULL;
    emp_check(FT_Init_FreeType(&library) == 0, "FreeType starts");

    FT_Int major = 0;
    FT_Int minor = 0;
    FT_Int patch = 0;
    FT_Library_Version(library, &major, &minor, &patch);
    emp_check(major == 2 && minor >= 15, "FreeType is 2.15 or later");
    emp_check(FT_Done_FreeType(library) == 0, "FreeType stops");
}

int main(void)
{
    emp_check(lv_version_major() * 10000 + lv_version_minor() * 100 + lv_version_patch() >= 90601,
              "LVGL is 9.6.1 or later");
    emp_check(SDL_GetVersion() >= SDL_VERSIONNUM(3, 4, 22), "SDL3 is 3.4.22 or later");
    emp_check(mi_version() >= 30703, "mimalloc is 3.7.3 or later");
#if EMP_HAS_VULKAN
    emp_check(VK_HEADER_VERSION_COMPLETE >= VK_MAKE_API_VERSION(0, 1, 4, 372),
              "the Vulkan headers are 1.4.372 or later");
#endif
    check_freetype();
    return emp_check_exit_code();
}
