#include <core/vecmath.h>
#include <core/fileio.h>
#include <core/log.h>

#include <psl/fstream.h>

#include <tiny_gltf/tiny_gltf.h>

namespace pine {

psl::string read_string_file(psl::string_view filename) {
  auto file = psl::ScopedFile(filename, psl::ios::in);
  if (!file.is_open()) SEVERE("Unable to open file `", filename, '`');
  size_t size = file.size();
  auto str = psl::string(file.size());
  file.read(&str[0], size);
  return str;
}
void write_string_file(psl::string_view filename, psl::string_view content) {
  auto file = psl::ScopedFile(filename, psl::ios::out);
  if (!file.is_open()) WARNING("Unable to create file `", filename, '`');
  file.write(content.data(), content.size());
}

void merge(psl::vector<vec3> &vertices, psl::vector<vec3u32> &indices,
           const psl::vector<vec3> &new_vertices,
           const psl::vector<vec3u32> &new_indices) {
  auto offset = vertices.size();
  for (auto face : new_indices) indices.push_back(face + vec3u32(offset));
  vertices.insert_range(vertices.end(), new_vertices);
}
static mat4 q2m(float a, float b, float c, float d) {
  return {a * a + b * b - c * c - d * d,
          2 * b * c - 2 * a * d,
          2 * b * d + 2 * a * c,
          0,
          2 * b * c + 2 * a * d,
          a * a - b * b + c * c - d * d,
          2 * c * d - 2 * a * b,
          0,
          2 * b * d - 2 * a * c,
          2 * c * d + 2 * a * b,
          a * a - b * b - c * c + d * d,
          0,
          0,
          0,
          0,
          1};
}
Mesh load_mesh(void *tiny_gltf_model) {
  auto scene = MeshData();
  auto &model = *(tinygltf::Model *)tiny_gltf_model;
  tinygltf::TinyGLTF gltf_ctx;

  auto process_node = [&](auto &me, tinygltf::Node &node,
                          mat4 transform) -> void {
    if (auto &m = node.matrix; m.size() == 16)
      transform =
          transform *
          transpose(mat4(m[0], m[1], m[2], m[3], m[4], m[5], m[6], m[7], m[8],
                         m[9], m[10], m[11], m[12], m[13], m[14], m[15]));
    if (auto &T = node.translation; T.size() == 3)
      transform = transform * translate(T[0], T[1], T[2]);
    if (auto &R = node.rotation; R.size() == 4)
      transform = transform * q2m(R[3], R[0], R[1], R[2]);
    if (auto &S = node.scale; S.size() == 3)
      transform = transform * scale(S[0], S[1], S[2]);

    DEBUG(node.name.c_str());
    if (node.mesh >= 0)
      for (const auto &primitive : model.meshes[node.mesh].primitives) {
        auto mesh = MeshData();
        const auto &indicesAccessor = model.accessors[primitive.indices];
        const auto &indicesBbufferView =
            model.bufferViews[indicesAccessor.bufferView];
        const auto &indicesBuffer = model.buffers[indicesBbufferView.buffer];
        const auto indicesPtr = indicesBuffer.data.data() +
                                indicesBbufferView.byteOffset +
                                indicesAccessor.byteOffset;
        const auto indexByteSize =
            indicesAccessor.ByteStride(indicesBbufferView);
        CHECK(indexByteSize == 2 || indexByteSize == 4);
        if (primitive.mode != TINYGLTF_MODE_TRIANGLES) PINE_UNREACHABLE;
        CHECK(indicesAccessor.componentType ==
                  TINYGLTF_COMPONENT_TYPE_UNSIGNED_BYTE ||
              indicesAccessor.componentType ==
                  TINYGLTF_COMPONENT_TYPE_UNSIGNED_SHORT ||
              indicesAccessor.componentType ==
                  TINYGLTF_COMPONENT_TYPE_UNSIGNED_INT);
        if (indexByteSize == 1) {
          auto ptr = (uint8_t *)indicesPtr;
          for (size_t i = 0; i < indicesAccessor.count; i += 3)
            mesh.indices.push_back({ptr[i], ptr[i + 1], ptr[i + 2]});
        } else if (indexByteSize == 2) {
          auto ptr = (uint16_t *)indicesPtr;
          for (size_t i = 0; i < indicesAccessor.count; i += 3)
            mesh.indices.push_back({ptr[i], ptr[i + 1], ptr[i + 2]});
        } else {
          auto ptr = (uint32_t *)indicesPtr;
          for (size_t i = 0; i < indicesAccessor.count; i += 3)
            mesh.indices.push_back({ptr[i], ptr[i + 1], ptr[i + 2]});
        }

        for (const auto &attribute : primitive.attributes) {
          const auto accessor = model.accessors[attribute.second];
          const auto &bufferView = model.bufferViews[accessor.bufferView];
          const auto &buffer = model.buffers[bufferView.buffer];
          const auto data =
              buffer.data.data() + bufferView.byteOffset + accessor.byteOffset;
          if (attribute.first == "POSITION") {
            if (accessor.type != TINYGLTF_TYPE_VEC3)
              SEVERE("[FIleIO][TinyGLTF]Expect position data to be vec3");
            switch (accessor.componentType) {
              case TINYGLTF_COMPONENT_TYPE_FLOAT: {
                auto ptr = (vec3 *)data;
                for (size_t i = 0; i < accessor.count; i++)
                  mesh.vertices.push_back(ptr[i]);
              } break;
              case TINYGLTF_COMPONENT_TYPE_DOUBLE: {
                auto ptr = (vec3d *)data;
                for (size_t i = 0; i < accessor.count; i++)
                  mesh.vertices.push_back(ptr[i]);
              } break;
              default:
                PINE_UNREACHABLE;
                break;
            }
          } else if (attribute.first == "NORMAL") {
            if (accessor.type != TINYGLTF_TYPE_VEC3)
              SEVERE("[FIleIO][TinyGLFT]Expect normal data to be vec3");
            switch (accessor.componentType) {
              case TINYGLTF_COMPONENT_TYPE_FLOAT: {
                auto ptr = (vec3 *)data;
                for (size_t i = 0; i < accessor.count; i++)
                  mesh.normals.push_back(ptr[i]);
              } break;
              case TINYGLTF_COMPONENT_TYPE_DOUBLE: {
                auto ptr = (vec3d *)data;
                for (size_t i = 0; i < accessor.count; i++)
                  mesh.normals.push_back(ptr[i]);
              } break;
              default:
                PINE_UNREACHABLE;
                break;
            }
          } else if (attribute.first == "TEXCOORD_0") {
            if (accessor.type != TINYGLTF_TYPE_VEC2)
              SEVERE("[FIleIO][TinyGLFT]Expect texcoord data to be vec2");
            switch (accessor.componentType) {
              case TINYGLTF_COMPONENT_TYPE_FLOAT: {
                auto ptr = (vec2 *)data;
                for (size_t i = 0; i < accessor.count; i++)
                  mesh.texcoords.push_back(ptr[i]);
              } break;
              case TINYGLTF_COMPONENT_TYPE_DOUBLE: {
                auto ptr = (vec2d *)data;
                for (size_t i = 0; i < accessor.count; i++)
                  mesh.texcoords.push_back(ptr[i]);
              } break;
              default:
                PINE_UNREACHABLE;
            }
          }
        }

        mesh.apply(transform);
        scene.merge(mesh);
      }

    for (auto node_index : node.children)
      me(me, model.nodes[node_index], transform);
  };

  for (auto &&scene : model.scenes)
    for (auto node_index : scene.nodes)
      process_node(process_node, model.nodes[node_index], mat4::identity());

  return Mesh(scene);
}
Mesh load_mesh(psl::string filename) {
  tinygltf::Model model;
  tinygltf::TinyGLTF gltf_ctx;
  std::string err, warn;

  gltf_ctx.SetStoreOriginalJSONForExtrasAndExtensions(true);
  auto ret = gltf_ctx.LoadBinaryFromFile(&model, &err, &warn, filename.c_str());
  if (!warn.empty()) WARNING("[FileIO]", warn.c_str());
  if (!err.empty()) SEVERE("[FileIO]", err.c_str());
  if (!ret) SEVERE("[FIleIO]Unable to create scene from GLTF file");

  return load_mesh(&model);
}

}  // namespace pine
