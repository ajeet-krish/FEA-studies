SetFactory("OpenCASCADE");
Geometry.OCCTargetUnit = "M";
Merge "actuator_housing.step";

vols() = Volume "*";
Physical Volume("al_7075_t6") = {vols()};

surfs() = Surface "*";
Physical Surface("boundary_faces") = {surfs()};

Mesh.CharacteristicLengthMin = 0.0022;
Mesh.CharacteristicLengthMax = 0.0065;
Mesh.CharacteristicLengthFromCurvature = 10;
Mesh.HighOrderOptimize = 2;
Mesh.ElementOrder = 2;
Mesh.SecondOrderIncomplete = 1;
