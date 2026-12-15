SetFactory("OpenCASCADE");

// Quarter-symmetry Bimetallic Regen-Cooled Rocket Chamber Sector (units: meters)
// Inner liner: CuCrZr (r_i = 0.050 m to r_mid = 0.056 m)
// Closeout jacket: Inconel 718 (r_mid = 0.056 m to r_o = 0.062 m)
// 6 internal coolant channels at 7.5, 22.5, 37.5, 52.5, 67.5, 82.5 deg

L = 0.020;
r_i = 0.050;
r_mid = 0.056;
r_o = 0.062;
r_c_in = 0.052;
r_c_out = 0.0562;
w_c = 0.005;

// CuCrZr liner blank
Cylinder(1) = {0.0, 0.0, 0.0, 0.0, 0.0, L, r_mid, Pi/2};
Cylinder(2) = {0.0, 0.0, -0.002, 0.0, 0.0, L + 0.004, r_i, Pi/2};
BooleanDifference(3) = { Volume{1}; Delete; }{ Volume{2}; Delete; };

// 6 milled coolant channels
For k In {0:5}
    theta = (7.5 + 15.0 * k) * Pi / 180.0;
    Box(10 + k) = {r_c_in, -w_c / 2.0, -0.002, r_c_out - r_c_in, w_c, L + 0.004};
    Rotate {{0.0, 0.0, 1.0}, {0.0, 0.0, 0.0}, theta} { Volume{10 + k}; }
EndFor
BooleanDifference(20) = { Volume{3}; Delete; }{ Volume{10:15}; Delete; };

// Inconel 718 closeout jacket
Cylinder(30) = {0.0, 0.0, 0.0, 0.0, 0.0, L, r_o, Pi/2};
Cylinder(31) = {0.0, 0.0, -0.002, 0.0, 0.0, L + 0.004, r_mid, Pi/2};
BooleanDifference(32) = { Volume{30}; Delete; }{ Volume{31}; Delete; };

// Conformal bimetallic interface
frags() = BooleanFragments{ Volume{20}; Delete; }{ Volume{32}; Delete; };

Physical Volume("liner_cucrzr") = {frags(0)};
Physical Volume("jacket_inconel") = {frags(1)};

all_surfs() = Surface "*";
Physical Surface("boundary_faces") = {all_surfs()};

Mesh.CharacteristicLengthMin = 0.0018;
Mesh.CharacteristicLengthMax = 0.0032;
Mesh.ElementOrder = 2;
Mesh.SecondOrderIncomplete = 1;
