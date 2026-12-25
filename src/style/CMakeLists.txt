# Only the inspector and the MCP server use these sources.
set(devtools_sources "")
if(EMP_BUILD_DEVTOOLS)
  set(devtools_sources emp_style_describe.c emp_style_read.c emp_style_value_text.c)
endif()

emp_add_module(style
  SOURCES
    emp_backdrop.c
    emp_grid_place.c
    emp_motion.c
    emp_palette.c
    emp_style.c
    emp_style_blocks.c
    emp_style_callback.c
    emp_style_fields.c
    emp_style_layout.c
    emp_style_look.c
    emp_style_refresh.c
    emp_style_shared.c
    emp_style_sheet.c
    emp_style_space.c
    emp_style_text.c
    emp_style_tokens.c
    emp_transition.c
    ${devtools_sources}
  DEPENDS core text
  LIBRARIES lvgl::lvgl)
