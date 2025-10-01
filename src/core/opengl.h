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

struct SSBO {
  SSBO(size_t size, const void* data, int index) : size(size) {
    glGenBuffers(1, &ssbo);
    glBindBuffer(GL_SHADER_STORAGE_BUFFER, ssbo);
    glBufferData(GL_SHADER_STORAGE_BUFFER, size, data, GL_DYNAMIC_READ);
    glBindBufferBase(GL_SHADER_STORAGE_BUFFER, index, ssbo);
  }
  template <typename T>
  SSBO(psl::span<T> data, int index)
      : SSBO(data.size() * sizeof(T), &data[0], index) {}
  template <typename T>
  SSBO(const psl::vector<T>& data, int index)
      : SSBO(psl::span<const T>(data), index) {}

  void update(void* data) {
    glBindBuffer(GL_SHADER_STORAGE_BUFFER, ssbo);
    glBufferSubData(GL_SHADER_STORAGE_BUFFER, 0, size, data);
  }

  size_t size;
  GLuint ssbo;
};

template <typename T>
struct Texture2D {
  Texture2D(vec2i size, int index) : size(size), index(index) {
    glGenTextures(1, &texture);
    glBindTexture(GL_TEXTURE_2D, texture);
    glTexImage2D(GL_TEXTURE_2D, 0, internal_type(), size.x, size.y, 0, format(),
                 base_type(), nullptr);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glBindTexture(GL_TEXTURE_2D, texture);
    glBindImageTexture(index, texture, 0, false, 0, GL_READ_ONLY,
                       internal_type());
  };
  static int internal_type() {
    if (psl::same_as<T, vec3>)
      return GL_RGB32F;
    else if (psl::same_as<T, vec4>)
      return GL_RGBA32F;
    else
      PINE_UNREACHABLE;
  }
  static int format() {
    if (psl::same_as<T, vec3>)
      return GL_RGB;
    else if (psl::same_as<T, vec4>)
      return GL_RGBA;
    else
      PINE_UNREACHABLE;
  }
  static int base_type() { return GL_FLOAT; }

  int width() const { return size.x; }
  int height() const { return size.y; }

  GLuint texture;
  vec2i size;
  int index;
};

template <typename T>
struct FBO {
  FBO(vec2i size, int index) : size(size), index(index) {
    glGenTextures(1, &texture);
    glBindTexture(GL_TEXTURE_2D, texture);
    glTexImage2D(GL_TEXTURE_2D, 0, internal_type(), size.x, size.y, 0, format(),
                 base_type(), nullptr);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glActiveTexture(GL_TEXTURE0 + index);
    glBindTexture(GL_TEXTURE_2D, texture);
    glBindImageTexture(index, texture, 0, false, 0, GL_READ_ONLY,
                       internal_type());

    glGenFramebuffers(1, &fbo);
    glBindFramebuffer(GL_FRAMEBUFFER, fbo);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D,
                           texture, 0);
    CHECK(glCheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE);
  }
  void bind() { glBindFramebuffer(GL_FRAMEBUFFER, fbo); }
  static void bind_main() { glBindFramebuffer(GL_FRAMEBUFFER, 0); }

  static int internal_type() {
    if (psl::same_as<T, vec3>)
      return GL_RGB32F;
    else if (psl::same_as<T, vec4>)
      return GL_RGBA32F;
    else
      PINE_UNREACHABLE;
  }
  static int format() {
    if (psl::same_as<T, vec3>)
      return GL_RGB;
    else if (psl::same_as<T, vec4>)
      return GL_RGBA;
    else
      PINE_UNREACHABLE;
  }
  static int base_type() { return GL_FLOAT; }

  int width() const { return size.x; }
  int height() const { return size.y; }

  GLuint texture;
  GLuint fbo;
  vec2i size;
  int index;
};

template <typename T>
struct TextureImage {
  TextureImage(vec2i size, int index) : size(size), index(index) {
    glGenTextures(1, &texture);
    glBindTexture(GL_TEXTURE_2D, texture);
    glTexImage2D(GL_TEXTURE_2D, 0, internal_type(), size.x, size.y, 0, format(),
                 base_type(), nullptr);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glActiveTexture(GL_TEXTURE0 + index);
    glBindTexture(GL_TEXTURE_2D, texture);
    glBindImageTexture(index, texture, 0, false, 0, GL_READ_WRITE,
                       internal_type());
  }

  static int internal_type() {
    if (psl::same_as<T, vec3>)
      return GL_RGB32F;
    else if (psl::same_as<T, vec4>)
      return GL_RGBA32F;
    else
      PINE_UNREACHABLE;
  }
  static int format() {
    if (psl::same_as<T, vec3>)
      return GL_RGB;
    else if (psl::same_as<T, vec4>)
      return GL_RGBA;
    else
      PINE_UNREACHABLE;
  }
  static int base_type() { return GL_FLOAT; }

  int width() const { return size.x; }
  int height() const { return size.y; }

  GLuint texture;
  GLuint fbo;
  vec2i size;
  int index;
};

template <typename T>
struct Texture1D {
  Texture1D(const psl::vector<T>& data, int index) : index(index) {
    glGenTextures(1, &texture);
    glBindTexture(GL_TEXTURE_1D, texture);
    glTexImage1D(GL_TEXTURE_1D, 0, internal_type(), data.size(), 0, format(),
                 base_type(), data.data());
    glTexParameteri(GL_TEXTURE_1D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_1D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_1D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_1D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glActiveTexture(GL_TEXTURE0 + index);
    glBindTexture(GL_TEXTURE_1D, texture);
    glBindImageTexture(index, texture, 0, false, 0, GL_READ_ONLY,
                       internal_type());
  };

  static int internal_type() {
    if (psl::same_as<T, vec3>)
      return GL_RGB32F;
    else if (psl::same_as<T, vec4>)
      return GL_RGBA32F;
    else if (psl::same_as<T, vec3i>)
      return GL_RGB32I;
    else if (psl::same_as<T, vec4i>)
      return GL_RGBA32I;
    else
      PINE_UNREACHABLE;
  }
  static int format() {
    if (psl::same_as<T, vec3>)
      return GL_RGB;
    else if (psl::same_as<T, vec4>)
      return GL_RGBA;
    else if (psl::same_as<T, vec3i>)
      return GL_RGB_INTEGER;
    else if (psl::same_as<T, vec4i>)
      return GL_RGBA_INTEGER;
    else
      PINE_UNREACHABLE;
  }
  static int base_type() {
    if (psl::same_as<T, vec3>)
      return GL_FLOAT;
    else if (psl::same_as<T, vec4>)
      return GL_FLOAT;
    else if (psl::same_as<T, vec3i>)
      return GL_INT;
    else if (psl::same_as<T, vec4i>)
      return GL_INT;
    else
      PINE_UNREACHABLE;
  }

  GLuint texture;
  int index;
};

}  // namespace pine