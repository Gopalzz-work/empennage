#version 450

// Shows the result of a blur. The pixels outside the rounded box keep their color.

#extension GL_GOOGLE_include_directive : require
#include "shape.glsl"

layout(set = 0, binding = 0) uniform sampler2D pixels; // the original pixels at {0, 0}, and the blurred pixels

// emp_draw_blur.c describes these values.
layout(location = 0) in flat vec4 area;
layout(location = 1) in flat vec4 source; // x, y, width and height of the blurred pixels in the texture
layout(location = 2) in flat vec4 box;    // the center and one half of the size
layout(location = 3) in flat vec4 values; // the radius of the corners, and the size of a block

layout(location = 0) out vec4 result;

void main()
{
    vec2 position = gl_FragCoord.xy - area.xy;
    vec2 blurred_position = clamp(position / values.y, vec2(0.5), source.zw - 0.5);
    vec4 blurred = textureLod(pixels, (source.xy + blurred_position) / vec2(textureSize(pixels, 0)), 0.0);
    vec4 original = texelFetch(pixels, ivec2(position), 0);
    result = mix(original, blurred, box_coverage(gl_FragCoord.xy - box.xy, box.zw, values.x));
}
