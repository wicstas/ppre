#version 450 core

layout(location = 0) in vec3 in_pos;
layout(location = 1) in vec3 in_normal;
layout(location = 2) in vec2 in_uv;
out vec3 Pos;
out vec3 Normal;
out vec2 UV;

uniform mat4 view;
uniform mat4 projection;

void main() {
  gl_Position = projection * view * vec4(in_pos, 1);
  Pos = in_pos;
  Normal = in_normal;
  UV = in_uv;
}