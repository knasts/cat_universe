#version 330 core

in vec3 vWorldPosition;
in vec3 vNormal;
in vec2 vUV;
in vec3 vColor;

out vec4 FragColor;

struct PointLight
{
    vec3 position;
    vec3 color;
    float constant;
    float linear;
    float quadratic;
};

uniform PointLight uPointLight;
uniform sampler2D uTexture;
uniform vec3 uViewPosition;
uniform vec3 uEmissiveColor;
uniform float uAmbientStrength;
uniform float uSpecularStrength;
uniform float uShininess;

vec3 calculatePointLight(PointLight light, vec3 normal, vec3 viewDirection)
{
    vec3 toLight = light.position - vWorldPosition;
    float distanceToLight = length(toLight);
    vec3 lightDirection = toLight / distanceToLight;
    float attenuation = 1.0 / (light.constant + light.linear * distanceToLight + light.quadratic * distanceToLight * distanceToLight);
    float diffuse = max(dot(normal, lightDirection), 0.0);
    vec3 halfway = normalize(lightDirection + viewDirection);
    float specular = diffuse > 0.0 ? pow(max(dot(normal, halfway), 0.0), uShininess) * uSpecularStrength : 0.0;
    return light.color * (diffuse + specular) * attenuation;
}

void main()
{
    vec3 albedo = texture(uTexture, vUV).rgb * vColor;
    vec3 normal = normalize(vNormal);
    vec3 viewDirection = normalize(uViewPosition - vWorldPosition);
    vec3 lighting = vec3(uAmbientStrength) + calculatePointLight(uPointLight, normal, viewDirection);
    vec3 emissive = albedo * uEmissiveColor;
    FragColor = vec4(albedo * lighting + emissive, 1.0);
}
