#version 450

// One of the three steps of a blur. The four vertices are the corners of the area that the step changes.

layout(push_constant) uniform Constants {
    vec2 pixel_size; // the size of one pixel. The image goes from -1 to 1, thus this is 2 / size.
} constants;

// emp_draw_blur.c describes these values.
layout(location = 0) in vec4 area; // x, y, width and height in pixels
layout(location = 1) in vec4 source;
layout(location = 2) in vec4 box;
layout(location = 3) in vec4 values;

layout(location = 0) out flat vec4 step_area;
layout(location = 1) out flat vec4 step_source;
layout(location = 2) out flat vec4 step_box;
layout(location = 3) out flat vec4 step_values;

void main()
{
    vec2 corner = vec2(gl_VertexIndex & 1, gl_VertexIndex >> 1);
    gl_Position = vec4((area.xy + corner * area.zw) * constants.pixel_size - 1.0, 0.0, 1.0);
    step_area = area;
    step_source = source;
    step_box = box;
    step_values = values;
}
