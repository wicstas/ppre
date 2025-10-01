#include <core/opengl.h>
#include <core/fileio.h>

namespace pine {

GLWindow::GLWindow(vec2i size, psl::string title) : size(size) {
  glfwSetErrorCallback(+[](int, const char* description) {
    SEVERE("GLFW Error: ", description);
  });
  if (!glfwInit()) SEVERE("Unable to initialize GLFW");

  glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
  glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 0);
  // glfwWindowHint(GLFW_SAMPLES, 4);

  window = glfwCreateWindow(size.x, size.y, title.c_str(), nullptr, nullptr);
  if (window == nullptr) SEVERE("GLFW: unable to create window");
  glfwMakeContextCurrent(window);
  glfwSwapInterval(0);
  // glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);
  if (gladLoadGL() == 0) SEVERE("GLAD: unable to load GL function address");

  glEnable(GL_DEBUG_OUTPUT);
  glDebugMessageCallback(
      [](GLenum source, GLenum, GLuint, GLenum severity, GLsizei,
         const GLchar* message, const void*) {
        if (source != GL_DEBUG_SOURCE_SHADER_COMPILER)
          if (severity == GL_DEBUG_SEVERITY_MEDIUM ||
              severity == GL_DEBUG_SEVERITY_HIGH)
            SEVERE("GL: ", message);
      },
      0);

  // glEnable(GL_MULTISAMPLE);
  glEnable(GL_DEPTH_TEST);
  glClearColor(0, 0, 0, 0);
}
GLWindow::~GLWindow() { glfwDestroyWindow(window); }

void GLWindow::update(bool clear_framebuffer) const {
  glfwPollEvents();

  glfwSwapBuffers(window);
  if (clear_framebuffer) glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
}

bool GLWindow::should_close() const { return glfwWindowShouldClose(window); }

bool GLWindow::is_key_pressed(int key) const {
  return glfwGetKey(window, key) == GLFW_PRESS;
}
vec2 GLWindow::cursor_pos() const {
  double x, y;
  glfwGetCursorPos(window, &x, &y);
  y = size.y - 1 - y;
  return {x, y};
}
vec2 GLWindow::cursor_offset() const {
  auto p = cursor_pos();
  auto offset = last_cursor_pos ? p - *last_cursor_pos : vec2();
  last_cursor_pos = p;
  return offset;
}

GLShader::GLShader(Type type, psl::string content) {
  switch (type) {
    case Vertex:
      shader = glCreateShader(GL_VERTEX_SHADER);
      break;
    case Fragment:
      shader = glCreateShader(GL_FRAGMENT_SHADER);
      break;
    case Compute:
      shader = glCreateShader(GL_COMPUTE_SHADER);
      break;
    default:
      PINE_UNREACHABLE;
  }
  auto length = int(content.size());
  const char* content_array[]{content.c_str()};
  glShaderSource(shader, 1, content_array, &length);
  glCompileShader(shader);

  char info[1024];
  GLsizei info_length;
  glGetShaderInfoLog(shader, 1024, &info_length, info);
  if (info_length) SEVERE("GL shader:\n", info);
}

GLProgram::GLProgram(const GLShader& compute_shader) {
  program = glCreateProgram();
  glAttachShader(program, compute_shader.shader);
  glLinkProgram(program);

  char info[1024];
  GLsizei info_length;
  glGetProgramInfoLog(program, 1024, &info_length, info);
  if (info_length) SEVERE("GL program: ", info);

  glDetachShader(program, compute_shader.shader);

  glUseProgram(program);
}
GLProgram::GLProgram(const GLShader& vshader, const GLShader& fshader) {
  program = glCreateProgram();
  glAttachShader(program, vshader.shader);
  glAttachShader(program, fshader.shader);
  glLinkProgram(program);

  char info[1024];
  GLsizei info_length;
  glGetProgramInfoLog(program, 1024, &info_length, info);
  if (info_length) SEVERE("GL program: ", info);

  glDetachShader(program, vshader.shader);
  glDetachShader(program, fshader.shader);

  glUseProgram(program);
}
GLProgram::GLProgram(psl::string_view vs_path, psl::string_view fs_path)
    : GLProgram(GLShader(GLShader::Vertex, read_string_file(vs_path)),
                GLShader(GLShader::Fragment, read_string_file(fs_path))) {}

void GLProgram::set_uniform(const char* name, int value) const {
  auto loc = glGetUniformLocation(program, name);
  if (loc == -1) WARNING("GLProgram: uniform `", name, "` not found");
  glUniform1i(loc, value);
}
void GLProgram::set_uniform(const char* name, float value) const {
  auto loc = glGetUniformLocation(program, name);
  if (loc == -1) WARNING("GLProgram: uniform `", name, "` not found");
  glUniform1f(loc, value);
}
void GLProgram::set_uniform(const char* name, vec2 value) const {
  auto loc = glGetUniformLocation(program, name);
  if (loc == -1) WARNING("GLProgram: uniform `", name, "` not found");
  glUniform2f(loc, value[0], value[1]);
}
void GLProgram::set_uniform(const char* name, vec2i value) const {
  auto loc = glGetUniformLocation(program, name);
  if (loc == -1) WARNING("GLProgram: uniform `", name, "` not found");
  glUniform2i(loc, value[0], value[1]);
}
void GLProgram::set_uniform(const char* name, vec3 value) const {
  auto loc = glGetUniformLocation(program, name);
  if (loc == -1) WARNING("GLProgram: uniform `", name, "` not found");
  glUniform3f(loc, value[0], value[1], value[2]);
}
void GLProgram::set_uniform(const char* name, mat4 value) const {
  auto loc = glGetUniformLocation(program, name);
  if (loc == -1) WARNING("GLProgram: uniform `", name, "` not found");
  glUniformMatrix4fv(loc, 1, false, &value[0][0]);
}
void GLProgram::set_uniform(const char* name, mat3 value) const {
  auto loc = glGetUniformLocation(program, name);
  if (loc == -1) WARNING("GLProgram: uniform `", name, "` not found");
  glUniformMatrix3fv(loc, 1, false, &value[0][0]);
}

VAO::VAO(psl::span<const float> data, int index, int attrib_size) {
  glCreateBuffers(1, &vbo);
  glBindBuffer(GL_ARRAY_BUFFER, vbo);
  auto size = sizeof(float) * data.size();
  glBufferData(GL_ARRAY_BUFFER, size, &data[0], GL_STATIC_DRAW);

  glCreateVertexArrays(1, &vao);
  bind();
  glEnableVertexAttribArray(index);
  glVertexAttribPointer(index, attrib_size, GL_FLOAT, GL_FALSE, 0, nullptr);
}
VAO::~VAO() {
  glDeleteBuffers(1, &vbo);
  glDeleteVertexArrays(1, &vao);
}

}  // namespace pine