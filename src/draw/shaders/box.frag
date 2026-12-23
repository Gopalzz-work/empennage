#version 450

// Draws a rounded box, minus a rounded hole. This one shape is a fill, a border, an outline or a shadow:
//   fill:   no hole
//   border: the hole is the area inside the border
//   shadow: the box has a blur, and the hole is the area below the widget

// emp_draw_box.c describes these values.
layout(location = 0) in flat vec4 box;            // the center and one half of the size, in display pixels
layout(location = 1) in flat vec4 hole;           // the same. A negative size is no hole.
layout(location = 2) in flat vec3 radii_and_blur; // the radius of the box, the radius of the hole, and the blur
layout(location = 3) in flat vec4 start_color;    // not multiplied by its alpha
layout(location = 4) in flat vec4 end_color;
layout(location = 5) in flat vec3 gradient;       // The position is x * gradient.x + y * gradient.y + gradient.z.

layout(location = 0) out vec4 pixel; // multiplied by its alpha

const int ROW_COUNT = 8; // The largest error of a shadow is 3 / 255 of its opacity.

// Returns how much of the pixel is in the rounded box, from 0 to 1. The distance from the center of the pixel to the
// edge gives a smooth edge that is one pixel wide. position is relative to the center of the box.
float coverage(vec2 position, vec2 half_size, float radius)
{
    vec2 corner = abs(position) - half_size + radius;
    float edge_distance = length(max(corner, 0.0)) + min(max(corner.x, corner.y), 0.0) - radius;
    return clamp(0.5 - edge_distance, 0.0, 1.0);
}

// The blur filter has the shape of a triangle that ends at -blur and at blur. It is equal to two box filters, one after
// the other, as in the software renderer of LVGL. Returns the part of the filter from its start to the position.
float filter_part(float position, float blur)
{
    float relative = clamp(position / blur, -1.0, 1.0);
    float rest = 1.0 - abs(relative);
    return relative < 0.0 ? 0.5 * rest * rest : 1.0 - 0.5 * rest * rest;
}

// Returns the blur of a line that goes from -half_length to half_length.
float blurred_line(float position, float half_length, float blur)
{
    return filter_part(position + half_length, blur) - filter_part(position - half_length, blur);
}

// Returns the distance from the center of a circle to its edge, at a position on the other axis.
float circle_edge(float position, float radius)
{
    float inside = clamp(position, 0.0, radius);
    return sqrt(radius * radius - inside * inside);
}

// Returns the blurred rounded box. Each row of the box is a line, and the sum of the blurred rows is the result. The
// rows in the middle have an equal result, thus a formula gives their sum. Only the rows near a corner need the loop.
float blurred_box(vec2 center_distance, vec2 half_size, float radius, float blur)
{
    vec2 position = abs(center_distance);
    vec2 corner = half_size - radius; // the center of the corner circle
    float equal_end = corner.y + circle_edge(position.x + blur - corner.x, radius);
    float last_end = corner.y + circle_edge(position.x - blur - corner.x, radius); // The filter reaches no later row.
    float sum = blurred_line(position.x, half_size.x, blur) * blurred_line(position.y, equal_end, blur);
    for (int side = 0; side < 2; side++) {
        float y = side == 0 ? position.y : -position.y;
        float first = max(equal_end, y - blur);
        float row_height = (min(last_end, y + blur) - first) / float(ROW_COUNT);
        for (int i = 0; i < ROW_COUNT && row_height > 0.0; i++) {
            float row = first + (float(i) + 0.5) * row_height;
            float row_half_length = corner.x + circle_edge(row - corner.y, radius);
            float weight = max(1.0 - abs(y - row) / blur, 0.0) / blur;
            sum += blurred_line(position.x, row_half_length, blur) * weight * row_height;
        }
    }
    return sum;
}

void main()
{
    vec2 position = gl_FragCoord.xy; // the center of the pixel
    float blur = radii_and_blur.z;
    float visible = 1.0 - coverage(position - hole.xy, hole.zw, radii_and_blur.y);
    if (blur <= 0.0) {
        // The difference is correct if the hole is inside the box. Where the edges cross, one pixel has a small error.
        visible = max(visible + coverage(position - box.xy, box.zw, radii_and_blur.x) - 1.0, 0.0);
    } else if (visible > 0.0) {
        visible *= blurred_box(position - box.xy, box.zw, radii_and_blur.x, blur);
    }
    vec4 color = mix(start_color, end_color, clamp(dot(vec3(position, 1.0), gradient), 0.0, 1.0));
    pixel = vec4(color.rgb * color.a, color.a) * visible;
}
