#version 450

// Draws one image. An instance is one image, and the four vertices are the corners of the area that it can change.

layout(push_constant) uniform Constants {
    vec2 pixel_size; // the size of one pixel. The image goes from -1 to 1, thus this is 2 / size.
} constants;

// emp_draw_image.c describes these values.
layout(location = 0) in vec4 area; // x, y, width and height in pixels
layout(location = 1) in vec4 turn;
layout(location = 2) in vec2 offset;
layout(location = 3) in vec4 source;
layout(location = 4) in vec4 clip_box;
layout(location = 5) in vec2 clip_radius_and_opacity;
layout(location = 6) in vec4 new_color;
layout(location = 7) in uint flags;

layout(location = 0) out flat vec4 image_turn;
layout(location = 1) out flat vec2 image_offset;
layout(location = 2) out flat vec4 image_source;
layout(location = 3) out flat vec4 image_clip_box;
layout(location = 4) out flat vec2 image_clip_radius_and_opacity;
layout(location = 5) out flat vec4 image_new_color;
layout(location = 6) out flat uint image_flags;

void main()
{
    vec2 corner = vec2(gl_VertexIndex & 1, gl_VertexIndex >> 1);
    gl_Position = vec4((area.xy + corner * area.zw) * constants.pixel_size - 1.0, 0.0, 1.0);
    image_turn = turn;
    image_offset = offset;
    image_source = source;
    image_clip_box = clip_box;
    image_clip_radius_and_opacity = clip_radius_and_opacity;
    image_new_color = new_color;
    image_flags = flags;
}
