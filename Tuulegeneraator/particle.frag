#version 330 core

in vec4 vColor;
out vec4 FragColor;

void main()
{
	vec2 uv = gl_PointCoord * 2.0 - 1.0;
	float r2 = dot(uv, uv);

	if (r2 > 1.0)
	{
		discard;
	}

	float softEdge = 1.0 - smoothstep(0.60, 1.00, r2);
	float coreGlow = exp(-2.4 * r2);

	FragColor = vec4(vColor.rgb, vColor.a * softEdge * coreGlow);
}
