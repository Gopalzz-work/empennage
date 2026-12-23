#version 450

// Draws one box. An instance is one box, and the four vertices are its corners.

layout(push_constant) uniform Constants {
    vec2 pixel_size; // the size of one pixel. The image goes from -1 to 1, thus this is 2 / size.
} constants;

layout(location = 0) in vec4 area;  // x, y, width and height in display pixels
layout(location = 1) in vec4 color; // not multiplied by its alpha

layout(location = 0) out flat vec4 box_color; // multiplied by its alpha

void main()
{
    vec2 corner = vec2(gl_VertexIndex & 1, gl_VertexIndex >> 1);
    gl_Position = vec4((area.xy + corner * area.zw) * constants.pixel_size - 1.0, 0.0, 1.0);
    box_color = vec4(color.rgb * color.a, color.a);
}
