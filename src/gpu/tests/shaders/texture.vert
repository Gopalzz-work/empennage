#version 450

// Draws a texture into the full viewport.

layout(location = 0) out vec2 position; // from 0 to 1

void main()
{
    position = vec2(gl_VertexIndex & 1, gl_VertexIndex >> 1);
    gl_Position = vec4(position * 2.0 - 1.0, 0.0, 1.0);
}
