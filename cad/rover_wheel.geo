SetFactory("OpenCASCADE");

// Mars Rover Compliant Titanium Flex-Spoke Wheel (Ti-6Al-4V, meters)
// Outer rim: r_in = 0.153, r_out = 0.160, width W = 0.070 m
// Central hub: r_in = 0.022, r_out = 0.046
// 12 traction grousers + 6 curved C-spring titanium spokes

W = 0.070;

// Outer rim drum
Cylinder(1) = {0.0, 0.0, 0.0, 0.0, 0.0, W, 0.160, 2*Pi};
Cylinder(2) = {0.0, 0.0, -0.002, 0.0, 0.0, W + 0.004, 0.153, 2*Pi};
BooleanDifference(3) = { Volume{1}; Delete; }{ Volume{2}; Delete; };

// Central drive hub
Cylinder(4) = {0.0, 0.0, 0.0, 0.0, 0.0, W, 0.046, 2*Pi};
Cylinder(5) = {0.0, 0.0, -0.002, 0.0, 0.0, W + 0.004, 0.022, 2*Pi};
BooleanDifference(6) = { Volume{4}; Delete; }{ Volume{5}; Delete; };

vid = 10;
// 12 traction grousers
For k In {0:11}
    theta = k * 30.0 * Pi / 180.0;
    Box(vid) = {0.157, -0.003, 0.0, 0.009, 0.006, W};
    Rotate {{0.0, 0.0, 1.0}, {0.0, 0.0, 0.0}, theta} { Volume{vid}; }
    vid += 1;
EndFor

// 6 curved C-spring spokes (cleanly embedded into hub and rim)
For k In {0:5}
    theta = k * 60.0 * Pi / 180.0;
    Cylinder(vid) = {0.0995, 0.0, 0.0, 0.0, 0.0, W, 0.063, Pi};
    Cylinder(vid + 1) = {0.0995, 0.0, -0.002, 0.0, 0.0, W + 0.004, 0.056, Pi};
    BooleanDifference(vid + 2) = { Volume{vid}; Delete; }{ Volume{vid + 1}; Delete; };
    Rotate {{0.0, 0.0, 1.0}, {0.0, 0.0, 0.0}, theta} { Volume{vid + 2}; }
    vid += 3;
EndFor

BooleanUnion(100) = { Volume{3}; Delete; }{ Volume{6, 10:21, 24, 27, 30, 33, 36, 39}; Delete; };

vols() = Volume "*";
Physical Volume("ti6al4v") = {vols()};

surfs() = Surface "*";
Physical Surface("boundary_faces") = {surfs()};

Mesh.CharacteristicLengthMin = 0.0040;
Mesh.CharacteristicLengthMax = 0.0130;
Mesh.HighOrderOptimize = 2;
Mesh.ElementOrder = 2;
Mesh.SecondOrderIncomplete = 1;
