#version 330 core

in vec2 gUV;
in vec4 gColor;

out vec4 FragColor;

void main()
{
    float distanceFromCenter = length(gUV);
    if (distanceFromCenter > 1.0)
    {
        discard;
    }
    float softness = 1.0 - smoothstep(0.5, 1.0, distanceFromCenter);
    FragColor = vec4(gColor.rgb, gColor.a * softness);
}
