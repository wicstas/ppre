#include <core/opengl.h>
#include <core/fileio.h>

using namespace pine;
int main(int argc, char const* argv[]) {
  auto window = GLWindow(vec2(1280, 720), "Window");

  auto rasterizer = GLProgram("shader/rasterize.vert", "shader/rasterize.frag");
  auto hbao = GLProgram("shader/quad.vert", "shader/hbao.frag");
  auto fbo = FBO();
  auto color = Texture(window.size, 0, GL_RGBA32F, GL_RGBA, GL_FLOAT);
  auto normal = Texture(window.size, 1, GL_RGBA32F, GL_RGBA, GL_FLOAT);
  auto depth = Texture(window.size, 2, GL_DEPTH_COMPONENT24, GL_DEPTH_COMPONENT,
                       GL_FLOAT);
  color.bind_to_image_unit(0);
  normal.bind_to_image_unit(1);
  fbo.attach(GL_COLOR_ATTACHMENT0, color);
  fbo.attach(GL_COLOR_ATTACHMENT1, normal);
  fbo.attach(GL_DEPTH_ATTACHMENT, depth);
  fbo.finalize();
  auto vao = VAO({vec2(0, 1), vec2(0, 0), vec2(1, 1), vec2(1, 0)}, 0);
  auto mesh = load_mesh("scenes/room.glb");
  auto quad =
      VAO(psl::vector_of(0.0f, 1.0f, 1.0f, 1.0f, 1.0f, 0.0f, 0.0f, 0.0f), 0, 2);

  auto camera = Camera((float)window.size.x / window.size.y);
  camera.fov = 0.8f;
  camera.position = vec3(-4, 2, 0);
  const auto speed_ = 0.005f;

  auto timer = Timer();
  int n = 30, i = 0;
  float delta_t_interval = 0;
  while (!window.should_close()) {
    window.update(false);

    fbo.bind();
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    rasterizer.use();
    rasterizer.set_uniform("view", camera.get_view_matrix());
    rasterizer.set_uniform("projection", camera.get_projection_matrix());
    mesh.draw();

    fbo.bind_main();
    hbao.use();
    hbao.set_uniform("znear", camera.znear);
    hbao.set_uniform("view", (mat3)camera.get_view_matrix());
    hbao.set_uniform("fov", camera.fov_scale());
    glDisable(GL_DEPTH_TEST);
    quad.bind();
    glDrawArrays(GL_TRIANGLE_FAN, 0, 6);
    glEnable(GL_DEPTH_TEST);

    auto delta_t = timer.reset();
    delta_t_interval += delta_t;
    auto speed = speed_ * delta_t;
    if (window.is_key_pressed(GLFW_KEY_LEFT_SHIFT)) speed *= 5;
    if (window.is_key_pressed(GLFW_KEY_LEFT_CONTROL)) speed /= 5;
    if (window.is_key_pressed(GLFW_KEY_D))
      camera.position += camera.get_pitch_axis() * speed;
    if (window.is_key_pressed(GLFW_KEY_A))
      camera.position -= camera.get_pitch_axis() * speed;
    if (window.is_key_pressed(GLFW_KEY_W))
      camera.position += camera.get_direction() * speed;
    if (window.is_key_pressed(GLFW_KEY_S))
      camera.position -= camera.get_direction() * speed;
    if (window.is_key_pressed(GLFW_KEY_Q))
      camera.position += vec3(0, 1, 0) * speed;
    if (window.is_key_pressed(GLFW_KEY_E))
      camera.position -= vec3(0, 1, 0) * speed;
    if (auto offset = window.cursor_offset(); offset != vec2()) {
      camera.pitch += offset.y * 0.01f;
      camera.yaw += offset.x * 0.01f;
      camera.pitch = psl::clamp(camera.pitch, -Pi / 2, Pi / 2);
    }

    if (i++ % n == 0)
      glfwSetWindowTitle(
          window.ptr(),
          psl::to_string(n * 1000 / psl::exchange(delta_t_interval, 0))
              .substr(0, 5)
              .c_str());
  }
}
