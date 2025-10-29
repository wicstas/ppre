#version 450 core

out vec3 out_color;

in vec2 uv;

layout(binding = 0) uniform sampler2D t_color;
layout(binding = 1) uniform sampler2D t_normal;
layout(binding = 2) uniform sampler2D t_depth;

uniform mat3 view;
uniform vec2 fov;
uniform float znear;

uvec3 pcg3d(uvec3 v) {
    v = v * 1664525u + 1013904223u;
    v.x += v.y*v.z;
    v.y += v.z*v.x;
    v.z += v.x*v.y;
    v ^= v >> 16u;
    v.x += v.y*v.z;
    v.y += v.z*v.x;
    v.z += v.x*v.y;
    return uvec3(v.x, v.y, v.z);
}
vec3 rand(vec2 co, float seed) {
	uvec3 u = pcg3d(uvec3(floatBitsToUint(co.x), floatBitsToUint(co.y), uint(seed)));
	return vec3(u) / float(~0u);
}
float sqr(float x) { return x * x; }

const float PI = 3.14159265;
const float PI2 = PI * 2;

vec2 ndc_to_uv(vec2 ndc) {
  return (ndc + 1) / 2;
}
vec2 project(vec3 v){
  return v.xy / fov / v.z;
}
vec3 position_at(vec2 uv) {
  vec2 ndc = uv * 2 - 1;
  float non_linear_depth = texture(t_depth, uv).x;
  float z = znear / (1 - non_linear_depth);

  return z * vec3(ndc * fov, 1);
}

void main() {
  vec3 color = texture(t_color, uv).xyz;
  vec3 normal = texture(t_normal, uv).xyz;

  vec3 p = position_at(uv);
  vec3 n = view * normal;

  float n_slices = 10;
  float step_size = 1.0 / 10;
  float R = 1;

	float occlusion = 0.;
	for(float i = 0.; i < n_slices; i++) {
		vec3 u = rand(uv, i);
		float phi = PI2 * (i + u.x) / n_slices;
		vec3 T = vec3(cos(phi), sin(phi), 0);
    float c0 = dot(n, T);
    float sin_tangent = c0 / sqrt(sqr(c0) + sqr(n.z));
		vec2 uv_end = ndc_to_uv(project(p + R * T));

		float sin_horizon = -1;
		float max_len = 0;
		for(float t = 1e-4 + step_size * u.y; t < 1.; t += step_size) {
      vec2 sample_uv = mix(uv, uv_end, t);
      if(sample_uv.x < 0 || sample_uv.y < 0 || sample_uv.x >= 1 || sample_uv.y >= 1)
        break;
      vec3 sample_p = position_at(sample_uv);
			vec3 v = sample_p - p;
			float len = length(v);

			if(len > R)
				continue;

			v = normalize(T * dot(v, T) + vec3(0, 0, v.z));
			if(-v.z > sin_horizon) {
				sin_horizon = -v.z;
				max_len = len;
			}
		}

		  occlusion += (1 - sqr(max_len / R)) * (sin_horizon + sin_tangent);
	}

	color *= 1 - max(occlusion, 0) / n_slices;

  out_color = pow(color, vec3(1 / 2.2));
}