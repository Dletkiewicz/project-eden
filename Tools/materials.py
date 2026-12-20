"""Run in the Unreal Python commandlet. Generated assets are disposable."""
from pathlib import Path
import os
import unreal as u

ROOT = Path(__file__).parent
DEST = "/Game/Generated"
assets = u.EditorAssetLibrary
edit = u.MaterialEditingLibrary
tools = u.AssetToolsHelpers.get_asset_tools()
prop = u.MaterialProperty
assets.make_directory(DEST)
atlas = Path(os.getenv("EDEN_LIGHT_TOOLS", "C:/Games/BW-Light-Tools")) / "Terrain/Detail.png"
rock = Path(os.getenv("EDEN_ROCK", "C:/GameDev/Assets/VisualToolkit/ambientCG/Rock030/Rock030_1K-JPG_Color.jpg"))


def load_texture(source, name):
    if not source.is_file():
        raise RuntimeError(f"Missing texture {source}")
    task = u.AssetImportTask()
    task.filename = str(source)
    task.destination_path = DEST
    task.destination_name = name
    task.automated = True
    task.replace_existing = True
    task.save = True
    tools.import_asset_tasks([task])
    if not task.imported_object_paths:
        raise RuntimeError(f"Import failed {source}")
    return assets.load_asset(task.imported_object_paths[0])


texture = load_texture(atlas, "Detail")
cliff = load_texture(rock, "Cliff")
buildings = load_texture(ROOT.parent / "Saved/Buildings.tga", "Buildings")


def material(name, kind):
    path = DEST + "/" + name
    m = assets.load_asset(path) if assets.does_asset_exist(path) else tools.create_asset(
        name, DEST, u.Material, u.MaterialFactoryNew())
    edit.delete_all_material_expressions(m)
    m.set_editor_property("two_sided", kind == "props")
    if kind == "props":
        edit.set_material_usage(m, u.MaterialUsage.MATUSAGE_INSTANCED_STATIC_MESHES)

    def node(cls, x, y):
        return edit.create_material_expression(m, cls, x, y)

    def output(expr, slot):
        if not edit.connect_material_property(expr, "", slot):
            raise RuntimeError(f"Connection failed {slot}")

    color = node(u.MaterialExpressionVertexColor, -1000, -180)
    rough = node(u.MaterialExpressionConstant, -250, 450)
    rough.set_editor_property("r", 0.24 if kind == "ocean" else 0.82)
    output(rough, prop.MP_ROUGHNESS)
    uv = node(u.MaterialExpressionTextureCoordinate, -1000, 40)
    time = node(u.MaterialExpressionTime, -1000, 250)
    detail = node(u.MaterialExpressionTextureObject, -1000, 450)
    detail.set_editor_property("texture", buildings if kind == "props" else texture)
    feeds = dict(Weights=color, XY=uv, Seconds=time, Atlas=detail)
    if kind == "land":
        stone = node(u.MaterialExpressionTextureObject, -1000, 660)
        stone.set_editor_property("texture", cliff)
        feeds["Cliff"] = stone
    slots = [("color", prop.MP_BASE_COLOR)]
    if kind != "props":
        slots.append(("normal", prop.MP_NORMAL))
    else:
        slots.append(("wind", prop.MP_WORLD_POSITION_OFFSET))
    for i, (suffix, slot) in enumerate(slots):
        if suffix == "wind":
            feeds = dict(XY=uv, Seconds=time, Phase=node(u.MaterialExpressionPerInstanceRandom, -980, 710))
        custom = node(u.MaterialExpressionCustom, -470, i*300)
        custom.set_editor_property("description", kind + " " + suffix)
        code = (ROOT / "noise.hlsl").read_text() + "\n" + (ROOT / f"{kind}_{suffix}.hlsl").read_text()
        custom.set_editor_property("code", code)
        custom.set_editor_property("output_type", u.CustomMaterialOutputType.CMOT_FLOAT3)
        pins = []
        for key in feeds:
            pin = u.CustomInput()
            pin.set_editor_property("input_name", key)
            pins.append(pin)
        custom.set_editor_property("inputs", pins)
        for key, source in feeds.items():
            if not edit.connect_material_expressions(source, "", custom, key):
                raise RuntimeError(f"Missing input {key}")
        output(custom, slot)
    edit.recompile_material(m)
    if not assets.save_loaded_asset(m, False):
        raise RuntimeError("Save failed " + name)


material("M_Highlands", "land")
material("M_Lagoon", "ocean")
material("M_Grove", "props")
u.log("EDEN_MATERIALS_READY")
