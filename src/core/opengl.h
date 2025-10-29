#pragma once
#define GLFW_INCLUDE_NONE
#include <ext/GLFW/glfw3.h>
#include <ext/glad/glad.h>

#include <core/vecmath.h>
#include <core/log.h>

#include <psl/span.h>

namespace pine {

struct GLWindow {
  GLWindow(vec2i size, psl::string title);
  ~GLWindow();
  GLWindow(GLWindow&&) = delete;

  void update(bool clear_framebuffer = true) const;
  bool should_close() const;
  bool is_key_pressed(int key) const;
  vec2 cursor_pos() const;
  vec2 cursor_offset() const;

  GLFWwindow* ptr() { return window; }

  vec2i size;

 private:
  GLFWwindow* window;
  mutable psl::optional<vec2> last_cursor_pos;
};

struct GLShader {
  enum Type { Vertex, Fragment, Compute };
  GLShader(Type type, psl::string content);
  ~GLShader() { glDeleteShader(shader); }
  GLShader(GLShader&&) = delete;

  GLuint shader;
};

struct GLProgram {
  GLProgram(const GLShader& compute_shader);
  GLProgram(const GLShader& vshader, const GLShader& fshader);
  GLProgram(psl::string_view vs_path, psl::string_view fs_path);
  ~GLProgram() { glDeleteProgram(program); }
  GLProgram(GLProgram&&) = delete;

  void use() const { glUseProgram(program); }

  int get_location(const char* name)const;
  void set_uniform(const char* name, int value) const;
  void set_uniform(const char* name, float value) const;
  void set_uniform(const char* name, vec2 value) const;
  void set_uniform(const char* name, vec2i value) const;
  void set_uniform(const char* name, vec3 value) const;
  void set_uniform(const char* name, mat4 value) const;
  void set_uniform(const char* name, mat3 value) const;
  GLuint program;
};

struct VAO {
  VAO(psl::span<const float> data, int index, int attrib_size);
  VAO(psl::span<const vec2> data, int index)
      : VAO({&data[0][0], data.size() * 2}, index, 2) {}
  VAO(psl::span<const vec3> data, int index)
      : VAO({&data[0][0], data.size() * 3}, index, 3) {}
  ~VAO();
  VAO(VAO&& rhs)
      : vbo(psl::exchange(rhs.vbo, 0)), vao(psl::exchange(rhs.vao, 0)) {}

  void bind() const { glBindVertexArray(vao); }

  GLuint vbo = 0;
  GLuint vao = 0;
};

GLuint create_texture(vec2i size, int index, GLenum internal_type,
                             GLenum format, GLenum base_type);

struct Texture {
  Texture(vec2i size, int index, GLenum internal_type, GLenum format,
          GLenum base_type);

  void bind_to_image_unit(int location);

  GLenum internal_type;
  GLenum format;
  GLenum base_type;

  int width() const { return size.x; }
  int height() const { return size.y; }

  GLuint texture;
  vec2i size;
  int index;
};

struct FBO {
  FBO() {
    glGenFramebuffers(1, &fbo);
    glBindFramebuffer(GL_FRAMEBUFFER, fbo);
  }

  void attach(GLenum attachment_type, const Texture& texture);
  void finalize();
  void bind() { glBindFramebuffer(GL_FRAMEBUFFER, fbo); }
  static void bind_main() { glBindFramebuffer(GL_FRAMEBUFFER, 0); }

  GLuint fbo;
  psl::vector<GLenum> attachments;
};

}  // namespace pine