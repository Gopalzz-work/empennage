#version 450

// Draws an image from a part of a texture.

#extension GL_GOOGLE_include_directive : require
#include "shape.glsl"

layout(set = 0, binding = 0) uniform sampler2D pixels; // The colors are multiplied by their alpha.

// emp_draw_image.c describes these values.
layout(location = 0) in flat vec4 turn;
layout(location = 1) in flat vec2 offset;
layout(location = 2) in flat vec4 source; // x, y, width and height of the image in the texture
layout(location = 3) in flat vec4 clip_box; // the center and one half of the size
layout(location = 4) in flat vec2 clip_radius_and_opacity;
layout(location = 5) in flat vec4 new_color; // The alpha is the strength of the color change.
layout(location = 6) in flat uint flags;

layout(location = 0) out vec4 pixel; // multiplied by its alpha

const uint IS_TILED = 1;
const uint IS_TURNED = 2;
const uint IS_SMOOTH = 4;

void main()
{
    // The position in the image. The center of its first pixel is 0.5.
    vec2 position = vec2(dot(turn.xy, gl_FragCoord.xy), dot(turn.zw, gl_FragCoord.xy)) + offset;
    float visible = clip_radius_and_opacity.y;
    if ((flags & IS_TILED) != 0) {
        position = mod(position, source.zw);
    }
    bool is_smooth = (flags & IS_SMOOTH) != 0;
    if ((flags & IS_TURNED) != 0) {
        // The distance to the nearest edge, in pixels of the display. It is negative outside the image.
        vec2 inside = min(position, source.zw - position) / vec2(length(turn.xy), length(turn.zw));
        float edge = min(inside.x, inside.y);
        visible *= is_smooth ? edge_coverage(-edge) : step(0.0, edge);
    } else {
        // The area of an image with a scale can start one pixel before the image. Its last pixel is always correct.
        vec2 start = is_smooth ? clamp(position + 0.5, 0.0, 1.0) : step(0.0, position);
        visible *= start.x * start.y;
    }
    if (clip_radius_and_opacity.x > 0.0) {
        visible *= box_coverage(gl_FragCoord.xy - clip_box.xy, clip_box.zw, clip_radius_and_opacity.x);
    }

    // Other images can be next to this one in the texture, thus the filter must not read them.
    position = source.xy + clamp(position, vec2(0.5), source.zw - 0.5);
    vec4 color = is_smooth ? textureLod(pixels, position / vec2(textureSize(pixels, 0)), 0.0)
                           : texelFetch(pixels, ivec2(position), 0);
    color.rgb = mix(color.rgb, new_color.rgb * color.a, new_color.a);
    pixel = color * visible;
}
