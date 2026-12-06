// ============================================================================
// Welded-plate specimen - parametric fillet-welded T-joint
// HSA-UQ - Hot-Spot Analysis with Uncertainty Quantification
//
// Geometry based on HSA-UQ research thesis specifications:
//
//   Plate thickness:   10 mm  (thesis-documented)
//   Plate width:       100 mm (demonstration default)
//   Plate height:      200 mm (demonstration default)
//   Weld leg length:    8 mm  (thesis-documented)
//   Weld representation: with / without fillet (configurable)
//
// Configuration A: withWeld = 1  -> plates + fillet weld volume
// Configuration B: withWeld = 0  -> plates only (no weld volume)
//
// ============================================================================

SetFactory("OpenCASCADE");

// ===== THESIS-DOCUMENTED PARAMETERS =====
plateThickness = 10.0;    // mm - thesis documented plate thickness
plateWidth = 100.0;       // mm - plate width (demonstration default)
plateHeight = 200.0;      // mm - plate height (demonstration default)
weldLeg = 8.0;            // mm - thesis documented weld leg length

// Configuration toggle: 1 = with fillet weld, 0 = plates only
withWeld = 1;

// ===== DERIVED PARAMETERS =====
weldHyp = sqrt(2.0) * weldLeg;

// ============================================================================
// PLATE 1: VERTICAL BASE PLATE (WEB)
// Box: X=plateWidth, Y=plateHeight, Z=plateThickness
// Centered at X=0, extends Y=0 to Y=plateHeight, Z=-t/2 to Z=t/2
// ============================================================================
web = newp;
Box(web) = {-plateWidth/2, 0, -plateThickness/2,
            plateWidth, plateHeight, plateThickness};

// ============================================================================
// PLATE 2: HORIZONTAL JOINED PLATE (FLANGE)
// Sits on top of the web plate, forming a T-joint
// Box: X=plateWidth, Y=plateWidth, Z=plateThickness
// Positioned at Y=plateHeight (on top of web), Z=t/2 to 3t/2
// ============================================================================
flange = newp;
Box(flange) = {-plateWidth/2, plateHeight, plateThickness/2,
               plateWidth, plateWidth, plateThickness};

// ============================================================================
// FILLET WELD VOLUME (Configuration A only)
// Triangular prism extruded along X (weld runs along plate width)
// Cross-section in YZ plane: right triangle with legs = weldLeg
//   Toe:    (plateHeight, plateThickness/2)      - web-flange intersection
//   Root 1: (plateHeight+weldLeg, plateThickness/2) - along flange bottom
//   Root 2: (plateHeight, plateThickness/2+weldLeg) - along web side face
// ============================================================================
if (withWeld == 1) {
    // Weld cross-section triangle points (in YZ plane at X=0)
    weldToe = newp;
    Point(weldToe) = {0, plateHeight, plateThickness/2};

    weldRootFlange = newp;
    Point(weldRootFlange) = {0, plateHeight + weldLeg, plateThickness/2};

    weldRootWeb = newp;
    Point(weldRootWeb) = {0, plateHeight, plateThickness/2 + weldLeg};

    // Weld cross-section lines
    weldLine1 = newp;
    Line(weldLine1) = {weldToe, weldRootFlange};

    weldLine2 = newp;
    Line(weldLine2) = {weldRootFlange, weldRootWeb};

    weldLine3 = newp;
    Line(weldLine3) = {weldRootWeb, weldToe};

    // Weld cross-section surface
    weldLoop = newp;
    Curve Loop(weldLoop) = {weldLine1, weldLine2, weldLine3};

    weldProfile = newp;
    Plane Surface(weldProfile) = {weldLoop};

    // Extrude weld profile along X from -plateWidth/2 to plateWidth/2
    weld = newp;
    Extrude {{0, 0, 0}, {plateWidth, 0, 0}, 1} {
        Surface { weldProfile; }
    }
}

// ============================================================================
// PHYSICAL GROUPS
// Named groups usable downstream for meshing and solver-deck generation
// ============================================================================

// Base plate (web) volume
Physical Volume("base_plate") = {web};

// Joined plate (flange) volume
Physical Volume("joined_plate") = {flange};

// Weld volume (only when withWeld == 1)
if (withWeld == 1) {
    Physical Volume("weld_volume") = {weld};
}

// Plate top surface (loaded boundary)
Physical Surface("loaded_surface") = {flange};

// Plate bottom surface (fixed boundary)  
Physical Surface("fixed_surface") = {web};

// Weld toe line (for hot-spot sampling reference)
if (withWeld == 1) {
    Physical Line("weld_toe") = {weldLine1};
}

// ============================================================================
// MESH SETTINGS
// ============================================================================

// Mesh characteristic lengths for the three documented density levels:
//   Coarse:  2 mm
//   Medium:  1 mm  
//   Refined: 0.5 mm
//
// Set via command line: gmsh welded_plate.geo -clscale 1.0
//   where clscale = 1.0 -> 1mm, 2.0 -> 2mm (coarse), 0.5 -> 0.5mm (refined)

Mesh.CharacteristicLengthFactor = 1.0;

// ============================================================================
// OUTPUT
// ============================================================================

// Generate 3D mesh
Mesh 3;

// Export CalculiX .inp input deck for mesh viewing in HSA-UQ
// This contains the mesh geometry and connectivity for visualization
if (withWeld == 1) {
    Export {"welded_plate_with_fillet.inp", "inp"};
} else {
    Export {"welded_plate_without_fillet.inp", "inp"};
}

// Export STEP for CAD inspection (when withWeld == 1)
if (withWeld == 1) {
    Export {"welded_plate_with_fillet.step"};
} else {
    Export {"welded_plate_without_fillet.step"};
}