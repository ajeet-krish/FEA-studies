SetFactory("OpenCASCADE");

// Motorsport Suspension Upright / Wheel Hub Knuckle (7075-T6, meters)
// Central wheel-bearing hub + upper/lower wishbone towers + steering arm + twin caliper ears

// Central wheel-bearing hub
Cylinder(1) = {0.0, 0.0, 0.0, 0.0, 0.0, 0.036, 0.052, 2*Pi};

// Upper wishbone tower & ball-joint boss
Box(2) = {-0.018, 0.035, 0.004, 0.036, 0.072, 0.026};
Cylinder(3) = {0.0, 0.105, 0.004, 0.0, 0.0, 0.026, 0.018, 2*Pi};

// Lower wishbone arm & ball-joint boss
Box(4) = {-0.020, -0.097, 0.004, 0.040, 0.062, 0.026};
Cylinder(5) = {0.0, -0.095, 0.004, 0.0, 0.0, 0.026, 0.020, 2*Pi};

// Steering tie-rod arm & boss
Box(6) = {-0.035, -0.013, 0.006, 0.070, 0.026, 0.022};
Rotate {{0.0, 0.0, 1.0}, {0.0, 0.0, 0.0}, -Atan2(0.015, 0.060)} { Volume{6}; }
Translate {0.065, -0.0175, 0.0} { Volume{6}; }
Cylinder(7) = {0.095, -0.025, 0.006, 0.0, 0.0, 0.022, 0.016, 2*Pi};

// Twin rear brake caliper ears & bosses
Box(8) = {-0.035, -0.012, 0.006, 0.070, 0.024, 0.022};
Rotate {{0.0, 0.0, 1.0}, {0.0, 0.0, 0.0}, -Atan2(0.032, 0.052)} { Volume{8}; }
Translate {-0.056, 0.036, 0.0} { Volume{8}; }
Cylinder(9) = {-0.082, 0.052, 0.006, 0.0, 0.0, 0.022, 0.016, 2*Pi};

Box(10) = {-0.035, -0.012, 0.006, 0.070, 0.024, 0.022};
Rotate {{0.0, 0.0, 1.0}, {0.0, 0.0, 0.0}, Atan2(0.032, 0.052)} { Volume{10}; }
Translate {-0.056, -0.036, 0.0} { Volume{10}; }
Cylinder(11) = {-0.082, -0.052, 0.006, 0.0, 0.0, 0.022, 0.016, 2*Pi};

BooleanUnion(50) = { Volume{1}; Delete; }{ Volume{2:11}; Delete; };

// Subtracted bores & 3 CNC weight-relief lightening cutouts
Cylinder(60) = { 0.000,  0.000, -0.002, 0.0, 0.0, 0.042, 0.030, 2*Pi};
Cylinder(61) = { 0.000,  0.105, -0.002, 0.0, 0.0, 0.042, 0.006, 2*Pi};
Cylinder(62) = { 0.000, -0.095, -0.002, 0.0, 0.0, 0.042, 0.007, 2*Pi};
Cylinder(63) = { 0.095, -0.025, -0.002, 0.0, 0.0, 0.042, 0.005, 2*Pi};
Cylinder(64) = {-0.082,  0.052, -0.002, 0.0, 0.0, 0.042, 0.005, 2*Pi};
Cylinder(65) = {-0.082, -0.052, -0.002, 0.0, 0.0, 0.042, 0.005, 2*Pi};
Cylinder(66) = { 0.000,  0.072, -0.002, 0.0, 0.0, 0.042, 0.008, 2*Pi};
Cylinder(67) = { 0.000, -0.068, -0.002, 0.0, 0.0, 0.042, 0.008, 2*Pi};
Cylinder(68) = { 0.066, -0.018, -0.002, 0.0, 0.0, 0.042, 0.008, 2*Pi};

BooleanDifference(100) = { Volume{50}; Delete; }{ Volume{60:68}; Delete; };

vols() = Volume "*";
Physical Volume("al7075") = {vols()};

surfs() = Surface "*";
Physical Surface("boundary_faces") = {surfs()};

Mesh.CharacteristicLengthMin = 0.0030;
Mesh.CharacteristicLengthMax = 0.0100;
Mesh.CharacteristicLengthFromCurvature = 10;
Mesh.HighOrderOptimize = 2;
Mesh.ElementOrder = 2;
Mesh.SecondOrderIncomplete = 1;
