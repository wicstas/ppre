#pragma once
#include<core/scene.h>

#include <psl/string.h>

namespace pine {

psl::string read_string_file(psl::string_view filename);
void write_string_file(psl::string_view filename, psl::string_view content);
Mesh load_mesh(psl::string filename);

}  // namespace pine
