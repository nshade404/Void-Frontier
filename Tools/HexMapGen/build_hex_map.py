# Imports the generated art and sets up L_SystemMap with a HexMapActor that builds a new random map on every Play.
# Run with the editor closed: UnrealEditor-Cmd.exe VoidFrontier.uproject -ExecutePythonScript="<abs path to this file>"
import unreal, glob, os, traceback
SRC = os.path.join(unreal.Paths.project_dir(), "Saved", "Import", "HexMap")
TEX_DIR, MAT_DIR, MI_DIR = "/Game/Art/HexMap", "/Game/Materials", "/Game/Materials/HexMap"
LEVEL = "/Game/Maps/L_SystemMap"
POOLS = {"Station": "station_textures", "Nebula": "nebula_textures", "AsteroidBelt": "asteroid_belt_textures",
         "Planet": "planet_textures", "Star": "star_textures", "BlackHole": "black_hole_textures", "IonStar": "ion_star_textures"}
at = unreal.AssetToolsHelpers.get_asset_tools()
eal, mel = unreal.EditorAssetLibrary, unreal.MaterialEditingLibrary

def setp(o, prop, v):
    try: o.set_editor_property(prop, v)
    except Exception: unreal.log_warning("VF_NOPROP " + prop)

def import_tex(name):
    t = unreal.AssetImportTask()
    t.filename = os.path.join(SRC, name + ".png"); t.destination_path = TEX_DIR
    t.automated = True; t.replace_existing = True; t.save = False
    at.import_asset_tasks([t])
    tex = unreal.load_asset(f"{TEX_DIR}/{name}")
    tex.set_editor_property("lod_group", unreal.TextureGroup.TEXTUREGROUP_UI)
    tex.set_editor_property("never_stream", True)
    eal.save_loaded_asset(tex)
    return tex

def sprite_material(default_tex):
    p = f"{MAT_DIR}/M_HexSprite"
    if eal.does_asset_exist(p): eal.delete_asset(p)
    m = at.create_asset("M_HexSprite", MAT_DIR, unreal.Material, unreal.MaterialFactoryNew())
    m.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
    m.set_editor_property("blend_mode", unreal.BlendMode.BLEND_TRANSLUCENT)
    ts = mel.create_material_expression(m, unreal.MaterialExpressionTextureSampleParameter2D, -500, 0)
    ts.set_editor_property("parameter_name", "SpriteTexture")
    ts.set_editor_property("texture", default_tex)
    tint = mel.create_material_expression(m, unreal.MaterialExpressionVectorParameter, -500, 250)
    tint.set_editor_property("parameter_name", "Tint")
    tint.set_editor_property("default_value", unreal.LinearColor(1, 1, 1, 1))
    mul = mel.create_material_expression(m, unreal.MaterialExpressionMultiply, -200, 0)
    mel.connect_material_expressions(ts, "RGB", mul, "A")
    mel.connect_material_expressions(tint, "RGB", mul, "B")
    mel.connect_material_property(mul, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    mel.connect_material_property(ts, "A", unreal.MaterialProperty.MP_OPACITY)
    mel.recompile_material(m); eal.save_loaded_asset(m)
    return m

try:
    for d in (TEX_DIR, MI_DIR):
        if eal.does_directory_exist(d): eal.delete_directory(d)
    if eal.does_asset_exist("/Game/Blueprints/BP_SystemMapGameMode"): eal.delete_asset("/Game/Blueprints/BP_SystemMapGameMode")

    star = import_tex("T_Starfield")
    # no mips/compression so single-pixel stars survive at map zoom
    star.set_editor_property("mip_gen_settings", unreal.TextureMipGenSettings.TMGS_NO_MIPMAPS)
    star.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_EDITOR_ICON)
    eal.save_loaded_asset(star)
    frame, unknown, ship = import_tex("T_HexFrame"), import_tex("T_HexUnknown"), import_tex("T_PlayerShip")
    mat = sprite_material(frame)
    mi_star = at.create_asset("MI_Starfield", MI_DIR, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
    mel.set_material_instance_parent(mi_star, mat)
    mel.set_material_instance_texture_parameter_value(mi_star, "SpriteTexture", star)
    eal.save_loaded_asset(mi_star)
    pools = {}
    for kind in POOLS:
        names = sorted(os.path.splitext(os.path.basename(f))[0] for f in glob.glob(os.path.join(SRC, f"T_{kind}_[0-9][0-9].png")))
        pools[kind] = [import_tex(n) for n in names]

    les = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
    les.load_level(LEVEL)
    eas = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    for a in eas.get_all_level_actors():
        label = a.get_actor_label()
        if label.startswith("Hex_") or isinstance(a, unreal.HexMapActor): eas.destroy_actor(a); continue
        if label == "StarfieldBackground":
            a.static_mesh_component.set_material(0, mi_star)
            a.static_mesh_component.set_editor_property("translucency_sort_priority", -10)

    hm = eas.spawn_actor_from_class(unreal.HexMapActor, unreal.Vector(0, 0, 0))
    hm.set_actor_label("HexMap")
    hm.set_editor_property("sprite_material", mat)
    hm.set_editor_property("frame_texture", frame)
    hm.set_editor_property("unknown_texture", unknown)
    hm.set_editor_property("ship_texture", ship)
    for kind, prop in POOLS.items():
        hm.set_editor_property(prop, pools[kind])

    world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
    world.get_world_settings().set_editor_property("default_game_mode", unreal.VoidFrontierGameMode.static_class())
    unreal.log("VF_POOLS " + " ".join(f"{k}={len(v)}" for k, v in pools.items()))
    unreal.log("VF_SAVED=%s" % les.save_current_level())
except Exception:
    unreal.log_error(traceback.format_exc())
finally:
    unreal.SystemLibrary.quit_editor()
