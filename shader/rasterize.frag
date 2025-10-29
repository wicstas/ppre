#version 450 core

layout(location = 0) out vec3 out_color;
layout(location = 1) out vec3 out_normal;

in vec3 position;
in vec3 normal;
in vec2 uv;

ivec2 frag_coord = ivec2(gl_FragCoord.xy);

vec3 Lp = vec3(0, 10, 0);
vec3 Lc = vec3(10);
vec3 Ld = normalize(vec3(1, 3, 1));

void main() {
  float d = length(Lp - position);
  vec3 color = vec3(0.9);

  out_color = color;
  out_normal = normal;
}