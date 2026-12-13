"""Run once through Unreal Editor's Python commandlet before playing."""
from pathlib import Path
import unreal as ue

lib = ue.EditorAssetLibrary
graph = ue.MaterialEditingLibrary
tools = ue.AssetToolsHelpers.get_asset_tools()
folder = "/Game/Art"
lib.make_directory(folder)
root = Path(ue.Paths.convert_relative_path_to_full(ue.Paths.project_content_dir()))/"Atlas"


def texture(name):
    path = folder+"/T_"+name
    if not lib.does_asset_exist(path):
        task = ue.AssetImportTask()
        for key, value in dict(filename=str(root/(name+".jpg")), destination_path=folder,
                               destination_name="T_"+name, automated=True, save=True).items():
            task.set_editor_property(key, value)
        tools.import_asset_tasks([task])
    asset = lib.load_asset(path)
    if not asset:
        raise RuntimeError(path)
    return asset


def node(kind, **props):
    global index
    index += 1
    obj = graph.create_material_expression(mat, getattr(ue, "MaterialExpression"+kind),
                                           -1800+220*(index//5), (index%5)*260)
    for k, v in props.items():
        obj.set_editor_property(k, v)
    return obj


def wire(value, dst, pin):
    src, output = value if isinstance(value, tuple) else (value, "")
    if not graph.connect_material_expressions(src, output, dst, pin):
        raise RuntimeError("Cannot connect "+str(src)+" to "+pin)


def op(kind, **inputs):
    result = node(kind)
    for pin, value in inputs.items():
        wire(value, result, "" if pin=="Input" else pin)
    return result


def scalar(value):
    return node("Constant", r=value)


def color(r,g,b):
    return node("Constant3Vector", constant=ue.LinearColor(r,g,b,1))


def lerp(a,b,f):
    return op("LinearInterpolate", A=a, B=b, Alpha=f)


def mul(a,b):
    return op("Multiply", A=a, B=b)


def output(value, name):
    if not graph.connect_material_property(value, "", getattr(ue.MaterialProperty, "MP_"+name)):
        raise RuntimeError("Material output "+name)


def sample(name, uv):
    result = node("TextureSample", texture=texture(name))
    wire(uv,result,"UVs")
    return result


for name in ("M_Atlas","M_Land","M_Sea","M_Alloy","M_Village"):
    path = folder+"/"+name
    if lib.does_asset_exist(path):
        continue
    index = 0
    mat = tools.create_asset(name,folder,ue.Material,ue.MaterialFactoryNew())
    mat.set_editor_property("two_sided",True)
    base=node("VertexColor")
    uv=node("TextureCoordinate")
    rough=scalar(.72)
    if name=="M_Alloy":
        output(scalar(.73),"METALLIC")
        rough=lerp(scalar(.31),scalar(.18),op("Fresnel"))
    elif name=="M_Village":
        # Project in world units so adjacent wall panels share a continuous grain.
        pos=node("WorldPosition")
        def project(u,v):
            x=op("DotProduct",A=pos,B=color(*u))
            y=op("DotProduct",A=pos,B=color(*v))
            coord=mul(op("AppendVector",A=x,B=y),scalar(.003))
            mirror=op("Abs",Input=op("Subtract",A=mul(op("Frac",Input=coord),scalar(2)),B=scalar(1)))
            return sample("surfaces",op("Add",A=mul(mirror,scalar(.478)),B=node("Constant2Vector",r=.511,g=.011)))
        x,y,z=(1,0,0),(0,1,0),(0,0,1)
        n=op("Abs",Input=node("PixelNormalWS"))
        east=op("DotProduct",A=n,B=color(*x))
        top=op("DotProduct",A=n,B=color(*z))
        stone=lerp(lerp(project(x,z),project(y,z),east),project(x,y),top)
        grain=op("DotProduct",A=stone,B=color(.21,.72,.07))
        base=mul(base,op("Add",A=scalar(.74),B=mul(grain,scalar(1.15))))
        rough=lerp(scalar(.82),scalar(.48),grain)
    elif name=="M_Atlas":
        alpha=(base,"A")
        skin=sample("portraits",uv)
        cape=sample("fabrics",uv)
        painted=lerp(base,skin,op("Saturate",Input=mul(alpha,scalar(2))))
        base=lerp(painted,cape,op("Saturate",Input=op("Subtract",A=mul(alpha,scalar(2)),B=scalar(1))))
    elif name=="M_Land":
        # Mirror samples at tile edges to avoid abrupt texture seams.
        folded=op("Abs",Input=op("Subtract",A=mul(op("Frac",Input=uv),scalar(2)),B=scalar(1)))
        tile=mul(folded,scalar(.478))
        grass=sample("surfaces",op("Add",A=tile,B=node("Constant2Vector",r=.011,g=.011)))
        rock=sample("surfaces",op("Add",A=tile,B=node("Constant2Vector",r=.511,g=.011)))
        normal=node("PixelNormalWS")
        slope=op("Saturate",Input=mul(op("OneMinus",Input=op("DotProduct",A=normal,B=color(0,0,1))),scalar(3)))
        detail=lerp(grass,rock,slope)
        base=mul(base,op("Add",A=scalar(.46),B=mul(detail,scalar(2.4))))
        wet=node("ScalarParameter",parameter_name="Wet",default_value=0)
        snow=node("ScalarParameter",parameter_name="Snow",default_value=0)
        rough=lerp(rough,scalar(.27),wet)
        base=lerp(base,color(.78,.87,.96),mul(snow,op("OneMinus",Input=slope)))
    else:
        waves=node("Panner",speed_x=.032,speed_y=.014)
        wire(uv,waves,"Coordinate")
        ripple=op("Sine",Input=op("DotProduct",A=waves,B=node("Constant2Vector",r=1,g=3)))
        base=lerp(color(.006,.085,.12),color(.02,.23,.25),op("Fresnel"))
        rough=op("Add",A=scalar(.19),B=mul(ripple,scalar(.065)))
        # World position offset is not exposed to Python in UE 5.5, so the sea ripples through roughness only.
    output(base,"BASE_COLOR")
    output(rough,"ROUGHNESS")
    graph.recompile_material(mat)
    if not lib.save_loaded_asset(mat,False):
        raise RuntimeError(path)
