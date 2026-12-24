#version 450

// Draws a subpixel glyph that is not turned. The glyph texture has three values for each pixel, side by side: the coverage
// of the red, the green and the blue part, from 0 to 1.

layout(set = 0, binding = 0) uniform sampler2D glyphs;

// emp_draw_text.c describes these values.
layout(location = 0) in flat ivec4 image;  // x and y in the glyph texture, width and height in pixels
layout(location = 2) in flat vec2 offset;  // from the position of the pixel to its position in the image
layout(location = 3) in flat vec4 color;   // not multiplied by its alpha

// The new value of a pixel is: pixel + old value * (1 - opacity), for each of the four channels.
layout(location = 0, index = 0) out vec4 pixel; // multiplied by the opacity
layout(location = 0, index = 1) out vec4 opacity;

void main()
{
    ivec2 position = ivec2(floor(gl_FragCoord.xy + offset));
    ivec2 texel = image.xy + ivec2(position.x * 3, position.y);
    vec3 coverage = vec3(texelFetch(glyphs, texel, 0).r, texelFetch(glyphs, texel + ivec2(1, 0), 0).r,
                         texelFetch(glyphs, texel + ivec2(2, 0), 0).r);
    vec3 parts = coverage * color.a;
    // An image has one alpha for its three colors. With the largest value, no color is larger than the alpha, and an
    // opaque image stays opaque.
    float alpha = max(parts.r, max(parts.g, parts.b));
    pixel = vec4(color.rgb * parts, alpha);
    opacity = vec4(parts, alpha);
}
