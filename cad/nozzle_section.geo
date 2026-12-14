SetFactory("OpenCASCADE");

// Quarter-symmetry 3D Rocket Chamber / Nozzle Wall Section (units: meters)
// Inner radius a = 0.050 m, outer radius b = 0.062 m, height L = 0.060 m
// Quarter-symmetry: x >= 0, y >= 0, 0 <= z <= L

Cylinder(1) = {0.0, 0.0, 0.0, 0.0, 0.0, 0.060, 0.062, Pi/2};
Cylinder(2) = {0.0, 0.0, -0.002, 0.0, 0.0, 0.064, 0.050, Pi/2};
BooleanDifference(3) = { Volume{1}; Delete; }{ Volume{2}; Delete; };

Physical Volume("chamber_wall") = {3};
Physical Surface("sym_x") = Surface In BoundingBox{-1e-5, 0.049, -1e-5, 1e-5, 0.063, 0.061};
Physical Surface("sym_y") = Surface In BoundingBox{0.049, -1e-5, -1e-5, 0.063, 1e-5, 0.061};
Physical Surface("sym_z") = Surface In BoundingBox{-1e-5, -1e-5, -1e-5, 0.063, 0.063, 1e-5};
Physical Surface("top_z") = Surface In BoundingBox{-1e-5, -1e-5, 0.0599, 0.063, 0.063, 0.0601};
// Inner cylindrical wall has bounding box [0, 0.050] x [0, 0.050] x [0, 0.060]
Physical Surface("inner_wall") = Surface In BoundingBox{-1e-4, -1e-4, -1e-4, 0.0501, 0.0501, 0.0601};
// Outer cylindrical wall is the remaining surface; select via all surfaces minus others, or tag directly:
// For quarter cylinder Difference(1, 2): outer wall is largest bounding box [0, 0.062] x [0, 0.062] x [0, 0.060]
// We will identify outer_wall nodes/faces by radius r = 0.062 in C++ as well as Physical Surface
Mesh.CharacteristicLengthMin = 0.004;
Mesh.CharacteristicLengthMax = 0.006;
Mesh.ElementOrder = 2;
Mesh.SecondOrderIncomplete = 1;
