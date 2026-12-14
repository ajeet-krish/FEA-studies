#pragma once
#include "fea_types.hpp"
#include <string>

// ==========================================================================
// GMSH .MSH (v4.1 ASCII) IMPORTER
// Supports T3 (type 2), T6 (type 9), T4 (type 4), H8 (type 5), T10 (type 11)
// Populates Mesh::surface_sets and Mesh::node_sets from $PhysicalNames
// ==========================================================================

namespace gmsh_io {

Mesh load_msh(const std::string& filepath);

}  // namespace gmsh_io
