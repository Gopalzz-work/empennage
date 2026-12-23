#version 450

// Draws one glyph. An instance is one glyph, and the four vertices are the corners of the area that it can change.

layout(push_constant) uniform Constants {
    vec2 pixel_size; // the size of one pixel. The image goes from -1 to 1, thus this is 2 / size.
} constants;

// emp_draw_text.c describes these values.
layout(location = 0) in ivec4 area; // x, y, width and height in display pixels
layout(location = 1) in uvec4 image;
layout(location = 2) in vec2 direction;
layout(location = 3) in vec2 offset;
layout(location = 4) in vec4 color;

layout(location = 0) out flat ivec4 glyph_image;
layout(location = 1) out flat vec2 glyph_direction;
layout(location = 2) out flat vec2 glyph_offset;
layout(location = 3) out flat vec4 glyph_color;

void main()
{
    ivec2 corner = ivec2(gl_VertexIndex & 1, gl_VertexIndex >> 1);
    gl_Position = vec4(vec2(area.xy + corner * area.zw) * constants.pixel_size - 1.0, 0.0, 1.0);
    glyph_image = ivec4(image);
    glyph_direction = direction;
    glyph_offset = offset;
    glyph_color = color;
}
