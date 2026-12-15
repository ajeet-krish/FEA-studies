SetFactory("OpenCASCADE");
Geometry.OCCTargetUnit = "M";
Merge "suspension_upright.step";

vols() = Volume "*";
Physical Volume("al7075") = {vols()};

surfs() = Surface "*";
Physical Surface("boundary_faces") = {surfs()};

Mesh.CharacteristicLengthMin = 0.0025;
Mesh.CharacteristicLengthMax = 0.0075;
Mesh.CharacteristicLengthFromCurvature = 8;
Mesh.HighOrderOptimize = 2;
Mesh.ElementOrder = 2;
Mesh.SecondOrderIncomplete = 1;
