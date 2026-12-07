#version 330 core

layout(points) in;
layout(triangle_strip, max_vertices = 64) out;

in vec3 vPosition[];
in vec3 vTail[];

uniform mat4 uView;
uniform mat4 uProjection;
uniform int uCrumbCount;
uniform float uCrumbSize;
uniform float uCrumbSpread;
uniform float uCrumbAlpha;

out vec2 gUV;
out vec4 gColor;

const vec3 CRUST_COLOR = vec3(0.85, 0.58, 0.28);
const vec3 INSIDE_COLOR = vec3(0.98, 0.88, 0.65);

float hash(vec3 p)
{
    p = fract(p * 0.1031);
    p += dot(p, p.yzx + 33.33);
    return fract((p.x + p.y) * p.z);
}

void emitCorner(vec3 center, vec3 offset, vec2 uv, vec4 color)
{
    gUV = uv;
    gColor = color;
    gl_Position = uProjection * uView * vec4(center + offset, 1.0);
    EmitVertex();
}

void emitCrumb(vec3 center, float size, vec4 color, vec3 right, vec3 up)
{
    vec3 r = right * size;
    vec3 u = up * size;
    emitCorner(center, -r - u, vec2(-1.0, -1.0), color);
    emitCorner(center, r - u, vec2(1.0, -1.0), color);
    emitCorner(center, -r + u, vec2(-1.0, 1.0), color);
    emitCorner(center, r + u, vec2(1.0, 1.0), color);
    EndPrimitive();
}

void main()
{
    vec3 right = vec3(uView[0][0], uView[1][0], uView[2][0]);
    vec3 up = vec3(uView[0][1], uView[1][1], uView[2][1]);
    int count = min(uCrumbCount, 16);
    for (int i = 0; i < count; i++)
    {
        float seed = float(gl_PrimitiveIDIn) * 17.0 + float(i);
        float t = (float(i) + hash(vec3(seed, 1.0, 2.0))) / float(count);
        vec3 scatter = vec3(hash(vec3(seed, 3.0, 4.0)), hash(vec3(seed, 5.0, 6.0)), hash(vec3(seed, 7.0, 8.0))) - 0.5;
        vec3 center = vPosition[0] + vTail[0] * t + scatter * uCrumbSpread * (0.4 + t);
        float size = uCrumbSize * (1.0 - 0.6 * t) * (0.6 + 0.8 * hash(vec3(seed, 9.0, 10.0)));
        vec3 base = mix(CRUST_COLOR, INSIDE_COLOR, hash(vec3(seed, 11.0, 12.0)));
        emitCrumb(center, size, vec4(base, uCrumbAlpha * (1.0 - t)), right, up);
    }
}
