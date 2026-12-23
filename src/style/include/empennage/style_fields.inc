/* The fields of one style block. style.h includes this file two times: for the base values and for the other blocks.
 * Each field has the name of its Tailwind utility in a comment. A field with the value 0 is not set.
 *
 * float fields: a number. EMP_ZERO forces 0. The unit is "steps" (1 step is 4 logical pixels), "px" (logical pixels),
 * "percent" or "ms". */

/* --- Layout of the children --- */
emp_flow_t flow;       /* flex-row, flex-col, flex-wrap, grid */
emp_align_t justify;   /* justify-*: along the main axis. For a grid: the columns. Not EMP_STRETCH. */
emp_align_t items;     /* items-*: across the main axis, flex only. EMP_START, EMP_CENTER or EMP_END. */
emp_align_t content;   /* content-*: the lines of a wrapped flex, or the rows of a grid. Not EMP_STRETCH. */
float gap;             /* gap-*, steps */
float gap_x;           /* gap-x-*, steps. It replaces gap between columns. */
float gap_y;           /* gap-y-*, steps. It replaces gap between rows. */
float cols;            /* grid-cols-<n>: n columns with equal width, up to EMP_TRACKS_MAX */
float rows;            /* grid-rows-<n>: n rows with equal height, up to EMP_TRACKS_MAX */
float col_tracks[EMP_TRACKS_MAX]; /* grid-cols-[...]: the width of each column in steps, EMP_FR(n) or EMP_FIT. The
                                   * first 0 is the end of the list. It replaces cols. */
float row_tracks[EMP_TRACKS_MAX]; /* grid-rows-[...]: as col_tracks, for the rows */

/* --- Place in the layout of the parent --- */
float grow;            /* grow, grow-<n>: the share of the free space in a flex parent */
float col_start;       /* col-start-<n>: the first column in a grid parent. The first column is 1. */
float row_start;       /* row-start-<n> */
float col_span;        /* col-span-<n>: the number of columns */
float row_span;        /* row-span-<n> */
emp_align_t justify_self; /* justify-self-*: the horizontal place in the grid cell, also EMP_STRETCH */
emp_align_t self;      /* self-*: the vertical place in the grid cell, also EMP_STRETCH */
float left;            /* left-*, steps from the left edge of a parent that has no layout */
float top;             /* top-*, steps from the top edge of a parent that has no layout */
float translate_x;     /* translate-x-*, steps to the right after the layout */
float translate_y;     /* translate-y-*, steps down after the layout */

/* --- Size. Steps, EMP_FULL, EMP_FIT or EMP_FRACTION(a, b) --- */
float w;               /* w-* */
float h;               /* h-* */
float min_w;           /* min-w-* */
float min_h;           /* min-h-* */
float max_w;           /* max-w-* */
float max_h;           /* max-h-* */

/* --- Space, steps. In one block, pad_t is stronger than pad_y, and pad_y is stronger than pad. --- */
float pad;             /* p-* */
float pad_x;           /* px-* */
float pad_y;           /* py-* */
float pad_t;           /* pt-* */
float pad_r;           /* pr-* */
float pad_b;           /* pb-* */
float pad_l;           /* pl-* */
float margin;          /* m-*. Margins can be negative. */
float margin_x;        /* mx-* */
float margin_y;        /* my-* */
float margin_t;        /* mt-* */
float margin_r;        /* mr-* */
float margin_b;        /* mb-* */
float margin_l;        /* ml-* */

/* --- Background, border, outline and effects --- */
emp_color_t bg;        /* bg-<color> */
emp_gradient_t gradient; /* bg-linear-to-r, -l, -b, -t: from the color "from" to the color "to". It replaces bg. */
emp_color_t from;      /* from-<color> */
emp_color_t to;        /* to-<color> */
emp_radius_t radius;   /* rounded-* */
emp_clip_t clip;       /* overflow-hidden: cuts the children at the rounded corners */
float border;          /* border, border-<n>, px */
emp_sides_t border_sides; /* border-t, -r, -b, -l, as flags. Not set: all sides. */
emp_color_t border_color; /* border-<color> */
float outline;         /* outline-<n>, px. It is outside the widget and uses no space. */
float outline_offset;  /* outline-offset-<n>, px */
emp_color_t outline_color; /* outline-<color> */
emp_shadow_t shadow;   /* shadow-* */
emp_color_t shadow_color; /* shadow-<color> */
float opacity;         /* opacity-<n>, percent, for the widget and its children */
emp_blur_t backdrop_blur; /* backdrop-blur-*: blurs the UI behind the widget */

/* --- Text. The children inherit these fields. --- */
emp_font_t font;       /* font-sans, font-serif, font-mono */
emp_text_size_t text_size; /* text-sm: the font size and its line height */
emp_weight_t weight;   /* font-medium, font-bold */
emp_color_t text_color; /* text-<color> */
emp_text_align_t text_align; /* text-left, text-center, text-right */
emp_leading_t leading; /* leading-* */
emp_tracking_t tracking; /* tracking-* */
emp_decoration_t decoration; /* underline, line-through, no-underline */

/* --- Transition: how the widget changes to this block --- */
emp_transition_t transition; /* transition-colors, transition-opacity, transition-all, transition-none */
float duration;        /* duration-<n>, ms. Not set: 150 */
float delay;           /* delay-<n>, ms */
emp_ease_t ease;       /* ease-linear, ease-in, ease-out, ease-in-out. Not set: EMP_EASE_IN_OUT */
