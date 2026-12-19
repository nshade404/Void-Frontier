import unreal, json, math, os, traceback
SRC = os.path.join(unreal.Paths.project_dir(), "Saved", "Import", "HexMap")
TEX_DIR, MAT_DIR, MI_DIR = "/Game/Art/HexMap", "/Game/Materials", "/Game/Materials/HexMap"
LEVEL = "/Game/Maps/L_SystemMap"
S = 180.0                       # hex outer radius (world units)
PLANE = 2 * S / 100.0           # BasicShapes/Plane is 100x100
at = unreal.AssetToolsHelpers.get_asset_tools()
eal, mel = unreal.EditorAssetLibrary, unreal.MaterialEditingLibrary

def setp(o, prop, v):
    try: o.set_editor_property(prop, v)
    except Exception: unreal.log_warning("VF_NOPROP " + prop)

def import_tex(name, group):
    t = unreal.AssetImportTask()
    t.filename = os.path.join(SRC, name + ".png"); t.destination_path = TEX_DIR
    t.automated = True; t.replace_existing = True; t.save = False
    at.import_asset_tasks([t])
    tex = unreal.load_asset(f"{TEX_DIR}/{name}")
    tex.set_editor_property("lod_group", group)
    tex.set_editor_property("never_stream", True)
    eal.save_loaded_asset(tex)
    return tex

def sprite_material():
    p = f"{MAT_DIR}/M_HexSprite"
    if eal.does_asset_exist(p): eal.delete_asset(p)
    m = at.create_asset("M_HexSprite", MAT_DIR, unreal.Material, unreal.MaterialFactoryNew())
    m.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
    m.set_editor_property("blend_mode", unreal.BlendMode.BLEND_TRANSLUCENT)
    ts = mel.create_material_expression(m, unreal.MaterialExpressionTextureSampleParameter2D, -400, 0)
    ts.set_editor_property("parameter_name", "SpriteTexture")
    ts.set_editor_property("texture", unreal.load_asset(f"{TEX_DIR}/T_HexFrame"))
    mel.connect_material_property(ts, "RGB", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    mel.connect_material_property(ts, "A", unreal.MaterialProperty.MP_OPACITY)
    mel.recompile_material(m); eal.save_loaded_asset(m)
    return m

def mi(name, parent, param, tex):
    p = f"{MI_DIR}/{name}"
    if eal.does_asset_exist(p): eal.delete_asset(p)
    inst = at.create_asset(name, MI_DIR, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
    mel.set_material_instance_parent(inst, parent)
    mel.set_material_instance_texture_parameter_value(inst, param, tex)
    eal.save_loaded_asset(inst)
    return inst

try:
    layout = json.load(open(os.path.join(SRC, "layout.json")))
    ui = unreal.TextureGroup.TEXTUREGROUP_UI
    star = import_tex("T_Starfield", ui)
    # no mips/compression so single-pixel stars survive at map zoom
    star.set_editor_property("mip_gen_settings", unreal.TextureMipGenSettings.TMGS_NO_MIPMAPS)
    star.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_EDITOR_ICON)
    eal.save_loaded_asset(star)
    import_tex("T_HexFrame", ui)
    import_tex("T_HexUnknown", ui)
    mat = sprite_material()
    mi_frame = mi("MI_HexFrame", mat, "SpriteTexture", unreal.load_asset(f"{TEX_DIR}/T_HexFrame"))
    mi_fog = mi("MI_HexUnknown", mat, "SpriteTexture", unreal.load_asset(f"{TEX_DIR}/T_HexUnknown"))
    mi_star = mi("MI_Starfield", mat, "SpriteTexture", star)

    les = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
    les.load_level(LEVEL)
    eas = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    for a in eas.get_all_level_actors():
        if a.get_actor_label().startswith("Hex_"): eas.destroy_actor(a)
    for a in eas.get_all_level_actors():
        if a.get_actor_label() == "NebulaBackground":
            a.set_actor_label("StarfieldBackground")
        if a.get_actor_label() == "StarfieldBackground":
            a.static_mesh_component.set_material(0, mi_star)
            a.set_actor_scale3d(unreal.Vector(62.0, 31.0, 1.0))   # 6200 x 3100 units, covers 16:9 and 5:4
            a.static_mesh_component.set_editor_property("translucency_sort_priority", -10)
            unreal.log("VF_BG loc=%s rot=%s hidden=%s" % (a.get_actor_location(), a.get_actor_rotation(), a.is_hidden_ed()))
        for cam in a.get_components_by_class(unreal.CameraComponent):
            # ortho width is the horizontal extent: 3800 fits the 3330-unit-wide map on any aspect >= 16:9 height-wise
            cam.set_editor_property("ortho_width", 3800.0)
            setp(cam, "override_aspect_ratio_axis_constraint", True)
            setp(cam, "aspect_ratio_axis_constraint", unreal.AspectRatioAxisConstraint.ASPECT_RATIO_MAINTAIN_XFOV)
            setp(cam, "update_ortho_planes", False)
            setp(cam, "use_camera_height_as_view_target", False)
    plane = unreal.load_asset("/Engine/BasicShapes/Plane")
    w, h = 1.5 * S, math.sqrt(3) * S
    span_x, span_y = w * 11, h * 6.5

    def place(label, c, r, z, inst, prio):
        x = c * w - span_x / 2
        y = r * h + (h / 2 if c % 2 else 0) - (span_y - h) / 2
        # camera looks down -Z with screen-right = +Y and screen-up = +X
        act = eas.spawn_actor_from_object(plane, unreal.Vector(-y, x, z), unreal.Rotator(roll=0, pitch=0, yaw=90))
        act.set_actor_label(label); act.set_folder_path("HexMap")
        act.set_actor_scale3d(unreal.Vector(PLANE, PLANE, 1.0))
        smc = act.static_mesh_component
        smc.set_material(0, inst)
        smc.set_collision_enabled(unreal.CollisionEnabled.NO_COLLISION)
        smc.set_editor_property("cast_shadow", False)
        smc.set_editor_property("translucency_sort_priority", prio)
        return act

    for e in layout:
        c, r = e["col"], e["row"]
        tag = f"Hex_{c:02d}_{r:02d}"
        f = place(tag, c, r, 10, mi_frame, 2)
        f.set_editor_property("tags", [unreal.Name("HexTile"), unreal.Name("Feature." + e["feature"])] + ([unreal.Name("PlayerStart")] if e.get("start") else []))
        for key, z, prio in (("nebula", 5, 1), ("body", 15, 3)):
            if key in e:
                tex = import_tex(e[key], ui)
                place(f"{tag}_{key.capitalize()}", c, r, z, mi("MI" + e[key][1:], mat, "SpriteTexture", tex), prio)
        if not e["revealed"]:
            fog = place(f"{tag}_Fog", c, r, 20, mi_fog, 4)
            fog.set_editor_property("tags", [unreal.Name("HexFog")])
    for p in ("/Game/Materials/MI_NebulaBackground", "/Game/Art/Backgrounds/T_NebulaBackground"):
        if eal.does_asset_exist(p): eal.delete_asset(p)
    unreal.log("VF_HEXES=%d" % len(layout))
    unreal.log("VF_SAVED=%s" % les.save_current_level())
except Exception:
    unreal.log_error(traceback.format_exc())
finally:
    unreal.SystemLibrary.quit_editor()
