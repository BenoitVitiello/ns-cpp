#version 330 core

layout(location = 0) in vec2 a_position;

uniform float u_point_size;

void main()
{
    gl_PointSize = u_point_size;
    gl_Position = vec4(a_position, 0.0, 1.0);
}
