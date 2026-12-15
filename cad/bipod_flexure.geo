SetFactory("OpenCASCADE");

// Spacecraft Star Tracker / Optical Payload Bipod Flexure Mount (Ti-6Al-4V, meters)
// 3 bipods (6 angled flexure blades) spaced 120 deg around Z
// Top optical ring: z in [0.055, 0.067], r_in = 0.042, r_out = 0.056

Cylinder(1) = {0.0, 0.0, 0.055, 0.0, 0.0, 0.012, 0.056, 2*Pi};
Cylinder(2) = {0.0, 0.0, 0.053, 0.0, 0.0, 0.016, 0.042, 2*Pi};
BooleanDifference(3) = { Volume{1}; Delete; }{ Volume{2}; Delete; };

t_b = 0.0035;
w_b = 0.010;
L_b = 0.056;
r_bot = 0.060;
r_top = 0.049;
y_bot_abs = 0.022;
y_top_abs = 0.004;

theta_y = -Atan2(r_bot - r_top, 0.050);

vid = 10;
For k In {0:2}
    phi = k * 2.0 * Pi / 3.0;

    // Top apex overlap block fusing into optical ring
    Box(vid) = {0.043, -0.007, 0.052, 0.012, 0.014, 0.008};
    Rotate {{0.0, 0.0, 1.0}, {0.0, 0.0, 0.0}, phi} { Volume{vid}; }
    vid += 1;

    For idx In {0:1}
        sgn = -1.0 + 2.0 * idx;
        theta_x = Atan2((y_bot_abs - y_top_abs) * sgn, 0.050);

        // Bottom bus mounting pad
        Box(vid) = {r_bot - 0.008, y_bot_abs * sgn - 0.008, 0.0, 0.016, 0.016, 0.009};
        Rotate {{0.0, 0.0, 1.0}, {0.0, 0.0, 0.0}, phi} { Volume{vid}; }
        vid += 1;

        // Angled flexure blade
        Box(vid) = {-t_b / 2.0, -w_b / 2.0, -L_b / 2.0, t_b, w_b, L_b};
        Rotate {{1.0, 0.0, 0.0}, {0.0, 0.0, 0.0}, theta_x} { Volume{vid}; }
        Rotate {{0.0, 1.0, 0.0}, {0.0, 0.0, 0.0}, theta_y} { Volume{vid}; }
        Translate {(r_bot + r_top) / 2.0, (y_bot_abs + y_top_abs) * 0.5 * sgn, 0.031} { Volume{vid}; }
        Rotate {{0.0, 0.0, 1.0}, {0.0, 0.0, 0.0}, phi} { Volume{vid}; }
        vid += 1;
    EndFor
EndFor

BooleanUnion(100) = { Volume{3}; Delete; }{ Volume{10:(vid-1)}; Delete; };

vols() = Volume "*";
Physical Volume("ti6al4v") = {vols()};

surfs() = Surface "*";
Physical Surface("boundary_faces") = {surfs()};

Mesh.CharacteristicLengthMin = 0.0022;
Mesh.CharacteristicLengthMax = 0.0048;
Mesh.ElementOrder = 2;
Mesh.SecondOrderIncomplete = 1;
