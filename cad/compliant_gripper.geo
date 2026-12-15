SetFactory("OpenCASCADE");

// Monolithic Compliant Robotic Gripper (Ti-6Al-4V living-hinge flexure, meters)
// Extrusion thickness t = 0.018 m (z in [0, 0.018])

t_z = 0.018;

// Fixed rear mounting base & central actuator pull-tab
Box(1) = {0.000, -0.044, 0.0, 0.018, 0.088, t_z};
Box(2) = {0.028, -0.012, 0.0, 0.026, 0.024, t_z};

vid = 10;
For idx In {0:1}
    sgn = -1.0 + 2.0 * idx;

    // Outer pivot flexure blade (thickness 2.8 mm)
    Box(vid) = {0.016, sgn * 0.036 - 0.0014, 0.0, 0.044, 0.0028, t_z};
    vid += 1;

    // Angled drive flexure strut connecting pull-tab (0.050, sgn*0.008) to jaw (0.070, sgn*0.026)
    Box(vid) = {-0.016, -0.0014, 0.0, 0.032, 0.0028, t_z};
    Rotate {{0.0, 0.0, 1.0}, {0.0, 0.0, 0.0}, sgn * Atan2(0.018, 0.020)} { Volume{vid}; }
    Translate {0.060, sgn * 0.017, 0.0} { Volume{vid}; }
    vid += 1;

    // Main jaw lever body
    y_min_j = (sgn > 0) ? 0.024 : -0.040;
    Box(vid) = {0.056, y_min_j, 0.0, 0.050, 0.016, t_z};
    vid += 1;

    // Angled finger arm connecting jaw (0.102, sgn*0.030) to pinch pad (0.128, sgn*0.015)
    Box(vid) = {-0.017, -0.005, 0.0, 0.034, 0.010, t_z};
    Rotate {{0.0, 0.0, 1.0}, {0.0, 0.0, 0.0}, -sgn * Atan2(0.015, 0.026)} { Volume{vid}; }
    Translate {0.115, sgn * 0.0225, 0.0} { Volume{vid}; }
    vid += 1;

    // Parallel pinch pad tip
    y_min_p = (sgn > 0) ? 0.010 : -0.020;
    Box(vid) = {0.124, y_min_p, 0.0, 0.022, 0.010, t_z};
    vid += 1;
EndFor

BooleanUnion(50) = { Volume{1}; Delete; }{ Volume{2, 10:(vid-1)}; Delete; };

// 2 rear mounting bolt holes + 1 central pull-pin hole
Cylinder(60) = {0.009,  0.030, -0.002, 0.0, 0.0, t_z + 0.004, 0.003, 2*Pi};
Cylinder(61) = {0.009, -0.030, -0.002, 0.0, 0.0, t_z + 0.004, 0.003, 2*Pi};
Cylinder(62) = {0.041,  0.000, -0.002, 0.0, 0.0, t_z + 0.004, 0.005, 2*Pi};

BooleanDifference(100) = { Volume{50}; Delete; }{ Volume{60, 61, 62}; Delete; };

vols() = Volume "*";
Physical Volume("ti6al4v") = {vols()};

surfs() = Surface "*";
Physical Surface("boundary_faces") = {surfs()};

Mesh.CharacteristicLengthMin = 0.0015;
Mesh.CharacteristicLengthMax = 0.0050;
Mesh.CharacteristicLengthFromCurvature = 12;
Mesh.HighOrderOptimize = 2;
Mesh.ElementOrder = 2;
Mesh.SecondOrderIncomplete = 1;
