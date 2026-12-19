#version 330 core

// Outputs colors in RGBA
out vec4 FragColor;

// Imports the current position from the Vertex Shader
in vec3 crntPos;
// Imports the normal from the Vertex Shader
in vec3 Normal;
// Imports the color from the Vertex Shader
in vec3 color;
// Imports the texture coordinates from the Vertex Shader
in vec2 texCoord;

// Gets the Texture Units from the main function
uniform sampler2D diffuse0;
uniform sampler2D specular0;
uniform bool hasDiffuseMap;
uniform bool hasSpecularMap;

uniform vec4 fallbackDiffuseColor;
uniform float fallbackSpecularStrength;

uniform float materialMetallicFactor;
uniform float materialRoughnessFactor;

// Gets the color of the light from the main function
uniform vec4 lightColor;
// Gets the position of the light from the main function
uniform vec3 lightPos;
// Gets the position of the camera from the main function
uniform vec3 camPos;

// Directional light controls
uniform vec3 dirLightDirection;
uniform float dirLightStrength;

vec4 getDiffuseColor()
{
	if (hasDiffuseMap)
	{
		return texture(diffuse0, texCoord);
	}
	return fallbackDiffuseColor;
}

float getSpecularStrength()
{
	float f0 = mix(0.04, 1.0, clamp(materialMetallicFactor, 0.0, 1.0));
	if (hasSpecularMap)
	{
		f0 *= texture(specular0, texCoord).b;
	}
	return f0;
}

float getShininess()
{
	float r = clamp(materialRoughnessFactor, 0.04, 1.0);

	if (hasSpecularMap)
	{
		r = clamp(r * texture(specular0, texCoord).g, 0.04, 1.0);
	}
	return mix(256.0, 4.0, r);
}

vec4 pointLight()
{
	vec3 lightVec = lightPos - crntPos;

	float dist = length(lightVec);
	float a = 1.0;
	float b = 0.3;
	float inten = 1.0f / (a * dist * dist + b * dist + 1.0f);

	float ambient = 0.20f;

	vec3 normal = normalize(Normal);
	vec3 lightDirection = normalize(lightVec);
	float diffuse = max(dot(normal, lightDirection), 0.0f);

	float specularLight = 0.50f;
	vec3 viewDirection = normalize(camPos - crntPos);
	vec3 reflectionDirection = reflect(-lightDirection, normal);
	float specAmount = pow(max(dot(viewDirection, reflectionDirection), 0.0f), getShininess());
	float specular = specAmount * specularLight;

	return (getDiffuseColor() * (diffuse * inten + ambient) + getSpecularStrength() * specular * inten) * lightColor;
}

vec4 direcLight()
{
	float ambient = 0.18f;

	vec3 normal = normalize(Normal);
	vec3 lightDirection = normalize(-dirLightDirection);
	float diffuse = max(dot(normal, lightDirection), 0.0f);

	float specularLight = 0.40f;
	vec3 viewDirection = normalize(camPos - crntPos);
	vec3 reflectionDirection = reflect(-lightDirection, normal);
	float specAmount = pow(max(dot(viewDirection, reflectionDirection), 0.0f), getShininess());
	float specular = specAmount * specularLight;

	return (getDiffuseColor() * (diffuse + ambient) + getSpecularStrength() * specular) * lightColor * dirLightStrength;
}

vec4 spotLight()
{
	float outerCone = 0.90f;
	float innerCone = 0.95f;

	float ambient = 0.20f;

	vec3 normal = normalize(Normal);
	vec3 lightDirection = normalize(lightPos - crntPos);
	float diffuse = max(dot(normal, lightDirection), 0.0f);

	float specularLight = 0.50f;
	vec3 viewDirection = normalize(camPos - crntPos);
	vec3 reflectionDirection = reflect(-lightDirection, normal);
	float specAmount = pow(max(dot(viewDirection, reflectionDirection), 0.0f), getShininess());
	float specular = specAmount * specularLight;

	float angle = dot(vec3(0.0f, -1.0f, 0.0f), -lightDirection);
	float inten = clamp((angle - outerCone) / (innerCone - outerCone), 0.0f, 1.0f);

	return (getDiffuseColor() * (diffuse * inten + ambient) + getSpecularStrength() * specular * inten) * lightColor;
}

float near = 0.1f;
float far = 500.f;

float linearizeDepth(float depth)
{
	return (2.0 * near * far) / (far + near - (depth * 2.0 - 1.0) * (far - near));
}

float logisticDepth(float depth, float steepness, float offset)
{
	float zVal = linearizeDepth(depth);
	return 1.0 / (1.0 + exp(-steepness * (zVal - offset)));
}

float logisticDepth(float depth)
{
	return logisticDepth(depth, 0.5, 5.0);
}

void main()
{
	// Sun-like directional light as the base light.
	vec4 directLightColor = direcLight();
	// Keep a little point light contribution for nearby highlights.
	vec4 pointLightColor = pointLight() * 0.25f;
	vec4 litColor = directLightColor + pointLightColor;

	float depth01 = clamp(linearizeDepth(gl_FragCoord.z) / far, 0.0f, 1.0f);
	float depthFade = mix(1.0f, 0.65f, depth01);

	FragColor = vec4(litColor.rgb * depthFade, litColor.a);
}
