#version 330 core

in vec3 point_color;
out vec4 fragment_color;

void main()
{
    vec2 offset = gl_PointCoord * 2.0 - 1.0;
    if (dot(offset, offset) > 1.0)
        discard;

    fragment_color = vec4(point_color, 1.0);
}
