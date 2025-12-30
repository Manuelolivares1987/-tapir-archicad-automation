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
    public class WindowWallId
    {
        [JsonProperty ("guid")]
        public string Guid;
    }

    public class WindowData
    {
        [JsonProperty ("wallId")]
        public WindowWallId WallId;

        [JsonProperty ("objLoc")]
        public double ObjLoc;

        [JsonProperty ("lower")]
        public double Lower;

        [JsonProperty ("height")]
        public double Height;

        [JsonProperty ("width")]
        public double Width;

        [JsonProperty ("flipHorizontal")]
        public bool FlipHorizontal;

        [JsonProperty ("flipVertical")]
        public bool FlipVertical;
    }

    public class CreateWindowsParameters
    {
        [JsonProperty ("windowsData")]
        public List<WindowData> WindowsData;
    }

    public class CreateWindowsComponent : ArchicadExecutorComponent
    {
        public CreateWindowsComponent ()
          : base (
                "Create Windows",
                "CreateWindows",
                "Create window elements in walls in Archicad",
                "Elements"
            )
        {
        }

        protected override void RegisterInputParams (GH_InputParamManager pManager)
        {
            pManager.AddTextParameter ("WallGuids", "WallGuids", "GUIDs of the walls where windows will be placed.", GH_ParamAccess.list);
            pManager.AddNumberParameter ("Location", "Location", "Location along the wall (0.0 to 1.0 or absolute distance in meters).", GH_ParamAccess.list, 0.5);
            pManager.AddNumberParameter ("SillHeight", "SillHeight", "Height of the window sill from the floor (meters).", GH_ParamAccess.list, 0.9);
            pManager.AddNumberParameter ("Height", "Height", "Height of the window opening (meters).", GH_ParamAccess.list, 1.2);
            pManager.AddNumberParameter ("Width", "Width", "Width of the window opening (meters).", GH_ParamAccess.list, 1.0);
            pManager.AddBooleanParameter ("FlipH", "FlipH", "Flip window horizontally.", GH_ParamAccess.list, false);
            pManager.AddBooleanParameter ("FlipV", "FlipV", "Flip window vertically.", GH_ParamAccess.list, false);

            pManager[1].Optional = true;
            pManager[2].Optional = true;
            pManager[3].Optional = true;
            pManager[4].Optional = true;
            pManager[5].Optional = true;
            pManager[6].Optional = true;
        }

        protected override void RegisterOutputParams (GH_OutputParamManager pManager)
        {
            pManager.AddTextParameter ("WindowGuids", "WindowGuids", "GUIDs of the created windows.", GH_ParamAccess.list);
        }

        protected override void Solve (IGH_DataAccess DA)
        {
            List<string> wallGuids = new List<string> ();
            List<double> locations = new List<double> ();
            List<double> sillHeights = new List<double> ();
            List<double> heights = new List<double> ();
            List<double> widths = new List<double> ();
            List<bool> flipH = new List<bool> ();
            List<bool> flipV = new List<bool> ();

            if (!DA.GetDataList (0, wallGuids)) {
                AddRuntimeMessage (GH_RuntimeMessageLevel.Error, "Failed to get wall GUIDs.");
                return;
            }

            DA.GetDataList (1, locations);
            DA.GetDataList (2, sillHeights);
            DA.GetDataList (3, heights);
            DA.GetDataList (4, widths);
            DA.GetDataList (5, flipH);
            DA.GetDataList (6, flipV);

            List<WindowData> windowsData = new List<WindowData> ();
            for (int i = 0; i < wallGuids.Count; i++) {
                WindowData window = new WindowData {
                    WallId = new WindowWallId { Guid = wallGuids[i] },
                    ObjLoc = i < locations.Count ? locations[i] : (locations.Count > 0 ? locations[locations.Count - 1] : 0.5),
                    Lower = i < sillHeights.Count ? sillHeights[i] : (sillHeights.Count > 0 ? sillHeights[sillHeights.Count - 1] : 0.9),
                    Height = i < heights.Count ? heights[i] : (heights.Count > 0 ? heights[heights.Count - 1] : 1.2),
                    Width = i < widths.Count ? widths[i] : (widths.Count > 0 ? widths[widths.Count - 1] : 1.0),
                    FlipHorizontal = i < flipH.Count ? flipH[i] : (flipH.Count > 0 ? flipH[flipH.Count - 1] : false),
                    FlipVertical = i < flipV.Count ? flipV[i] : (flipV.Count > 0 ? flipV[flipV.Count - 1] : false)
                };
                windowsData.Add (window);
            }

            JObject parametersObj = JObject.FromObject (new CreateWindowsParameters { WindowsData = windowsData });
            CommandResponse response = SendArchicadAddOnCommand ("TapirCommand", "CreateWindows", parametersObj);

            if (!response.Succeeded) {
                AddRuntimeMessage (GH_RuntimeMessageLevel.Error, response.GetErrorMessage ());
                return;
            }

            List<string> createdGuids = new List<string> ();
            JArray windowsArray = response.Result["windows"] as JArray;
            if (windowsArray != null) {
                foreach (JObject window in windowsArray) {
                    createdGuids.Add (window["guid"]?.ToString () ?? "");
                }
            }

            DA.SetDataList (0, createdGuids);
        }

        public override Guid ComponentGuid => new Guid ("b2c3d4e5-f6a7-8901-bcde-f23456789012");
    }
}
