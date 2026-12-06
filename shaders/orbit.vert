#version 330 core

layout(location = 0) in vec3 aPosition;
layout(location = 4) in mat4 aInstanceModel;

uniform mat4 uView;
uniform mat4 uProjection;

void main()
{
    gl_Position = uProjection * uView * aInstanceModel * vec4(aPosition, 1.0);
}
