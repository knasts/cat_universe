#version 330 core

const int MAX_STAR_LIGHTS = 16;

in vec3 vWorldPosition;
in vec3 vNormal;
in vec2 vUV;
in vec3 vColor;
flat in float vTextureLayer;
flat in float vEmission;

out vec4 FragColor;

struct PointLight
{
    vec3 position;
    vec3 color;
    float constant;
    float linear;
    float quadratic;
};

struct DirectionalLight
{
    vec3 direction;
    vec3 color;
};

struct StarLight
{
    vec3 position;
    vec3 color;
};

uniform PointLight uPointLight;
uniform DirectionalLight uDirectionalLight;
uniform StarLight uStarLights[MAX_STAR_LIGHTS];
uniform int uStarCount;
uniform float uStarConstant;
uniform float uStarLinear;
uniform float uStarQuadratic;

uniform sampler2D uTexture;
uniform sampler2DArray uPlanetTextures;
uniform vec3 uViewPosition;
uniform vec3 uEmissiveColor;
uniform vec3 uTintColor;
uniform float uTintStrength;
uniform float uAmbientStrength;
uniform float uSpecularStrength;
uniform float uShininess;
uniform vec3 uFogColor;
uniform float uFogDensity;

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

vec3 calculateDirectionalLight(DirectionalLight light, vec3 normal, vec3 viewDirection)
{
    vec3 lightDirection = normalize(-light.direction);
    float diffuse = max(dot(normal, lightDirection), 0.0);
    vec3 halfway = normalize(lightDirection + viewDirection);
    float specular = diffuse > 0.0 ? pow(max(dot(normal, halfway), 0.0), uShininess) * uSpecularStrength : 0.0;
    return light.color * (diffuse + specular);
}

vec3 calculateStarLights(vec3 normal, vec3 viewDirection)
{
    vec3 total = vec3(0.0);
    for (int i = 0; i < uStarCount; i++)
    {
        PointLight light = PointLight(uStarLights[i].position, uStarLights[i].color, uStarConstant, uStarLinear, uStarQuadratic);
        total += calculatePointLight(light, normal, viewDirection);
    }
    return total;
}

vec3 sampleAlbedo()
{
    vec3 modelTexel = texture(uTexture, vUV).rgb;
    vec3 planetTexel = texture(uPlanetTextures, vec3(vUV, max(vTextureLayer, 0.0))).rgb;
    vec3 texel = vTextureLayer >= 0.0 ? planetTexel : modelTexel;
    return texel * vColor;
}

vec3 applyTint(vec3 albedo)
{
    float luminance = dot(albedo, vec3(0.299, 0.587, 0.114));
    vec3 tinted = uTintColor * pow(luminance, 0.5);
    return mix(albedo, tinted, uTintStrength);
}

void main()
{
    vec3 albedo = applyTint(sampleAlbedo());
    vec3 normal = normalize(vNormal);
    vec3 viewDirection = normalize(uViewPosition - vWorldPosition);
    vec3 lighting = vec3(uAmbientStrength);
    lighting += calculatePointLight(uPointLight, normal, viewDirection);
    lighting += calculateDirectionalLight(uDirectionalLight, normal, viewDirection);
    lighting += calculateStarLights(normal, viewDirection);
    vec3 emissive = albedo * (uEmissiveColor + vec3(vEmission));
    vec3 color = albedo * lighting + emissive;
    float fog = 1.0 - exp(-uFogDensity * length(uViewPosition - vWorldPosition));
    FragColor = vec4(mix(color, uFogColor, fog), 1.0);
}
