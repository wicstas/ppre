#version 450 core

layout(location = 0) in vec2 in_pos;

out vec2 uv;

void main() {
  gl_Position = vec4(in_pos * 2 - 1, 0, 1);
  uv = in_pos;
}