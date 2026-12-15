SetFactory("OpenCASCADE");
Geometry.OCCTargetUnit = "M";
Merge "brake_rotor.step";

vols() = Volume "*";
Physical Volume("cast_iron") = {vols()};

surfs() = Surface "*";
Physical Surface("boundary_faces") = {surfs()};

Mesh.CharacteristicLengthMin = 0.0055;
Mesh.CharacteristicLengthMax = 0.0150;
Mesh.CharacteristicLengthFromCurvature = 6;
Mesh.HighOrderOptimize = 2;
Mesh.ElementOrder = 2;
Mesh.SecondOrderIncomplete = 1;
