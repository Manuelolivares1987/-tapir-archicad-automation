using Grasshopper.Kernel;
using Newtonsoft.Json;
using Newtonsoft.Json.Linq;
using System;
using System.Collections.Generic;
using TapirGrasshopperPlugin.Data;
using TapirGrasshopperPlugin.Utilities;

namespace TapirGrasshopperPlugin.Components.ElementsComponents
{
    public class GetBuildingTotalsComponent : ArchicadExecutorComponent
    {
        public GetBuildingTotalsComponent ()
          : base (
                "Get Building Totals",
                "BuildingTotals",
                "Get a summary of all building quantities (areas, volumes, counts)",
                "Elements"
            )
        {
        }

        protected override void RegisterInputParams (GH_InputParamManager pManager)
        {
            pManager.AddBooleanParameter ("ByFloor", "ByFloor", "Include breakdown by floor.", GH_ParamAccess.item, true);
            pManager[0].Optional = true;
        }

        protected override void RegisterOutputParams (GH_OutputParamManager pManager)
        {
            pManager.AddNumberParameter ("WallLength", "WallLen", "Total wall length (m).", GH_ParamAccess.item);
            pManager.AddNumberParameter ("WallArea", "WallArea", "Total wall area (m2).", GH_ParamAccess.item);
            pManager.AddNumberParameter ("WallVolume", "WallVol", "Total wall volume (m3).", GH_ParamAccess.item);
            pManager.AddIntegerParameter ("WallCount", "Walls", "Number of walls.", GH_ParamAccess.item);
            pManager.AddNumberParameter ("SlabArea", "SlabArea", "Total slab area (m2).", GH_ParamAccess.item);
            pManager.AddNumberParameter ("SlabVolume", "SlabVol", "Total slab volume (m3).", GH_ParamAccess.item);
            pManager.AddIntegerParameter ("SlabCount", "Slabs", "Number of slabs.", GH_ParamAccess.item);
            pManager.AddNumberParameter ("RoofArea", "RoofArea", "Total roof area (m2).", GH_ParamAccess.item);
            pManager.AddNumberParameter ("RoofVolume", "RoofVol", "Total roof volume (m3).", GH_ParamAccess.item);
            pManager.AddIntegerParameter ("RoofCount", "Roofs", "Number of roofs.", GH_ParamAccess.item);
            pManager.AddNumberParameter ("BeamLength", "BeamLen", "Total beam length (m).", GH_ParamAccess.item);
            pManager.AddNumberParameter ("BeamVolume", "BeamVol", "Total beam volume (m3).", GH_ParamAccess.item);
            pManager.AddIntegerParameter ("BeamCount", "Beams", "Number of beams.", GH_ParamAccess.item);
            pManager.AddNumberParameter ("ColumnVolume", "ColVol", "Total column volume (m3).", GH_ParamAccess.item);
            pManager.AddIntegerParameter ("ColumnCount", "Columns", "Number of columns.", GH_ParamAccess.item);
            pManager.AddNumberParameter ("ZoneArea", "ZoneArea", "Total zone area (m2).", GH_ParamAccess.item);
            pManager.AddIntegerParameter ("ZoneCount", "Zones", "Number of zones.", GH_ParamAccess.item);
            pManager.AddIntegerParameter ("DoorsCount", "Doors", "Number of doors.", GH_ParamAccess.item);
            pManager.AddIntegerParameter ("WindowsCount", "Windows", "Number of windows.", GH_ParamAccess.item);
            pManager.AddNumberParameter ("OpeningsArea", "OpenArea", "Total openings area (m2).", GH_ParamAccess.item);
            pManager.AddNumberParameter ("GrossFloorArea", "GFA", "Gross floor area (m2).", GH_ParamAccess.item);
            pManager.AddNumberParameter ("TotalVolume", "TotalVol", "Total building volume (m3).", GH_ParamAccess.item);
        }

        protected override void Solve (IGH_DataAccess DA)
        {
            bool byFloor = true;
            DA.GetData (0, ref byFloor);

            JObject parametersObj = new JObject ();
            parametersObj["includeByFloor"] = byFloor;

            CommandResponse response = SendArchicadAddOnCommand ("TapirCommand", "GetBuildingTotals", parametersObj);

            if (!response.Succeeded) {
                AddRuntimeMessage (GH_RuntimeMessageLevel.Error, response.GetErrorMessage ());
                return;
            }

            JObject building = response.Result["building"] as JObject;
            if (building != null) {
                DA.SetData (0, (double)(building["totalWallLength"] ?? 0));
                DA.SetData (1, (double)(building["totalWallArea"] ?? 0));
                DA.SetData (2, (double)(building["totalWallVolume"] ?? 0));
                DA.SetData (3, (int)(building["wallCount"] ?? 0));
                DA.SetData (4, (double)(building["totalSlabArea"] ?? 0));
                DA.SetData (5, (double)(building["totalSlabVolume"] ?? 0));
                DA.SetData (6, (int)(building["slabCount"] ?? 0));
                DA.SetData (7, (double)(building["totalRoofArea"] ?? 0));
                DA.SetData (8, (double)(building["totalRoofVolume"] ?? 0));
                DA.SetData (9, (int)(building["roofCount"] ?? 0));
                DA.SetData (10, (double)(building["totalBeamLength"] ?? 0));
                DA.SetData (11, (double)(building["totalBeamVolume"] ?? 0));
                DA.SetData (12, (int)(building["beamCount"] ?? 0));
                DA.SetData (13, (double)(building["totalColumnVolume"] ?? 0));
                DA.SetData (14, (int)(building["columnCount"] ?? 0));
                DA.SetData (15, (double)(building["totalZoneArea"] ?? 0));
                DA.SetData (16, (int)(building["zoneCount"] ?? 0));
                DA.SetData (17, (int)(building["doorsCount"] ?? 0));
                DA.SetData (18, (int)(building["windowsCount"] ?? 0));
                DA.SetData (19, (double)(building["totalOpeningsArea"] ?? 0));
                DA.SetData (20, (double)(building["grossFloorArea"] ?? 0));
                DA.SetData (21, (double)(building["totalVolume"] ?? 0));
            }
        }

        public override Guid ComponentGuid => new Guid ("f6a7b8c9-d0e1-2345-f012-678901234567");
    }
}
