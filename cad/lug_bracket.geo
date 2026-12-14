SetFactory("OpenCASCADE");

// Aerospace 7075-T6 Lug / Clevis Bracket (units: meters)
// Rectangular base: 0 <= x <= 0.06, -0.025 <= y <= 0.025, 0 <= z <= 0.016
// Circular ear: center (0.06, 0, 0), R_o = 0.025, thickness = 0.016
// Pin bore: center (0.06, 0, 0), R_i = 0.012

Box(1) = {0.0, -0.025, 0.0, 0.060, 0.050, 0.016};
Cylinder(2) = {0.060, 0.0, 0.0, 0.0, 0.0, 0.016, 0.025};
BooleanUnion(3) = { Volume{1}; Delete; }{ Volume{2}; Delete; };

Cylinder(4) = {0.060, 0.0, -0.002, 0.0, 0.0, 0.020, 0.012};
BooleanDifference(5) = { Volume{3}; Delete; }{ Volume{4}; Delete; };

Physical Volume("lug_solid") = {5};
Physical Surface("fixed_base") = Surface In BoundingBox{-1e-5, -0.026, -1e-5, 1e-5, 0.026, 0.017};
Physical Surface("pin_bore") = Surface In BoundingBox{0.0475, -0.0125, -1e-4, 0.0725, 0.0125, 0.0161};

Mesh.CharacteristicLengthMin = 0.004;
Mesh.CharacteristicLengthMax = 0.0065;
Mesh.ElementOrder = 2;
Mesh.SecondOrderIncomplete = 1;
