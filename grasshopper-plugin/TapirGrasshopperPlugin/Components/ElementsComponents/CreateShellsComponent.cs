using Grasshopper.Kernel;
using Newtonsoft.Json;
using Newtonsoft.Json.Linq;
using Rhino.Geometry;
using System;
using System.Collections.Generic;
using TapirGrasshopperPlugin.Data;
using TapirGrasshopperPlugin.Utilities;

namespace TapirGrasshopperPlugin.Components.ElementsComponents
{
    public class ShellCoordinate
    {
        [JsonProperty ("x")]
        public double X;

        [JsonProperty ("y")]
        public double Y;

        [JsonProperty ("z")]
        public double Z;
    }

    public class ShellExtrusionVector
    {
        [JsonProperty ("x")]
        public double X;

        [JsonProperty ("y")]
        public double Y;

        [JsonProperty ("z")]
        public double Z;
    }

    public class ShellData
    {
        [JsonProperty ("shellType")]
        public string ShellType;

        [JsonProperty ("thickness")]
        public double Thickness;

        [JsonProperty ("level")]
        public double Level;

        [JsonProperty ("profileCoordinates")]
        public List<ShellCoordinate> ProfileCoordinates;

        [JsonProperty ("extrusionVector")]
        public ShellExtrusionVector ExtrusionVector;

        [JsonProperty ("contourCoordinates")]
        public List<ShellCoordinate> ContourCoordinates;
    }

    public class CreateShellsParameters
    {
        [JsonProperty ("shellsData")]
        public List<ShellData> ShellsData;
    }

    public class CreateShellsComponent : ArchicadExecutorComponent
    {
        public CreateShellsComponent ()
          : base (
                "Create Shells",
                "CreateShells",
                "Create shell elements (hojalateria/complex roof surfaces) in Archicad",
                "Elements"
            )
        {
        }

        protected override void RegisterInputParams (GH_InputParamManager pManager)
        {
            pManager.AddCurveParameter ("Profiles", "Profiles", "Profile curves for extrusion.", GH_ParamAccess.list);
            pManager.AddVectorParameter ("ExtrusionVector", "Extrusion", "Extrusion direction and length.", GH_ParamAccess.list, new Vector3d (5, 0, 0));
            pManager.AddNumberParameter ("Thickness", "Thickness", "Shell thickness (meters).", GH_ParamAccess.list, 0.02);
            pManager.AddNumberParameter ("Level", "Level", "Reference level (meters).", GH_ParamAccess.list, 0.0);
            pManager.AddTextParameter ("ShellType", "Type", "Type: 'Extruded', 'Revolved', or 'Ruled'.", GH_ParamAccess.list, "Extruded");
            pManager.AddCurveParameter ("Contours", "Contours", "Optional contour curves for clipping (closed curves).", GH_ParamAccess.list);

            pManager[1].Optional = true;
            pManager[2].Optional = true;
            pManager[3].Optional = true;
            pManager[4].Optional = true;
            pManager[5].Optional = true;
        }

        protected override void RegisterOutputParams (GH_OutputParamManager pManager)
        {
            pManager.AddTextParameter ("ShellGuids", "ShellGuids", "GUIDs of the created shells.", GH_ParamAccess.list);
        }

        protected override void Solve (IGH_DataAccess DA)
        {
            List<Curve> profiles = new List<Curve> ();
            List<Vector3d> extrusionVectors = new List<Vector3d> ();
            List<double> thicknesses = new List<double> ();
            List<double> levels = new List<double> ();
            List<string> shellTypes = new List<string> ();
            List<Curve> contours = new List<Curve> ();

            if (!DA.GetDataList (0, profiles)) {
                AddRuntimeMessage (GH_RuntimeMessageLevel.Error, "Failed to get profiles.");
                return;
            }

            DA.GetDataList (1, extrusionVectors);
            DA.GetDataList (2, thicknesses);
            DA.GetDataList (3, levels);
            DA.GetDataList (4, shellTypes);
            DA.GetDataList (5, contours);

            List<ShellData> shellsData = new List<ShellData> ();
            for (int i = 0; i < profiles.Count; i++) {
                Curve profile = profiles[i];

                Polyline polyline;
                if (!profile.TryGetPolyline (out polyline)) {
                    profile.ToPolyline (0.01, 0.1, 0.1, 1000).TryGetPolyline (out polyline);
                }

                if (polyline == null || polyline.Count < 2) {
                    AddRuntimeMessage (GH_RuntimeMessageLevel.Warning, $"Could not convert profile {i} to polyline.");
                    continue;
                }

                List<ShellCoordinate> profileCoords = new List<ShellCoordinate> ();
                foreach (Point3d pt in polyline) {
                    profileCoords.Add (new ShellCoordinate { X = pt.X, Y = pt.Y, Z = pt.Z });
                }

                Vector3d extVec = i < extrusionVectors.Count ? extrusionVectors[i] :
                    (extrusionVectors.Count > 0 ? extrusionVectors[extrusionVectors.Count - 1] : new Vector3d (5, 0, 0));

                ShellData shell = new ShellData {
                    ShellType = i < shellTypes.Count ? shellTypes[i] : (shellTypes.Count > 0 ? shellTypes[shellTypes.Count - 1] : "Extruded"),
                    Thickness = i < thicknesses.Count ? thicknesses[i] : (thicknesses.Count > 0 ? thicknesses[thicknesses.Count - 1] : 0.02),
                    Level = i < levels.Count ? levels[i] : (levels.Count > 0 ? levels[levels.Count - 1] : 0.0),
                    ProfileCoordinates = profileCoords,
                    ExtrusionVector = new ShellExtrusionVector { X = extVec.X, Y = extVec.Y, Z = extVec.Z }
                };

                // Add contour if available
                if (i < contours.Count && contours[i] != null && contours[i].IsClosed) {
                    Polyline contourPolyline;
                    if (contours[i].TryGetPolyline (out contourPolyline) ||
                        contours[i].ToPolyline (0.01, 0.1, 0.1, 1000).TryGetPolyline (out contourPolyline)) {
                        if (contourPolyline != null && contourPolyline.Count >= 3) {
                            List<ShellCoordinate> contourCoords = new List<ShellCoordinate> ();
                            for (int j = 0; j < contourPolyline.Count - 1; j++) {
                                contourCoords.Add (new ShellCoordinate {
                                    X = contourPolyline[j].X,
                                    Y = contourPolyline[j].Y,
                                    Z = contourPolyline[j].Z
                                });
                            }
                            shell.ContourCoordinates = contourCoords;
                        }
                    }
                }

                shellsData.Add (shell);
            }

            if (shellsData.Count == 0) {
                AddRuntimeMessage (GH_RuntimeMessageLevel.Error, "No valid shell profiles.");
                return;
            }

            JObject parametersObj = JObject.FromObject (new CreateShellsParameters { ShellsData = shellsData });
            CommandResponse response = SendArchicadAddOnCommand ("TapirCommand", "CreateShells", parametersObj);

            if (!response.Succeeded) {
                AddRuntimeMessage (GH_RuntimeMessageLevel.Error, response.GetErrorMessage ());
                return;
            }

            List<string> createdGuids = new List<string> ();
            JArray shellsArray = response.Result["shells"] as JArray;
            if (shellsArray != null) {
                foreach (JObject shell in shellsArray) {
                    createdGuids.Add (shell["guid"]?.ToString () ?? "");
                }
            }

            DA.SetDataList (0, createdGuids);
        }

        public override Guid ComponentGuid => new Guid ("e5f6a7b8-c9d0-1234-ef01-567890123456");
    }
}
