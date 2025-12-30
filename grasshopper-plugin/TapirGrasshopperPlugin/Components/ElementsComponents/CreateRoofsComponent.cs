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
    public class RoofCoordinate
    {
        [JsonProperty ("x")]
        public double X;

        [JsonProperty ("y")]
        public double Y;
    }

    public class RoofBaseLine
    {
        [JsonProperty ("begC")]
        public RoofCoordinate BegC;

        [JsonProperty ("endC")]
        public RoofCoordinate EndC;
    }

    public class RoofData
    {
        [JsonProperty ("roofType")]
        public string RoofType;

        [JsonProperty ("level")]
        public double Level;

        [JsonProperty ("thickness")]
        public double Thickness;

        [JsonProperty ("slope")]
        public double Slope;

        [JsonProperty ("baseLine")]
        public RoofBaseLine BaseLine;

        [JsonProperty ("polygonCoordinates")]
        public List<RoofCoordinate> PolygonCoordinates;
    }

    public class CreateRoofsParameters
    {
        [JsonProperty ("roofsData")]
        public List<RoofData> RoofsData;
    }

    public class CreateRoofsComponent : ArchicadExecutorComponent
    {
        public CreateRoofsComponent ()
          : base (
                "Create Roofs",
                "CreateRoofs",
                "Create roof elements in Archicad",
                "Elements"
            )
        {
        }

        protected override void RegisterInputParams (GH_InputParamManager pManager)
        {
            pManager.AddCurveParameter ("Outlines", "Outlines", "Closed curves defining roof outlines.", GH_ParamAccess.list);
            pManager.AddNumberParameter ("Level", "Level", "Reference level of the roof (meters).", GH_ParamAccess.list, 3.0);
            pManager.AddNumberParameter ("Slope", "Slope", "Slope angle in degrees.", GH_ParamAccess.list, 30.0);
            pManager.AddNumberParameter ("Thickness", "Thickness", "Roof thickness (meters).", GH_ParamAccess.list, 0.3);
            pManager.AddTextParameter ("RoofType", "Type", "Type: 'Single' or 'Multi'.", GH_ParamAccess.list, "Single");
            pManager.AddLineParameter ("BaseLine", "BaseLine", "Optional baseline for single-plane roofs.", GH_ParamAccess.list);

            pManager[1].Optional = true;
            pManager[2].Optional = true;
            pManager[3].Optional = true;
            pManager[4].Optional = true;
            pManager[5].Optional = true;
        }

        protected override void RegisterOutputParams (GH_OutputParamManager pManager)
        {
            pManager.AddTextParameter ("RoofGuids", "RoofGuids", "GUIDs of the created roofs.", GH_ParamAccess.list);
        }

        protected override void Solve (IGH_DataAccess DA)
        {
            List<Curve> outlines = new List<Curve> ();
            List<double> levels = new List<double> ();
            List<double> slopes = new List<double> ();
            List<double> thicknesses = new List<double> ();
            List<string> roofTypes = new List<string> ();
            List<Line> baseLines = new List<Line> ();

            if (!DA.GetDataList (0, outlines)) {
                AddRuntimeMessage (GH_RuntimeMessageLevel.Error, "Failed to get outlines.");
                return;
            }

            DA.GetDataList (1, levels);
            DA.GetDataList (2, slopes);
            DA.GetDataList (3, thicknesses);
            DA.GetDataList (4, roofTypes);
            DA.GetDataList (5, baseLines);

            List<RoofData> roofsData = new List<RoofData> ();
            for (int i = 0; i < outlines.Count; i++) {
                Curve outline = outlines[i];
                if (!outline.IsClosed) {
                    AddRuntimeMessage (GH_RuntimeMessageLevel.Warning, $"Outline {i} is not closed, skipping.");
                    continue;
                }

                Polyline polyline;
                if (!outline.TryGetPolyline (out polyline)) {
                    outline.ToPolyline (0.01, 0.1, 0.1, 1000).TryGetPolyline (out polyline);
                }

                if (polyline == null || polyline.Count < 3) {
                    AddRuntimeMessage (GH_RuntimeMessageLevel.Warning, $"Could not convert outline {i} to polyline.");
                    continue;
                }

                List<RoofCoordinate> coords = new List<RoofCoordinate> ();
                for (int j = 0; j < polyline.Count - 1; j++) {
                    coords.Add (new RoofCoordinate { X = polyline[j].X, Y = polyline[j].Y });
                }

                RoofData roof = new RoofData {
                    RoofType = i < roofTypes.Count ? roofTypes[i] : (roofTypes.Count > 0 ? roofTypes[roofTypes.Count - 1] : "Single"),
                    Level = i < levels.Count ? levels[i] : (levels.Count > 0 ? levels[levels.Count - 1] : 3.0),
                    Slope = i < slopes.Count ? slopes[i] : (slopes.Count > 0 ? slopes[slopes.Count - 1] : 30.0),
                    Thickness = i < thicknesses.Count ? thicknesses[i] : (thicknesses.Count > 0 ? thicknesses[thicknesses.Count - 1] : 0.3),
                    PolygonCoordinates = coords
                };

                if (i < baseLines.Count) {
                    Line bl = baseLines[i];
                    roof.BaseLine = new RoofBaseLine {
                        BegC = new RoofCoordinate { X = bl.From.X, Y = bl.From.Y },
                        EndC = new RoofCoordinate { X = bl.To.X, Y = bl.To.Y }
                    };
                }

                roofsData.Add (roof);
            }

            if (roofsData.Count == 0) {
                AddRuntimeMessage (GH_RuntimeMessageLevel.Error, "No valid roof outlines.");
                return;
            }

            JObject parametersObj = JObject.FromObject (new CreateRoofsParameters { RoofsData = roofsData });
            CommandResponse response = SendArchicadAddOnCommand ("TapirCommand", "CreateRoofs", parametersObj);

            if (!response.Succeeded) {
                AddRuntimeMessage (GH_RuntimeMessageLevel.Error, response.GetErrorMessage ());
                return;
            }

            List<string> createdGuids = new List<string> ();
            JArray roofsArray = response.Result["roofs"] as JArray;
            if (roofsArray != null) {
                foreach (JObject roof in roofsArray) {
                    createdGuids.Add (roof["guid"]?.ToString () ?? "");
                }
            }

            DA.SetDataList (0, createdGuids);
        }

        public override Guid ComponentGuid => new Guid ("c3d4e5f6-a7b8-9012-cdef-345678901234");
    }
}
