SetFactory("OpenCASCADE");

// Bimetallic CubeSat / SmallSat Cold-Plate & Avionics Radiator Assembly (meters)
// Al 6061-T6 baseplate (200 x 120 x 8 mm) + 5 radiator ribs + 4 M4 corner mounting holes
// C11000 Copper heat spreader (150 x 80 x 7 mm) recessed 4 mm into bottom of baseplate

Box(1) = {0.0, 0.0, 0.0, 0.200, 0.120, 0.008};

For k In {0:4}
    y_k = 0.012 + 0.024 * k;
    Box(10 + k) = {0.006, y_k - 0.002, 0.008, 0.188, 0.004, 0.008};
EndFor

BooleanUnion(20) = { Volume{1}; Delete; }{ Volume{10:14}; Delete; };

// 4 corner M4 mounting holes
Cylinder(25) = {0.010, 0.010, -0.002, 0.0, 0.0, 0.014, 0.0025, 2*Pi};
Cylinder(26) = {0.190, 0.010, -0.002, 0.0, 0.0, 0.014, 0.0025, 2*Pi};
Cylinder(27) = {0.010, 0.110, -0.002, 0.0, 0.0, 0.014, 0.0025, 2*Pi};
Cylinder(28) = {0.190, 0.110, -0.002, 0.0, 0.0, 0.014, 0.0025, 2*Pi};

BooleanDifference(30) = { Volume{20}; Delete; }{ Volume{25:28}; Delete; };

// C11000 Copper heat spreader & mating pocket
Box(40) = {0.025, 0.020, -0.003, 0.150, 0.080, 0.007};
Box(41) = {0.025, 0.020, -0.003, 0.150, 0.080, 0.007};
BooleanDifference(35) = { Volume{30}; Delete; }{ Volume{41}; Delete; };

frags() = BooleanFragments{ Volume{35}; Delete; }{ Volume{40}; Delete; };

Physical Volume("al6061_radiator") = {frags(0)};
Physical Volume("cu_spreader") = {frags(1)};

surfs() = Surface "*";
Physical Surface("boundary_faces") = {surfs()};

Mesh.CharacteristicLengthMin = 0.0018;
Mesh.CharacteristicLengthMax = 0.0062;
Mesh.CharacteristicLengthFromCurvature = 12;
Mesh.ElementOrder = 2;
Mesh.SecondOrderIncomplete = 1;
