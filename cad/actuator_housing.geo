SetFactory("OpenCASCADE");

// Humanoid / Quadruped Actuator Output Carrier & Flex-Housing (7075-T6, meters)
// Main barrel: r_out = 0.052 m, z in [0, 0.036]
// Rear mounting flange: r_flange = 0.060 m, z in [0.030, 0.036]
// 12 radial cooling fins, front bearing boss, 6 lightening holes, 6 bolt holes

Cylinder(1) = {0.0, 0.0, 0.0, 0.0, 0.0, 0.036, 0.052, 2*Pi};
Cylinder(2) = {0.0, 0.0, 0.030, 0.0, 0.0, 0.006, 0.060, 2*Pi};
Cylinder(3) = {0.0, 0.0, 0.0, 0.0, 0.0, 0.012, 0.034, 2*Pi};

vid = 10;
For k In {0:11}
    theta = k * Pi / 6.0;
    Box(vid) = {0.049, -0.0015, 0.004, 0.007, 0.003, 0.025};
    Rotate {{0.0, 0.0, 1.0}, {0.0, 0.0, 0.0}, theta} { Volume{vid}; }
    vid += 1;
EndFor

BooleanUnion(50) = { Volume{1}; Delete; }{ Volume{2, 3, 10:(vid-1)}; Delete; };

// Subtracted cavities and bores
Cylinder(60) = {0.0, 0.0, 0.008, 0.0, 0.0, 0.032, 0.044, 2*Pi};   // stator bore
Cylinder(61) = {0.0, 0.0, -0.002, 0.0, 0.0, 0.018, 0.026, 2*Pi};  // bearing bore

hid = 70;
// 6 front bulkhead lightening holes
For k In {0:5}
    theta = (30.0 + 60.0 * k) * Pi / 180.0;
    Cylinder(hid) = {0.039 * Cos(theta), 0.039 * Sin(theta), -0.002, 0.0, 0.0, 0.014, 0.0040, 2*Pi};
    hid += 1;
EndFor
// 6 rear flange mounting bolt holes
For k In {0:5}
    theta = (60.0 * k) * Pi / 180.0;
    Cylinder(hid) = {0.056 * Cos(theta), 0.056 * Sin(theta), 0.028, 0.0, 0.0, 0.010, 0.0030, 2*Pi};
    hid += 1;
EndFor

BooleanDifference(100) = { Volume{50}; Delete; }{ Volume{60, 61, 70:(hid-1)}; Delete; };

vols() = Volume "*";
Physical Volume("al7075") = {vols()};

surfs() = Surface "*";
Physical Surface("boundary_faces") = {surfs()};

Mesh.CharacteristicLengthMin = 0.0018;
Mesh.CharacteristicLengthMax = 0.0042;
Mesh.CharacteristicLengthFromCurvature = 10;
Mesh.ElementOrder = 2;
Mesh.SecondOrderIncomplete = 1;
