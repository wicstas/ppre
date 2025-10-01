#include <core/scene.h>

namespace pine {

psl::vector<float> MeshData::gen_vbo_data() const {
  auto n = vertices.size();
  CHECK_EQ(n, normals.size());
  CHECK_EQ(n, texcoords.size());
  auto arr = psl::vector<float>(n * (3 + 3 + 2), psl::vector<float>::reserve_size);
  for (size_t i = 0; i < n; i++) {
    arr.push_back(vertices[i][0], vertices[i][1], vertices[i][2]);
    arr.push_back(normals[i][0], normals[i][1], normals[i][2]);
    arr.push_back(texcoords[i][0], texcoords[i][1]);
  }
  return arr;
}
void MeshData::assign_normals_and_texcoords() {
  if (normals.size() == 0) {
    normals.resize(vertices.size());
    for (auto face : indices) {
      auto v0 = vertices[face[0]];
      auto v1 = vertices[face[1]];
      auto v2 = vertices[face[2]];
      normals[face[0]] = normals[face[1]] = normals[face[2]] =
          normalize(cross(v1 - v0, v2 - v0));
    }
  }
  if (texcoords.size() == 0) {
    texcoords.resize(vertices.size());
    for (auto face : indices) {
      texcoords[face[0]] = {0, 0};
      texcoords[face[1]] = {1, 0};
      texcoords[face[2]] = {0, 1};
    }
  }
}
void MeshData::merge(const MeshData& mesh) {
  assign_normals_and_texcoords();
  auto offset = vertices.size();
  for (auto face : mesh.indices) indices.push_back(face + vec3u32(offset));
  vertices.insert_range(vertices.end(), mesh.vertices);
  normals.insert_range(normals.end(), mesh.normals);
  texcoords.insert_range(texcoords.end(), mesh.texcoords);
  assign_normals_and_texcoords();
}
MeshData& MeshData::apply(mat4 m) {
  for (auto& v : vertices) v = m * v;

  auto m3 = transpose(inverse(mat3(m)));
  for (auto& n : normals) n = normalize(m3 * n);
  return *this;
}

Mesh::Mesh(const MeshData& mesh) : num_triangles(mesh.indices.size()) {
  glCreateVertexArrays(1, &vao);
  glBindVertexArray(vao);

  auto vbo_data = mesh.gen_vbo_data();
  LOG(num_triangles, ' ',vbo_data.size());
  glCreateBuffers(1, &vbo);
  glBindBuffer(GL_ARRAY_BUFFER, vbo);
  glBufferData(GL_ARRAY_BUFFER, vbo_data.byte_size(), vbo_data.data(),
               GL_STATIC_DRAW);

  glEnableVertexAttribArray(0);
  glEnableVertexAttribArray(1);
  glEnableVertexAttribArray(2);
  glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 32, (void*)0);
  glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 32, (void*)12);
  glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, 32, (void*)24);

  glGenBuffers(1, &ebo);
  glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ebo);
  glBufferData(GL_ELEMENT_ARRAY_BUFFER, mesh.indices.byte_size(),
               mesh.indices.data(), GL_STATIC_DRAW);
}

}  // namespace pine
