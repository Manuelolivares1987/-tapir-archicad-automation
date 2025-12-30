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
    public class DoorWallId
    {
        [JsonProperty ("guid")]
        public string Guid;
    }

    public class DoorData
    {
        [JsonProperty ("wallId")]
        public DoorWallId WallId;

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

    public class CreateDoorsParameters
    {
        [JsonProperty ("doorsData")]
        public List<DoorData> DoorsData;
    }

    public class CreateDoorsComponent : ArchicadExecutorComponent
    {
        public CreateDoorsComponent ()
          : base (
                "Create Doors",
                "CreateDoors",
                "Create door elements in walls in Archicad",
                "Elements"
            )
        {
        }

        protected override void RegisterInputParams (GH_InputParamManager pManager)
        {
            pManager.AddTextParameter ("WallGuids", "WallGuids", "GUIDs of the walls where doors will be placed.", GH_ParamAccess.list);
            pManager.AddNumberParameter ("Location", "Location", "Location along the wall (0.0 to 1.0 or absolute distance in meters).", GH_ParamAccess.list, 0.5);
            pManager.AddNumberParameter ("SillHeight", "SillHeight", "Height of the door sill from the floor (meters).", GH_ParamAccess.list, 0.0);
            pManager.AddNumberParameter ("Height", "Height", "Height of the door opening (meters).", GH_ParamAccess.list, 2.1);
            pManager.AddNumberParameter ("Width", "Width", "Width of the door opening (meters).", GH_ParamAccess.list, 0.9);
            pManager.AddBooleanParameter ("FlipH", "FlipH", "Flip door horizontally.", GH_ParamAccess.list, false);
            pManager.AddBooleanParameter ("FlipV", "FlipV", "Flip door vertically (swing direction).", GH_ParamAccess.list, false);

            pManager[1].Optional = true;
            pManager[2].Optional = true;
            pManager[3].Optional = true;
            pManager[4].Optional = true;
            pManager[5].Optional = true;
            pManager[6].Optional = true;
        }

        protected override void RegisterOutputParams (GH_OutputParamManager pManager)
        {
            pManager.AddTextParameter ("DoorGuids", "DoorGuids", "GUIDs of the created doors.", GH_ParamAccess.list);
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

            List<DoorData> doorsData = new List<DoorData> ();
            for (int i = 0; i < wallGuids.Count; i++) {
                DoorData door = new DoorData {
                    WallId = new DoorWallId { Guid = wallGuids[i] },
                    ObjLoc = i < locations.Count ? locations[i] : (locations.Count > 0 ? locations[locations.Count - 1] : 0.5),
                    Lower = i < sillHeights.Count ? sillHeights[i] : (sillHeights.Count > 0 ? sillHeights[sillHeights.Count - 1] : 0.0),
                    Height = i < heights.Count ? heights[i] : (heights.Count > 0 ? heights[heights.Count - 1] : 2.1),
                    Width = i < widths.Count ? widths[i] : (widths.Count > 0 ? widths[widths.Count - 1] : 0.9),
                    FlipHorizontal = i < flipH.Count ? flipH[i] : (flipH.Count > 0 ? flipH[flipH.Count - 1] : false),
                    FlipVertical = i < flipV.Count ? flipV[i] : (flipV.Count > 0 ? flipV[flipV.Count - 1] : false)
                };
                doorsData.Add (door);
            }

            JObject parametersObj = JObject.FromObject (new CreateDoorsParameters { DoorsData = doorsData });
            CommandResponse response = SendArchicadAddOnCommand ("TapirCommand", "CreateDoors", parametersObj);

            if (!response.Succeeded) {
                AddRuntimeMessage (GH_RuntimeMessageLevel.Error, response.GetErrorMessage ());
                return;
            }

            List<string> createdGuids = new List<string> ();
            JArray doorsArray = response.Result["doors"] as JArray;
            if (doorsArray != null) {
                foreach (JObject door in doorsArray) {
                    createdGuids.Add (door["guid"]?.ToString () ?? "");
                }
            }

            DA.SetDataList (0, createdGuids);
        }

        public override Guid ComponentGuid => new Guid ("a1b2c3d4-e5f6-7890-abcd-ef1234567890");
    }
}
