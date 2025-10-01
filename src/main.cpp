#include <core/opengl.h>
#include <core/fileio.h>

using namespace pine;
int main(int argc, char const* argv[]) {
  auto window = GLWindow(vec2(1280, 720) * 2, "Window");

  auto program = GLProgram("shader/basic.vert", "shader/basic.frag");
  auto vao = VAO({vec2(0, 1), vec2(0, 0), vec2(1, 1), vec2(1, 0)}, 0);
  auto mesh = load_mesh("scenes/sponza.glb");

  auto camera = Camera((float)window.size.x / window.size.y);
  camera.position = vec3(-4, 2, 0);
  const auto speed_ = 0.01f;

  auto timer = Timer();
  while (!window.should_close()) {
    window.update();

    mesh.draw();

    auto delta_t = timer.reset();
    auto speed = speed_ * delta_t;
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

    program.set_uniform("view", camera.get_view_matrix());
    program.set_uniform("projection", camera.get_projection_matrix());

    static int i = 0;
    if (i++ % 15 == 0) LOG(int(1000 / delta_t));
  }
}
