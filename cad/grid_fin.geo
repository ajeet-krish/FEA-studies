SetFactory("OpenCASCADE");

// Hypersonic Titanium Grid Fin (Falcon 9 / Super Heavy style, Ti-6Al-4V, meters)
// Outer frame: 240 x 240 x 50 mm with 3x3 internal aerodynamic waffle lattice
// Actuator drive shaft along -X with root mounting gusset

Box(1) = {0.040, -0.120, -0.025, 0.240, 0.240, 0.050};
Box(2) = {0.048, -0.112, -0.028, 0.224, 0.224, 0.056};
BooleanDifference(3) = { Volume{1}; Delete; }{ Volume{2}; Delete; };

// 2 longitudinal ribs along X (y = -0.040, +0.040)
Box(4) = {0.046, -0.043, -0.025, 0.228, 0.006, 0.050};
Box(5) = {0.046,  0.037, -0.025, 0.228, 0.006, 0.050};

// 2 transverse ribs along Y (x = 0.120, 0.200)
Box(6) = {0.117, -0.114, -0.025, 0.006, 0.228, 0.050};
Box(7) = {0.197, -0.114, -0.025, 0.006, 0.228, 0.050};

// Actuator drive shaft & root mounting gusset
Cylinder(8) = {0.0, 0.0, 0.0, 0.046, 0.0, 0.0, 0.022, 2*Pi};
Box(9) = {0.020, -0.055, -0.018, 0.026, 0.110, 0.036};

BooleanUnion(20) = { Volume{3}; Delete; }{ Volume{4, 5, 6, 7, 8, 9}; Delete; };

vols() = Volume "*";
Physical Volume("ti6al4v") = {vols()};

surfs() = Surface "*";
Physical Surface("boundary_faces") = {surfs()};

Mesh.CharacteristicLengthMin = 0.0040;
Mesh.CharacteristicLengthMax = 0.0110;
Mesh.CharacteristicLengthFromCurvature = 10;
Mesh.ElementOrder = 2;
Mesh.SecondOrderIncomplete = 1;
