#pragma once
#include <core/opengl.h>

namespace pine {

struct Camera {
  Camera(float aspect_ratio) : aspect_ratio(aspect_ratio) {}
  mat4 get_view_matrix() const {
    return inverse(look_at(position, position + get_direction()));
  }
  mat4 get_projection_matrix() const {
    auto scale = 1 / psl::tan(fov / 2);
    auto x = vec4(scale / aspect_ratio, 0, 0, 0);
    auto y = vec4(0, scale, 0, 0);
    auto z = vec4(0, 0, 1, -2 * znear);
    auto w = vec4(0, 0, 1, 0);
    return transpose(mat4(x, y, z, w));
  }
  vec3 get_direction() const {
    return {psl::sin(yaw) * psl::cos(pitch), psl::sin(pitch),
            psl::cos(yaw) * psl::cos(pitch)};
  }
  vec3 get_pitch_axis() const { return {psl::cos(yaw), 0, -psl::sin(yaw)}; }
  vec2 fov_scale() const { return vec2(psl::tan(fov / 2) * aspect_ratio, psl::tan(fov / 2)); }

  vec3 position;
  float yaw = 0;    // -pi -- pi
  float pitch = 0;  // -pi/2 -- pi/2
  float fov = 0.5f;
  float aspect_ratio = 1;
  float znear = 0.01f;
};

struct MeshData {
  psl::vector<float> gen_vbo_data() const;
  void assign_normals_and_texcoords();
  void merge(const MeshData& mesh);
  MeshData& apply(mat4 m);

  psl::vector<vec3> vertices;
  psl::vector<vec3> normals;
  psl::vector<vec2> texcoords;
  psl::vector<vec3u32> indices;
};

struct Mesh {
  Mesh(const MeshData& data);
  // ~Mesh() { glDeleteBuffers(1, &ebo); }
  // Mesh(Mesh&& rhs) : ebo(psl::exchange(rhs.ebo, 0)) {}

  void draw() {
    glBindVertexArray(vao);
    glDrawElements(GL_TRIANGLES, num_triangles * 3, GL_UNSIGNED_INT, nullptr);
  }

  GLuint ebo = 0;
  GLuint vao = 0;
  GLuint vbo = 0;
  int num_triangles = 0;
};

}  // namespace pine
