#version 450 core

out vec4 out_color;
in vec3 Pos;
in vec3 Normal;
in vec2 UV;

ivec2 frag_coord = ivec2(gl_FragCoord.xy);

vec3 Lp = vec3(0, 10, 0);
vec3 Lc = vec3(10);
vec3 Ld = normalize(vec3(1, 3, 1));

void main() {
  float d = length(Lp - Pos);
  vec3 color = vec3(max(dot(Ld, Normal), 0));

  out_color = vec4(color, 1.0);
}