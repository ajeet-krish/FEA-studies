SetFactory("OpenCASCADE");
Geometry.OCCTargetUnit = "M";
Merge "bipod_flexure.step";

vols() = Volume "*";
Physical Volume("ti6al4v") = {vols()};

surfs() = Surface "*";
Physical Surface("boundary_faces") = {surfs()};

Mesh.CharacteristicLengthMin = 0.0018;
Mesh.CharacteristicLengthMax = 0.0075;
Mesh.CharacteristicLengthFromCurvature = 10;
Mesh.HighOrderOptimize = 2;
Mesh.ElementOrder = 2;
Mesh.SecondOrderIncomplete = 1;
