#version 450

// Draws a grayscale glyph. The glyph texture has the coverage of each pixel, from 0 to 1.

layout(set = 0, binding = 0) uniform sampler2D glyphs;

// emp_draw_text.c describes these values.
layout(location = 0) in flat ivec4 image;    // x, y, width and height in the glyph texture
layout(location = 1) in flat vec2 direction; // the cosine and the sine of the rotation
layout(location = 2) in flat vec2 offset;    // from the turned position of the pixel to its position in the image
layout(location = 3) in flat vec4 color;     // not multiplied by its alpha

layout(location = 0) out vec4 pixel; // multiplied by its alpha

// Other glyphs are around the image in the texture, thus a pixel outside the image is empty.
float coverage_at(ivec2 position)
{
    bool is_inside = all(greaterThanEqual(position, ivec2(0))) && all(lessThan(position, image.zw));
    return is_inside ? texelFetch(glyphs, image.xy + position, 0).r : 0.0;
}

// Mixes the four pixels around the position. The filter of the sampler would also read other glyphs.
float smooth_coverage_at(vec2 position)
{
    vec2 first = floor(position - 0.5);
    vec2 part = position - 0.5 - first;
    ivec2 corner = ivec2(first);
    float top = mix(coverage_at(corner), coverage_at(corner + ivec2(1, 0)), part.x);
    float bottom = mix(coverage_at(corner + ivec2(0, 1)), coverage_at(corner + ivec2(1, 1)), part.x);
    return mix(top, bottom, part.y);
}

void main()
{
    vec2 center = gl_FragCoord.xy; // the center of the pixel
    vec2 turned = vec2(dot(center, direction), dot(center, vec2(-direction.y, direction.x)));
    vec2 position = turned + offset;
    float coverage = direction == vec2(1.0, 0.0) ? coverage_at(ivec2(floor(position))) : smooth_coverage_at(position);
    pixel = vec4(color.rgb * color.a, color.a) * coverage;
}
