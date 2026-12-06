#version 330 core

layout(location = 0) in vec3 aPosition;
layout(location = 1) in vec3 aNormal;
layout(location = 2) in vec2 aUV;
layout(location = 3) in vec3 aColor;
layout(location = 4) in mat4 aInstanceModel;
layout(location = 8) in vec3 aInstanceColor;
layout(location = 9) in vec2 aInstanceMaterial;

uniform mat4 uView;
uniform mat4 uProjection;

out vec3 vWorldPosition;
out vec3 vNormal;
out vec2 vUV;
out vec3 vColor;
flat out float vTextureLayer;
flat out float vEmission;

void main()
{
    vec4 worldPosition = aInstanceModel * vec4(aPosition, 1.0);
    vWorldPosition = worldPosition.xyz;
    vNormal = mat3(aInstanceModel) * aNormal;
    vUV = aUV;
    vColor = aColor * aInstanceColor;
    vTextureLayer = aInstanceMaterial.x;
    vEmission = aInstanceMaterial.y;
    gl_Position = uProjection * uView * worldPosition;
}
