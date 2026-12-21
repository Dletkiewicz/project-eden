"""Run in the Unreal Python commandlet. Generated assets are disposable."""
from pathlib import Path
import unreal as u

ROOT = Path(__file__).parent
DEST = "/Game/Generated"
assets = u.EditorAssetLibrary
edit = u.MaterialEditingLibrary
tools = u.AssetToolsHelpers.get_asset_tools()
prop = u.MaterialProperty
assets.make_directory(DEST)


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


trees = load_texture(ROOT.parent / "Saved/Trees.tga", "Trees")
tiles = load_texture(ROOT.parent / "Saved/Land1Tiles.tga", "Land1Tiles")
nodes = load_texture(ROOT.parent / "Saved/Land1Nodes.tga", "Land1Nodes")
nodes.set_editor_property("compression_settings", u.TextureCompressionSettings.TC_VECTOR_DISPLACEMENTMAP)
nodes.set_editor_property("srgb", False)
nodes.set_editor_property("never_stream", True)
assets.save_loaded_asset(nodes, False)
buildings = load_texture(ROOT.parent / "Saved/Buildings.tga", "Buildings")


def material(name, kind):
    path = DEST + "/" + name
    m = assets.load_asset(path) if assets.does_asset_exist(path) else tools.create_asset(
        name, DEST, u.Material, u.MaterialFactoryNew())
    edit.delete_all_material_expressions(m)
    m.set_editor_property("two_sided", kind in ("props", "trees"))
    if kind == "trees":
        m.set_editor_property("blend_mode", u.BlendMode.BLEND_MASKED)
        edit.set_material_usage(m, u.MaterialUsage.MATUSAGE_INSTANCED_STATIC_MESHES)

    if kind == "props":
        edit.set_material_usage(m, u.MaterialUsage.MATUSAGE_INSTANCED_STATIC_MESHES)

    def node(cls, x, y):
        return edit.create_material_expression(m, cls, x, y)

    def output(expr, slot):
        if not edit.connect_material_property(expr, "", slot):
            raise RuntimeError(f"Connection failed {slot}")

    if kind == "trees":
        leaf = node(u.MaterialExpressionTextureSample, -380, -350)
        leaf.set_editor_property("texture", trees)
        output(leaf, prop.MP_BASE_COLOR)
        if not edit.connect_material_property(leaf, "A", prop.MP_OPACITY_MASK):
            raise RuntimeError("Missing tree mask")

    color = node(u.MaterialExpressionVertexColor, -1000, -180)
    rough = node(u.MaterialExpressionConstant, -250, 450)
    rough.set_editor_property("r", 0.24 if kind == "ocean" else 0.82)
    output(rough, prop.MP_ROUGHNESS)
    uv = node(u.MaterialExpressionTextureCoordinate, -1000, 40)
    time = node(u.MaterialExpressionTime, -1000, 250)
    detail = node(u.MaterialExpressionTextureObject, -1000, 450)
    detail.set_editor_property("texture", buildings if kind == "props" else tiles)
    feeds = dict(Weights=color, XY=uv, Seconds=time, Atlas=detail)
    if kind == "land":
        stone = node(u.MaterialExpressionTextureObject, -1000, 660)
        stone.set_editor_property("texture", nodes)
        stone.set_editor_property("sampler_type", u.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR)
        feeds["Cells"] = stone
    slots = [("color", prop.MP_BASE_COLOR)]
    if kind in ("land", "ocean"):
        slots.append(("normal", prop.MP_NORMAL))
    elif kind == "trees":
        slots = [("wind", prop.MP_WORLD_POSITION_OFFSET)]
    for i, (suffix, slot) in enumerate(slots):
        if suffix == "wind":
            feeds = dict(Seconds=time, Phase=node(u.MaterialExpressionPerInstanceRandom, -980, 710))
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
        if suffix == "wind":
            pin = u.CustomInput()
            pin.set_editor_property("input_name", "Bend")
            pins.append(pin)
        custom.set_editor_property("inputs", pins)
        if suffix == "wind" and not edit.connect_material_expressions(color, "A", custom, "Bend"):
            raise RuntimeError("Missing wind weight")
        for key, source in feeds.items():
            if not edit.connect_material_expressions(source, "", custom, key):
                raise RuntimeError(f"Missing input {key}")
        output(custom, slot)
    edit.recompile_material(m)
    if not assets.save_loaded_asset(m, False):
        raise RuntimeError("Save failed " + name)


def hand_material():
    name = "M_Hand"
    path = DEST + "/" + name
    m = assets.load_asset(path) if assets.does_asset_exist(path) else tools.create_asset(
        name, DEST, u.Material, u.MaterialFactoryNew())
    edit.delete_all_material_expressions(m)
    m.set_editor_property("two_sided", True)
    skin = edit.create_material_expression(m, u.MaterialExpressionTextureSample, -650, 0)
    skin.set_editor_property("texture", load_texture(ROOT.parent / "Saved/Hand.tga", "HandSkin"))
    fill = edit.create_material_expression(m, u.MaterialExpressionMultiply, -300, 160)
    fill.set_editor_property("const_b", 0.11)
    m.set_editor_property("blend_mode", u.BlendMode.BLEND_MASKED)
    m.set_editor_property("dither_opacity_mask", True)
    wrist = edit.create_material_expression(m, u.MaterialExpressionVertexColor, -300, 360)
    if not edit.connect_material_property(wrist, "A", prop.MP_OPACITY_MASK):
        raise RuntimeError("Hand wrist mask")
    if not (edit.connect_material_property(skin, "", prop.MP_BASE_COLOR)
            and edit.connect_material_expressions(skin, "", fill, "A")
            and edit.connect_material_property(fill, "", prop.MP_EMISSIVE_COLOR)):
        raise RuntimeError("Hand material connections")
    edit.recompile_material(m)
    if not assets.save_loaded_asset(m, False):
        raise RuntimeError("Hand material save")


hand_material()
material("M_Highlands", "land")
material("M_Lagoon", "ocean")
material("M_Grove", "props")
material("M_Land1Trees", "trees")
u.log("EDEN_MATERIALS_READY")
