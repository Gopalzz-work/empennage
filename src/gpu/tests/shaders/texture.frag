#version 450

layout(push_constant) uniform Constants {
    float nearest; // 1: read the nearest pixel, 0: use the filter
} constants;

layout(set = 0, binding = 0) uniform sampler2D image;

layout(location = 0) in vec2 position;

layout(location = 0) out vec4 pixel;

void main()
{
    ivec2 nearest = ivec2(position * vec2(textureSize(image, 0)));
    pixel = constants.nearest > 0.5 ? texelFetch(image, nearest, 0) : texture(image, position);
}
