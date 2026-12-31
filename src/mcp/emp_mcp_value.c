/* The value of a component. All tools use it, thus an agent sees the same value in each of them. */

#include "mcp_private.h"

#include <emp_internal/component_value.h>
#include <empennage/checkbox.h>
#include <empennage/select.h>
#include <empennage/slider.h>
#include <empennage/switch.h>
#include <empennage/table.h>
#include <empennage/tabs.h>
#include <empennage/text_input.h>

emp_mcp_value_t emp_mcp_value_of(const lv_obj_t *widget)
{
    switch (emp_component_role(widget)) {
    case EMP_ROLE_CHECKBOX:
        return (emp_mcp_value_t){.kind = EMP_MCP_VALUE_BOOL, .is_on = emp_checkbox_is_checked(widget)};
    case EMP_ROLE_SWITCH:
        return (emp_mcp_value_t){.kind = EMP_MCP_VALUE_BOOL, .is_on = emp_switch_is_on(widget)};
    case EMP_ROLE_SLIDER:
        return (emp_mcp_value_t){.kind = EMP_MCP_VALUE_NUMBER, .number = emp_slider_value(widget)};
    case EMP_ROLE_TEXT_INPUT:
        return (emp_mcp_value_t){.kind = EMP_MCP_VALUE_TEXT,
                                 .text = emp_text_input_text(widget),
                                 .is_read_only = emp_text_input_is_read_only(widget),
                                 .has_error = emp_text_input_has_error(widget)};
    case EMP_ROLE_SELECT:
        return (emp_mcp_value_t){.kind = EMP_MCP_VALUE_ITEM,
                                 .selected = emp_select_selected(widget),
                                 .text = emp_select_selected_text(widget)};
    case EMP_ROLE_TABS:
        return (emp_mcp_value_t){.kind = EMP_MCP_VALUE_ITEM,
                                 .selected = emp_tabs_selected(widget),
                                 .text = emp_tabs_selected_text(widget)};
    case EMP_ROLE_TABLE:
        return (emp_mcp_value_t){.kind = EMP_MCP_VALUE_TABLE,
                                 .selected = emp_table_selected(widget),
                                 .row_count = emp_table_row_count(widget)};
    default:
        return (emp_mcp_value_t){.kind = EMP_MCP_VALUE_NONE};
    }
}

static void write_index(emp_json_writer_t *json, const char *key, uint32_t index)
{
    emp_json_write_key(json, key);
    if (index != EMP_NO_INDEX) {
        emp_json_write_number(json, index);
    } else {
        emp_json_write_null(json);
    }
}

void emp_mcp_write_value(emp_json_writer_t *json, const emp_mcp_value_t *value)
{
    switch (value->kind) {
    case EMP_MCP_VALUE_BOOL:
        emp_json_write_key(json, "value");
        emp_json_write_bool(json, value->is_on);
        break;
    case EMP_MCP_VALUE_NUMBER:
        emp_json_write_key(json, "value");
        emp_json_write_number(json, value->number);
        break;
    case EMP_MCP_VALUE_TEXT:
        emp_json_write_key(json, "value");
        emp_json_write_text(json, value->text);
        break;
    case EMP_MCP_VALUE_ITEM:
        write_index(json, "value", value->selected);
        if (value->selected != EMP_NO_INDEX) {
            emp_json_write_key(json, "item");
            emp_json_write_text(json, value->text);
        }
        break;
    case EMP_MCP_VALUE_TABLE:
        emp_json_write_key(json, "rows");
        emp_json_write_number(json, value->row_count);
        write_index(json, "selected_row", value->selected);
        break;
    case EMP_MCP_VALUE_NONE:
    default:
        break;
    }
}
