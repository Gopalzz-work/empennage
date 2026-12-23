#version 450

// Blurs the source in one direction. It can also make the source smaller: one pixel of the result is then the mean of a
// block of the source. The weight of a block decreases with its distance, as in the blur of LVGL.

layout(set = 0, binding = 0) uniform sampler2D pixels;

// emp_draw_blur.c describes these values.
layout(location = 0) in flat vec4 area;
layout(location = 1) in flat vec4 source; // x, y, width and height in the texture
layout(location = 2) in flat vec4 box;    // the number of blocks on each side
layout(location = 3) in flat vec4 values; // the direction, the size of a block, and the factor of the weight

layout(location = 0) out vec4 result;

// The filter of the texture gives the mean of four pixels if the position is the corner between them.
vec4 block_mean(vec2 position, int block_size)
{
    int count = max(block_size / 2, 1);
    float first = block_size > 1 ? 1.0 : 0.5;
    vec4 sum = vec4(0.0);
    for (int y = 0; y < count; y++) {
        for (int x = 0; x < count; x++) {
            vec2 pixel = clamp(position + first + 2.0 * vec2(x, y), vec2(0.5), source.zw - 0.5);
            sum += textureLod(pixels, (source.xy + pixel) / vec2(textureSize(pixels, 0)), 0.0);
        }
    }
    return sum / float(count * count);
}

void main()
{
    vec2 direction = values.xy;
    int block_size = int(values.z);
    vec2 block = floor(gl_FragCoord.xy - area.xy);
    int count = int(box.x);
    vec4 sum = block_mean(block * values.z, block_size);
    float weight = 1.0;
    float weights = 1.0;
    for (int i = 1; i <= count; i++) {
        vec2 step_to_block = float(i) * direction;
        weight *= values.w;
        sum += weight * (block_mean((block - step_to_block) * values.z, block_size) +
                         block_mean((block + step_to_block) * values.z, block_size));
        weights += 2.0 * weight;
    }
    result = sum / weights;
}
