#version 330 core

in vec3 vDirection;

uniform samplerCube uSkybox;
uniform float uSkyBrightness;

out vec4 FragColor;

void main()
{
    FragColor = vec4(texture(uSkybox, vDirection).rgb * uSkyBrightness, 1.0);
}
