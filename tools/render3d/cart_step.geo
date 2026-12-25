SetFactory("OpenCASCADE");
v() = ShapeFromFile("c.step");
Recursive Delete { Volume{1,2,3,4,6}; }
Mesh.MeshSizeFromCurvature = 24; Mesh.MeshSizeMax = 6; Mesh.MeshSizeMin = 0.1; Mesh.Algorithm = 6;
