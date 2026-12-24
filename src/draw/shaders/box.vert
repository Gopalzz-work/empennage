#version 450

// Draws one shape. An instance is one shape, and the four vertices are the corners of the area that it can change.

layout(push_constant) uniform Constants {
    vec2 pixel_size; // the size of one pixel. The image goes from -1 to 1, thus this is 2 / size.
} constants;

// emp_draw_box.c describes these values.
layout(location = 0) in vec4 area; // x, y, width and height in display pixels
layout(location = 1) in vec4 box;
layout(location = 2) in vec4 hole;
layout(location = 3) in vec3 radii_and_blur;
layout(location = 4) in vec4 start_color;
layout(location = 5) in vec4 end_color;
layout(location = 6) in vec3 gradient;

layout(location = 0) out flat vec4 shape_box;
layout(location = 1) out flat vec4 shape_hole;
layout(location = 2) out flat vec3 shape_radii_and_blur;
layout(location = 3) out flat vec4 shape_start_color;
layout(location = 4) out flat vec4 shape_end_color;
layout(location = 5) out flat vec3 shape_gradient;

void main()
{
    vec2 corner = vec2(gl_VertexIndex & 1, gl_VertexIndex >> 1);
    gl_Position = vec4((area.xy + corner * area.zw) * constants.pixel_size - 1.0, 0.0, 1.0);
    shape_box = box;
    shape_hole = hole;
    shape_radii_and_blur = radii_and_blur;
    shape_start_color = start_color;
    shape_end_color = end_color;
    shape_gradient = gradient;
}
