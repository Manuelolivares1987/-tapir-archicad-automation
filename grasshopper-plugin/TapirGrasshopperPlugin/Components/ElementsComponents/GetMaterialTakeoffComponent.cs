using Grasshopper.Kernel;
using Newtonsoft.Json;
using Newtonsoft.Json.Linq;
using System;
using System.Collections.Generic;
using TapirGrasshopperPlugin.Data;
using TapirGrasshopperPlugin.Utilities;

namespace TapirGrasshopperPlugin.Components.ElementsComponents
{
    public class GetMaterialTakeoffComponent : ArchicadExecutorComponent
    {
        public GetMaterialTakeoffComponent ()
          : base (
                "Get Material Takeoff",
                "MatTakeoff",
                "Get material quantities from the model (cubicacion de materiales)",
                "Elements"
            )
        {
        }

        protected override void RegisterInputParams (GH_InputParamManager pManager)
        {
            pManager.AddTextParameter ("ElementTypes", "Types", "Optional: Element types to include (Wall, Slab, Roof, Beam, Column). If empty, includes all.", GH_ParamAccess.list);
            pManager[0].Optional = true;
        }

        protected override void RegisterOutputParams (GH_OutputParamManager pManager)
        {
            pManager.AddTextParameter ("MaterialNames", "Names", "Material names.", GH_ParamAccess.list);
            pManager.AddNumberParameter ("Volumes", "Volumes", "Material volumes (m3).", GH_ParamAccess.list);
            pManager.AddNumberParameter ("Areas", "Areas", "Material areas (m2).", GH_ParamAccess.list);
            pManager.AddIntegerParameter ("ElementCounts", "Counts", "Number of elements per material.", GH_ParamAccess.list);
            pManager.AddNumberParameter ("TotalVolume", "TotVol", "Total volume (m3).", GH_ParamAccess.item);
            pManager.AddNumberParameter ("TotalArea", "TotArea", "Total area (m2).", GH_ParamAccess.item);
            pManager.AddIntegerParameter ("MaterialCount", "MatCount", "Number of different materials.", GH_ParamAccess.item);
            pManager.AddIntegerParameter ("TotalElements", "TotElem", "Total number of elements.", GH_ParamAccess.item);
        }

        protected override void Solve (IGH_DataAccess DA)
        {
            List<string> elementTypes = new List<string> ();
            DA.GetDataList (0, elementTypes);

            JObject parametersObj = new JObject ();

            if (elementTypes.Count > 0) {
                JArray typesArray = new JArray ();
                foreach (string type in elementTypes) {
                    typesArray.Add (type);
                }
                parametersObj["elementTypes"] = typesArray;
            }

            parametersObj["groupBy"] = "material";

            CommandResponse response = SendArchicadAddOnCommand ("TapirCommand", "GetMaterialTakeoff", parametersObj);

            if (!response.Succeeded) {
                AddRuntimeMessage (GH_RuntimeMessageLevel.Error, response.GetErrorMessage ());
                return;
            }

            List<string> materialNames = new List<string> ();
            List<double> volumes = new List<double> ();
            List<double> areas = new List<double> ();
            List<int> elementCounts = new List<int> ();

            JArray materials = response.Result["materials"] as JArray;
            if (materials != null) {
                foreach (JObject material in materials) {
                    materialNames.Add (material["name"]?.ToString () ?? "Unknown");
                    volumes.Add ((double)(material["volume"] ?? 0));
                    areas.Add ((double)(material["area"] ?? 0));
                    elementCounts.Add ((int)(material["elementCount"] ?? 0));
                }
            }

            DA.SetDataList (0, materialNames);
            DA.SetDataList (1, volumes);
            DA.SetDataList (2, areas);
            DA.SetDataList (3, elementCounts);

            JObject summary = response.Result["summary"] as JObject;
            if (summary != null) {
                DA.SetData (4, (double)(summary["totalVolume"] ?? 0));
                DA.SetData (5, (double)(summary["totalArea"] ?? 0));
                DA.SetData (6, (int)(summary["materialCount"] ?? 0));
                DA.SetData (7, (int)(summary["elementCount"] ?? 0));
            }
        }

        public override Guid ComponentGuid => new Guid ("b8c9d0e1-f2a3-4567-1234-890123456789");
    }
}
