#version 450

// Removes the pixels of a layer that are outside a rounded box. It has the vertex shader of the boxes.

#extension GL_GOOGLE_include_directive : require
#include "shape.glsl"

// emp_draw_box.c describes these values.
layout(location = 0) in flat vec4 box; // the center and one half of the size
layout(location = 2) in flat vec3 radii_and_blur;

layout(location = 0) out vec4 pixel; // The alpha multiplies the pixel of the layer.

void main()
{
    pixel = vec4(box_coverage(gl_FragCoord.xy - box.xy, box.zw, radii_and_blur.x));
}
