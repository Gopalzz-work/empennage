/* Makes the table of the pages from gallery_pages.inc. */

#include "gallery.h"

#define PAGE(name) extern const gallery_page_t gallery_page_##name;
#include "gallery_pages.inc"
#undef PAGE

#define PAGE(name) &gallery_page_##name,
static const gallery_page_t *const pages[] = {
#include "gallery_pages.inc"
};
#undef PAGE

size_t gallery_page_count(void)
{
    return sizeof(pages) / sizeof(pages[0]);
}

const gallery_page_t *gallery_page_at(size_t index)
{
    return pages[index];
}
