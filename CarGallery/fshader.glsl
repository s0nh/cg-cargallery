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

// ---- PBR (PbrMaterial 이 설정, usePBR 이 꺼져 있으면 기존 Phong 경로)
uniform bool usePBR;
uniform float metallic;
uniform float roughness;
uniform float transparency;
const float PI = 3.14159265;

// 정면 반사율 F0: 비금속은 4%, 금속은 자기 색
vec3 baseReflectance(vec3 base)
{
	return mix(vec3(0.04), base, metallic);
}

// Cook-Torrance BRDF = 확산 + D*G*F / (4 nl nv)
vec3 cookTorrance(vec3 n, vec3 v, vec3 l, vec3 base)
{
	vec3 h = normalize(l + v);
	float nl = max(dot(n, l), 0.0);
	float nv = max(dot(n, v), 0.0001);
	float nh = max(dot(n, h), 0.0);

	// D (GGX): 거칠수록 하이라이트가 넓고 흐려진다
	float a2 = pow(roughness, 4.0);
	float d = nh * nh * (a2 - 1.0) + 1.0;
	float D = a2 / (PI * d * d);

	// G (Smith-Schlick): 미세면끼리 가리는 정도
	float k = (roughness + 1.0) * (roughness + 1.0) / 8.0;
	float G = (nl / (nl * (1.0 - k) + k)) * (nv / (nv * (1.0 - k) + k));

	// F (Fresnel-Schlick): 비스듬히 볼수록 반사가 강해진다
	vec3 F = baseReflectance(base);
	F += (1.0 - F) * pow(1.0 - max(dot(h, v), 0.0), 5.0);

	vec3 specular = D * G * F / (4.0 * nl * nv + 0.0001);
	vec3 diffuse = (1.0 - F) * (1.0 - metallic) * base / PI;
	// 조명 색이 1/PI 없는 Phong 식에 맞춰져 있어 PI 를 곱해 밝기를 맞춘다
	return (diffuse + specular) * PI;
}

// 주변광: 확산은 ambient, 거울반사는 큐브맵 (거칠수록 흐린 밉 레벨)
vec3 pbrAmbient(vec3 n, vec3 v, vec3 base)
{
	vec3 F0 = baseReflectance(base);
	vec3 F = F0 + (max(vec3(1.0 - roughness), F0) - F0) * pow(1.0 - max(dot(n, v), 0.0), 5.0);

	float maxLod = log2(float(textureSize(envMap, 0).x));
	vec3 env = textureLod(envMap, reflect(-v, n), roughness * maxLod).rgb;
	env = mix(ambient, env, envStrength);  // 큐브맵을 굽는 동안에는 ambient 로 대신

	return (1.0 - F) * (1.0 - metallic) * ambient * base + F * env;
}

// 유리: 정면은 투명하고, 비스듬히 볼수록 반사가 강해져 불투명해진다
float pbrAlpha(vec3 n, vec3 v)
{
	float fresnel = 0.04 + 0.96 * pow(1.0 - max(dot(n, v), 0.0), 5.0);
	return 1.0 - transparency * (1.0 - fresnel);
}
// ----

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

	vec3 color = usePBR ? pbrAmbient(n, v, base) : ambient * base;
	for (int i = 0; i < numLights; i++) {
		vec3 toLight = lights[i].position - worldPos;
		float dist = length(toLight);
		vec3 l = toLight / dist;
		float ndotl = dot(n, l);
		if (ndotl <= 0.0) continue;

		float spot = smoothstep(lights[i].cosOuter, lights[i].cosInner, dot(-l, lights[i].direction));
		float att = 1.0 / (1.0 + 0.045 * dist + 0.0075 * dist * dist);
		float shadow = lights[i].shadowLayer >= 0 ? shadowFactor(lights[i].shadowLayer, n, l) : 1.0;

		if (usePBR) {
			color += lights[i].color * (spot * att * shadow) * ndotl * cookTorrance(n, v, l, base);
			continue;
		}

		vec3 h = normalize(l + v);
		float spec = pow(max(dot(n, h), 0.0), shininess) * specularStrength;
		color += lights[i].color * (spot * att * shadow) * (ndotl * base + spec);
	}

	if (!usePBR && reflectivity > 0.0) {
		float f = reflectivity + (1.0 - reflectivity) * pow(1.0 - max(dot(n, v), 0.0), 5.0);
		vec3 env = texture(envMap, reflect(-v, n)).rgb;
		color = mix(color, env, f * envStrength);
	}

	fColor = vec4(color, usePBR ? pbrAlpha(n, v) : 1.0);
}
