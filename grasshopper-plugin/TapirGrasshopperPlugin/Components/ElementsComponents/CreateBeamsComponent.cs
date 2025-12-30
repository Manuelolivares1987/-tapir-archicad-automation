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
    public class BeamCoordinate
    {
        [JsonProperty ("x")]
        public double X;

        [JsonProperty ("y")]
        public double Y;

        [JsonProperty ("z")]
        public double Z;
    }

    public class BeamData
    {
        [JsonProperty ("begC")]
        public BeamCoordinate BegC;

        [JsonProperty ("endC")]
        public BeamCoordinate EndC;

        [JsonProperty ("height")]
        public double Height;

        [JsonProperty ("width")]
        public double Width;

        [JsonProperty ("level")]
        public double Level;

        [JsonProperty ("isSlanted")]
        public bool IsSlanted;

        [JsonProperty ("profileAngle")]
        public double ProfileAngle;

        [JsonProperty ("anchorPoint")]
        public int AnchorPoint;
    }

    public class CreateBeamsParameters
    {
        [JsonProperty ("beamsData")]
        public List<BeamData> BeamsData;
    }

    public class CreateBeamsComponent : ArchicadExecutorComponent
    {
        public CreateBeamsComponent ()
          : base (
                "Create Beams",
                "CreateBeams",
                "Create beam elements (vigas/cerchas) in Archicad",
                "Elements"
            )
        {
        }

        protected override void RegisterInputParams (GH_InputParamManager pManager)
        {
            pManager.AddLineParameter ("Lines", "Lines", "Lines defining beam centerlines.", GH_ParamAccess.list);
            pManager.AddNumberParameter ("Height", "Height", "Height/depth of beam cross-section (meters).", GH_ParamAccess.list, 0.3);
            pManager.AddNumberParameter ("Width", "Width", "Width of beam cross-section (meters).", GH_ParamAccess.list, 0.15);
            pManager.AddBooleanParameter ("Slanted", "Slanted", "Allow slanted beams following Z coordinates.", GH_ParamAccess.list, true);
            pManager.AddNumberParameter ("ProfileAngle", "ProfileAngle", "Rotation angle of beam profile (degrees).", GH_ParamAccess.list, 0.0);
            pManager.AddIntegerParameter ("AnchorPoint", "Anchor", "Anchor point (1-9): 1=top-left, 5=center, 9=bottom-right.", GH_ParamAccess.list, 5);

            pManager[1].Optional = true;
            pManager[2].Optional = true;
            pManager[3].Optional = true;
            pManager[4].Optional = true;
            pManager[5].Optional = true;
        }

        protected override void RegisterOutputParams (GH_OutputParamManager pManager)
        {
            pManager.AddTextParameter ("BeamGuids", "BeamGuids", "GUIDs of the created beams.", GH_ParamAccess.list);
        }

        protected override void Solve (IGH_DataAccess DA)
        {
            List<Line> lines = new List<Line> ();
            List<double> heights = new List<double> ();
            List<double> widths = new List<double> ();
            List<bool> slanted = new List<bool> ();
            List<double> profileAngles = new List<double> ();
            List<int> anchorPoints = new List<int> ();

            if (!DA.GetDataList (0, lines)) {
                AddRuntimeMessage (GH_RuntimeMessageLevel.Error, "Failed to get lines.");
                return;
            }

            DA.GetDataList (1, heights);
            DA.GetDataList (2, widths);
            DA.GetDataList (3, slanted);
            DA.GetDataList (4, profileAngles);
            DA.GetDataList (5, anchorPoints);

            List<BeamData> beamsData = new List<BeamData> ();
            for (int i = 0; i < lines.Count; i++) {
                Line line = lines[i];

                BeamData beam = new BeamData {
                    BegC = new BeamCoordinate { X = line.From.X, Y = line.From.Y, Z = line.From.Z },
                    EndC = new BeamCoordinate { X = line.To.X, Y = line.To.Y, Z = line.To.Z },
                    Height = i < heights.Count ? heights[i] : (heights.Count > 0 ? heights[heights.Count - 1] : 0.3),
                    Width = i < widths.Count ? widths[i] : (widths.Count > 0 ? widths[widths.Count - 1] : 0.15),
                    Level = 0,
                    IsSlanted = i < slanted.Count ? slanted[i] : (slanted.Count > 0 ? slanted[slanted.Count - 1] : true),
                    ProfileAngle = i < profileAngles.Count ? profileAngles[i] : (profileAngles.Count > 0 ? profileAngles[profileAngles.Count - 1] : 0.0),
                    AnchorPoint = i < anchorPoints.Count ? anchorPoints[i] : (anchorPoints.Count > 0 ? anchorPoints[anchorPoints.Count - 1] : 5)
                };
                beamsData.Add (beam);
            }

            JObject parametersObj = JObject.FromObject (new CreateBeamsParameters { BeamsData = beamsData });
            CommandResponse response = SendArchicadAddOnCommand ("TapirCommand", "CreateBeams", parametersObj);

            if (!response.Succeeded) {
                AddRuntimeMessage (GH_RuntimeMessageLevel.Error, response.GetErrorMessage ());
                return;
            }

            List<string> createdGuids = new List<string> ();
            JArray beamsArray = response.Result["beams"] as JArray;
            if (beamsArray != null) {
                foreach (JObject beam in beamsArray) {
                    createdGuids.Add (beam["guid"]?.ToString () ?? "");
                }
            }

            DA.SetDataList (0, createdGuids);
        }

        public override Guid ComponentGuid => new Guid ("d4e5f6a7-b8c9-0123-def0-456789012345");
    }
}
