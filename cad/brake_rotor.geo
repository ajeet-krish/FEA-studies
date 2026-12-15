SetFactory("OpenCASCADE");

// Formula 1 / Supercar Vented & Cross-Drilled Brake Rotor (Cast Iron, meters)
// Outer radius: 175 mm, thickness: 28 mm (8 mm cheeks + 12 mm internal vane gap)
// 18 radial cooling vanes, 18 cross-drilled holes, recessed 5-lug mounting hat

// Front & rear cheek plates (r in [0.100, 0.175])
Cylinder(1) = {0.0, 0.0, 0.000, 0.0, 0.0, 0.008, 0.175, 2*Pi};
Cylinder(2) = {0.0, 0.0, -0.002, 0.0, 0.0, 0.012, 0.100, 2*Pi};
BooleanDifference(3) = { Volume{1}; Delete; }{ Volume{2}; Delete; };

Cylinder(4) = {0.0, 0.0, 0.020, 0.0, 0.0, 0.008, 0.175, 2*Pi};
Cylinder(5) = {0.0, 0.0, 0.018, 0.0, 0.0, 0.012, 0.100, 2*Pi};
BooleanDifference(6) = { Volume{4}; Delete; }{ Volume{5}; Delete; };

// 12 radial cooling vanes (cleanly inset 3 mm from outer rim)
vid = 10;
For k In {0:11}
    theta = k * 30.0 * Pi / 180.0;
    Box(vid) = {0.102, -0.0035, 0.006, 0.070, 0.007, 0.016};
    Rotate {{0.0, 0.0, 1.0}, {0.0, 0.0, 0.0}, theta} { Volume{vid}; }
    vid += 1;
EndFor

// Recessed central mounting hat skirt & hub flange (ends mid-cheek at z=0.004)
Cylinder(30) = {0.0, 0.0, -0.018, 0.0, 0.0, 0.022, 0.108, 2*Pi};
Cylinder(31) = {0.0, 0.0, -0.020, 0.0, 0.0, 0.026, 0.100, 2*Pi};
BooleanDifference(32) = { Volume{30}; Delete; }{ Volume{31}; Delete; };

Cylinder(33) = {0.0, 0.0, -0.018, 0.0, 0.0, 0.008, 0.102, 2*Pi};
Cylinder(34) = {0.0, 0.0, -0.020, 0.0, 0.0, 0.012, 0.036, 2*Pi};
BooleanDifference(35) = { Volume{33}; Delete; }{ Volume{34}; Delete; };

BooleanUnion(50) = { Volume{3}; Delete; }{ Volume{6, 10:(vid-1), 32, 35}; Delete; };

// 5 wheel lug bolt holes + 18 cross-drilled cooling holes
hid = 60;
For k In {0:4}
    theta = k * 72.0 * Pi / 180.0;
    Cylinder(hid) = {0.064 * Cos(theta), 0.064 * Sin(theta), -0.022, 0.0, 0.0, 0.016, 0.007, 2*Pi};
    hid += 1;
EndFor

For k In {0:11}
    theta = (15.0 + 30.0 * k) * Pi / 180.0;
    r_hole = 0.128 + 0.028 * (k % 2);
    Cylinder(hid) = {r_hole * Cos(theta), r_hole * Sin(theta), -0.002, 0.0, 0.0, 0.032, 0.0060, 2*Pi};
    hid += 1;
EndFor

BooleanDifference(100) = { Volume{50}; Delete; }{ Volume{60:(hid-1)}; Delete; };

vols() = Volume "*";
Physical Volume("cast_iron") = {vols()};

surfs() = Surface "*";
Physical Surface("boundary_faces") = {surfs()};

Mesh.CharacteristicLengthMin = 0.0050;
Mesh.CharacteristicLengthMax = 0.0150;
Mesh.HighOrderOptimize = 2;
Mesh.ElementOrder = 2;
Mesh.SecondOrderIncomplete = 1;
