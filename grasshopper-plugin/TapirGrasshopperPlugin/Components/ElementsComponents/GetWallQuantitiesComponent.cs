using Grasshopper.Kernel;
using Grasshopper.Kernel.Data;
using Grasshopper.Kernel.Types;
using Newtonsoft.Json;
using Newtonsoft.Json.Linq;
using System;
using System.Collections.Generic;
using TapirGrasshopperPlugin.Data;
using TapirGrasshopperPlugin.Utilities;

namespace TapirGrasshopperPlugin.Components.ElementsComponents
{
    public class GetWallQuantitiesComponent : ArchicadExecutorComponent
    {
        public GetWallQuantitiesComponent ()
          : base (
                "Get Wall Quantities",
                "WallQty",
                "Get detailed quantities of wall elements (areas, volumes, openings)",
                "Elements"
            )
        {
        }

        protected override void RegisterInputParams (GH_InputParamManager pManager)
        {
            pManager.AddTextParameter ("WallGuids", "Guids", "Optional: Wall GUIDs to query. If empty, gets all walls.", GH_ParamAccess.list);
            pManager[0].Optional = true;
        }

        protected override void RegisterOutputParams (GH_OutputParamManager pManager)
        {
            pManager.AddTextParameter ("ElementIds", "Ids", "Element GUIDs.", GH_ParamAccess.list);
            pManager.AddNumberParameter ("Lengths", "Len", "Wall lengths (m).", GH_ParamAccess.list);
            pManager.AddNumberParameter ("Heights", "Hgt", "Wall heights (m).", GH_ParamAccess.list);
            pManager.AddNumberParameter ("Thicknesses", "Thk", "Wall thicknesses (m).", GH_ParamAccess.list);
            pManager.AddNumberParameter ("GrossAreas", "Gross", "Gross side areas (m2).", GH_ParamAccess.list);
            pManager.AddNumberParameter ("NetAreas", "Net", "Net side areas (m2).", GH_ParamAccess.list);
            pManager.AddNumberParameter ("OpeningsAreas", "Open", "Openings areas (m2).", GH_ParamAccess.list);
            pManager.AddNumberParameter ("Volumes", "Vol", "Wall volumes (m3).", GH_ParamAccess.list);
            pManager.AddIntegerParameter ("DoorsCount", "Doors", "Doors count per wall.", GH_ParamAccess.list);
            pManager.AddIntegerParameter ("WindowsCount", "Windows", "Windows count per wall.", GH_ParamAccess.list);
            pManager.AddNumberParameter ("TotalLength", "TotLen", "Total length (m).", GH_ParamAccess.item);
            pManager.AddNumberParameter ("TotalGrossArea", "TotGross", "Total gross area (m2).", GH_ParamAccess.item);
            pManager.AddNumberParameter ("TotalNetArea", "TotNet", "Total net area (m2).", GH_ParamAccess.item);
            pManager.AddNumberParameter ("TotalVolume", "TotVol", "Total volume (m3).", GH_ParamAccess.item);
        }

        protected override void Solve (IGH_DataAccess DA)
        {
            List<string> wallGuids = new List<string> ();
            DA.GetDataList (0, wallGuids);

            JObject parametersObj = new JObject ();

            if (wallGuids.Count > 0) {
                JArray elementsArray = new JArray ();
                foreach (string guid in wallGuids) {
                    elementsArray.Add (new JObject { ["elementId"] = new JObject { ["guid"] = guid } });
                }
                parametersObj["elements"] = elementsArray;
            }

            CommandResponse response = SendArchicadAddOnCommand ("TapirCommand", "GetWallQuantities", parametersObj);

            if (!response.Succeeded) {
                AddRuntimeMessage (GH_RuntimeMessageLevel.Error, response.GetErrorMessage ());
                return;
            }

            List<string> elementIds = new List<string> ();
            List<double> lengths = new List<double> ();
            List<double> heights = new List<double> ();
            List<double> thicknesses = new List<double> ();
            List<double> grossAreas = new List<double> ();
            List<double> netAreas = new List<double> ();
            List<double> openingsAreas = new List<double> ();
            List<double> volumes = new List<double> ();
            List<int> doorsCount = new List<int> ();
            List<int> windowsCount = new List<int> ();

            JArray wallQuantities = response.Result["wallQuantities"] as JArray;
            if (wallQuantities != null) {
                foreach (JObject wall in wallQuantities) {
                    JObject elemId = wall["elementId"] as JObject;
                    elementIds.Add (elemId?["guid"]?.ToString () ?? "");
                    lengths.Add ((double)(wall["length"] ?? 0));
                    heights.Add ((double)(wall["height"] ?? 0));
                    thicknesses.Add ((double)(wall["thickness"] ?? 0));
                    grossAreas.Add ((double)(wall["grossSideArea"] ?? 0));
                    netAreas.Add ((double)(wall["netSideArea"] ?? 0));
                    openingsAreas.Add ((double)(wall["openingsArea"] ?? 0));
                    volumes.Add ((double)(wall["netVolume"] ?? 0));
                    doorsCount.Add ((int)(wall["doorsCount"] ?? 0));
                    windowsCount.Add ((int)(wall["windowsCount"] ?? 0));
                }
            }

            DA.SetDataList (0, elementIds);
            DA.SetDataList (1, lengths);
            DA.SetDataList (2, heights);
            DA.SetDataList (3, thicknesses);
            DA.SetDataList (4, grossAreas);
            DA.SetDataList (5, netAreas);
            DA.SetDataList (6, openingsAreas);
            DA.SetDataList (7, volumes);
            DA.SetDataList (8, doorsCount);
            DA.SetDataList (9, windowsCount);

            JObject totals = response.Result["totals"] as JObject;
            if (totals != null) {
                DA.SetData (10, (double)(totals["totalLength"] ?? 0));
                DA.SetData (11, (double)(totals["totalGrossArea"] ?? 0));
                DA.SetData (12, (double)(totals["totalNetArea"] ?? 0));
                DA.SetData (13, (double)(totals["totalVolume"] ?? 0));
            }
        }

        public override Guid ComponentGuid => new Guid ("a7b8c9d0-e1f2-3456-0123-789012345678");
    }
}
