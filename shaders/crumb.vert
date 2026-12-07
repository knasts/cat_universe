#version 330 core

layout(location = 0) in vec3 aPosition;
layout(location = 1) in vec3 aTail;

out vec3 vPosition;
out vec3 vTail;

void main()
{
    vPosition = aPosition;
    vTail = aTail;
    gl_Position = vec4(aPosition, 1.0);
}
