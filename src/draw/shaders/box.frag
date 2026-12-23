#version 450

layout(location = 0) in flat vec4 box_color;

layout(location = 0) out vec4 pixel;

void main()
{
    pixel = box_color;
}
