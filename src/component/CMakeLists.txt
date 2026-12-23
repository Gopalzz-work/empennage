emp_add_module(component
  SOURCES
    emp_accessibility.c
    emp_button.c
    emp_checkbox.c
    emp_component.c
    emp_component_click.c
    emp_component_focus.c
    emp_component_style.c
    emp_component_text.c
    emp_dialog.c
    emp_label.c
    emp_overlay.c
    emp_select.c
    emp_slider.c
    emp_slider_range.c
    emp_switch.c
    emp_table.c
    emp_table_rows.c
    emp_table_text.c
    emp_tabs.c
    emp_text_input.c
    emp_text_input_content.c
    emp_text_input_view.c
    emp_toggle.c
  DEPENDS core platform style theme
  LIBRARIES lvgl::lvgl)
