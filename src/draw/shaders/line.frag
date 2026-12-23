#version 450

// Draws a line, an arc or a triangle. The distance from the center of the pixel to the edge gives a smooth edge.

#extension GL_GOOGLE_include_directive : require
#include "shape.glsl"

// Each kind of shape has its own values in first, second and third. emp_draw_line.c writes them.
layout(location = 0) in flat vec4 first;
layout(location = 1) in flat vec4 second;
layout(location = 2) in flat vec4 third;
layout(location = 3) in flat vec4 start_color; // not multiplied by its alpha
layout(location = 4) in flat vec4 end_color;
layout(location = 5) in flat vec3 gradient;    // The position is x * gradient.x + y * gradient.y + gradient.z.
layout(location = 6) in flat uint kind;

layout(location = 0) out vec4 pixel; // multiplied by its alpha

const uint KIND_LINE = 0;
const uint KIND_ARC = 1;

// first: the two ends. second: one half of the width, the length of a dash, the length of a dash and its gap (0: no
// dashes), and the start of the dashes. third: 1 for a round start, 1 for a round end.
float line_coverage(vec2 position)
{
    vec2 along = first.zw - first.xy;
    float line_length = length(along);
    vec2 direction = along / line_length;
    vec2 relative = position - first.xy;
    float distance_along = dot(relative, direction);
    float half_width = second.x;
    if (second.z > 0.0 && mod(dot(position, abs(direction)) + second.w, second.z) >= second.y) {
        return 0.0;
    }
    if (distance_along < 0.0 && third.x > 0.0) {
        return edge_coverage(length(relative) - half_width);
    }
    if (distance_along > line_length && third.y > 0.0) {
        return edge_coverage(length(position - first.zw) - half_width);
    }
    float side = abs(dot(relative, vec2(-direction.y, direction.x))) - half_width;
    float start = third.x > 0.0 ? 1.0 : edge_coverage(-distance_along);
    float end = third.y > 0.0 ? 1.0 : edge_coverage(distance_along - line_length);
    return min(edge_coverage(side), min(start, end));
}

// first: the center, the outer radius and the inner radius (0 or less: no hole). second: the directions of the start and
// of the end. third: 1 if the arc is a full ring, 1 if its angle is more than 180 degrees, 1 for round ends.
float arc_coverage(vec2 position)
{
    vec2 relative = position - first.xy;
    float center_distance = length(relative);
    float ring = center_distance - first.z;
    if (first.w > 0.0) {
        ring = max(ring, first.w - center_distance);
    }
    float visible = edge_coverage(ring);
    if (third.x > 0.0) {
        return visible;
    }
    // The angles go clockwise. A distance is negative on the side of the arc.
    float start = dot(relative, vec2(second.y, -second.x));
    float end = dot(relative, vec2(-second.w, second.z));
    visible = min(visible, edge_coverage(third.y > 0.0 ? min(start, end) : max(start, end)));
    if (third.z > 0.0) {
        float middle = (first.z + first.w) * 0.5;
        float end_radius = (first.z - first.w) * 0.5;
        float to_circle = min(length(relative - second.xy * middle), length(relative - second.zw * middle));
        visible = max(visible, edge_coverage(to_circle - end_radius));
    }
    return visible;
}

// Returns the distance to the line from a to b. It is negative on the right side.
float side_distance(vec2 position, vec2 a, vec2 b)
{
    vec2 along = normalize(b - a);
    return dot(position - a, vec2(along.y, -along.x));
}

// first and second.xy: the corners in clockwise order
float triangle_coverage(vec2 position)
{
    float inside = side_distance(position, first.xy, first.zw);
    inside = max(inside, side_distance(position, first.zw, second.xy));
    return edge_coverage(max(inside, side_distance(position, second.xy, first.xy)));
}

void main()
{
    vec2 position = gl_FragCoord.xy; // the center of the pixel
    float visible = kind == KIND_LINE  ? line_coverage(position)
                    : kind == KIND_ARC ? arc_coverage(position)
                                       : triangle_coverage(position);
    pixel = gradient_color(position, start_color, end_color, gradient) * visible;
}
