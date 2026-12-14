#pragma once
#include "fea_types.hpp"
#include "postprocess.hpp"
#include <string>
#include <vector>

// ==========================================================================
// VTK EXPORT -- XML UnstructuredGrid (.vtu) writer for ParaView
// ==========================================================================

namespace vtk_export {

void write_vtu(
    const std::string& filepath,
    const Mesh& m,
    const std::vector<double>& u,
    const std::vector<postprocess::ElementStress>& stresses = {},
    const std::vector<double>& temperature = {});

}  // namespace vtk_export
