#version 330

in vec3 worldPos;
in vec3 normal;
in vec2 uv;
out vec4 fColor;

// ---- 공동 규약: 광원 / 텍스처 유닛 (0 marble, 1 shadow, 2 env, 3 decal)
#define MAX_LIGHTS 8
struct Light
{
	vec3 position;
	vec3 color;
	vec3 direction;
	float cosInner;
	float cosOuter;
	int shadowLayer;
};
uniform Light lights[MAX_LIGHTS];
uniform int numLights;
uniform mat4 lightSpace[MAX_LIGHTS];
uniform sampler2DArray shadowMaps;
uniform samplerCube envMap;
uniform float envStrength;
uniform sampler2D marbleTex;
uniform sampler2D decalMask;
uniform vec3 viewPos;
uniform vec3 ambient;
// ----

uniform vec3 objectColor;
uniform bool useMarble;
uniform bool useDecal;
uniform float shininess;
uniform float specularStrength;
uniform float reflectivity;

float shadowFactor(int layer, vec3 n, vec3 l)
{
	// 비스듬한 면의 acne를 줄이려고 법선 방향으로 조금 밀어서 조회
	vec3 offset = n * 0.02 * (1.0 - dot(n, l) * 0.5);
	vec4 p = lightSpace[layer] * vec4(worldPos + offset, 1.0);
	vec3 c = p.xyz / p.w * 0.5 + 0.5;
	if (c.z > 1.0) return 1.0;

	float bias = max(0.0008 * (1.0 - dot(n, l)), 0.0002);
	vec2 texel = 1.0 / vec2(textureSize(shadowMaps, 0).xy);
	float lit = 0.0;
	for (int x = -1; x <= 1; x++)
		for (int y = -1; y <= 1; y++) {
			float d = texture(shadowMaps, vec3(c.xy + vec2(x, y) * texel, layer)).r;
			lit += (c.z - bias > d) ? 0.0 : 1.0;
		}
	return lit / 9.0;
}

void main()
{
	vec3 n = normalize(normal);
	vec3 v = normalize(viewPos - worldPos);
	// 차 모델 일부는 같은 면이 법선만 반대로 두 겹 있어서, 보는 쪽으로 뒤집는다
	if (dot(n, v) < 0.0) n = -n;

	vec3 base = objectColor;
	if (useMarble) base = texture(marbleTex, worldPos.xz / 4.0).rgb;
	if (useDecal) {
		vec4 d = texture(decalMask, uv);
		base = mix(base, d.rgb, d.a);
	}

	vec3 color = ambient * base;
	for (int i = 0; i < numLights; i++) {
		vec3 toLight = lights[i].position - worldPos;
		float dist = length(toLight);
		vec3 l = toLight / dist;
		float ndotl = dot(n, l);
		if (ndotl <= 0.0) continue;

		float spot = smoothstep(lights[i].cosOuter, lights[i].cosInner, dot(-l, lights[i].direction));
		float att = 1.0 / (1.0 + 0.045 * dist + 0.0075 * dist * dist);
		float shadow = lights[i].shadowLayer >= 0 ? shadowFactor(lights[i].shadowLayer, n, l) : 1.0;

		vec3 h = normalize(l + v);
		float spec = pow(max(dot(n, h), 0.0), shininess) * specularStrength;
		color += lights[i].color * (spot * att * shadow) * (ndotl * base + spec);
	}

	if (reflectivity > 0.0) {
		float f = reflectivity + (1.0 - reflectivity) * pow(1.0 - max(dot(n, v), 0.0), 5.0);
		vec3 env = texture(envMap, reflect(-v, n)).rgb;
		color = mix(color, env, f * envStrength);
	}

	fColor = vec4(color, 1.0);
}
