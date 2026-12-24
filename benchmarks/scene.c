#include "scene.h"

void scene_card_text(size_t index, card_text_t *text)
{
    static const char *const badges[] = {"OK", "Low", "High", "Off"};
    const unsigned int number = (unsigned int)index;
    *text = (card_text_t){.badge = badges[index % (sizeof(badges) / sizeof(badges[0]))], .caption = "Updated now"};
    (void)lv_snprintf(text->title, sizeof(text->title), "Sensor %u", number + 1U);
    (void)lv_snprintf(text->value, sizeof(text->value), "%u rpm", 1000U + number * 37U % 9000U);
}
