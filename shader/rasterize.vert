#version 450 core

layout(location = 0) in vec3 in_pos;
layout(location = 1) in vec3 in_normal;
layout(location = 2) in vec2 in_uv;

out vec3 position;
out vec3 normal;
out vec2 uv;

uniform mat4 view;
uniform mat4 projection;

void main() {
  gl_Position = projection * view * vec4(in_pos, 1);
  position = in_pos;
  normal = in_normal;
  uv = in_uv;
}