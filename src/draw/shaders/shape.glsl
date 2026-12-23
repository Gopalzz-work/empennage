// Functions that several fragment shaders use.

// Returns how much of a pixel is in a shape, from 0 to 1. edge_distance is the distance from the center of the pixel to
// the edge of the shape, and it is negative inside. This gives a smooth edge that is one pixel wide.
float edge_coverage(float edge_distance)
{
    return clamp(0.5 - edge_distance, 0.0, 1.0);
}

// Returns how much of the pixel is in the rounded box. position is relative to the center of the box.
float box_coverage(vec2 position, vec2 half_size, float radius)
{
    vec2 corner = abs(position) - half_size + radius;
    return edge_coverage(length(max(corner, 0.0)) + min(max(corner.x, corner.y), 0.0) - radius);
}

// Returns the color of a gradient, multiplied by its alpha. The two colors are not multiplied by their alpha. The
// position in the gradient is x * gradient.x + y * gradient.y + gradient.z.
vec4 gradient_color(vec2 position, vec4 start_color, vec4 end_color, vec3 gradient)
{
    vec4 color = mix(start_color, end_color, clamp(dot(vec3(position, 1.0), gradient), 0.0, 1.0));
    return vec4(color.rgb * color.a, color.a);
}
