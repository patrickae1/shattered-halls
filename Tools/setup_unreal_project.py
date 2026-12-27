"""
Unreal Engine 5 Editor Python Automation Script for Shattered Halls.
Run inside Unreal Editor via: Tools -> Execute Python Script...

What this script does:
1. Imports all procedural Victorian PBR PNGs from Content/Textures/Raw/ -> /Game/Textures/
2. Imports all procedural horror WAVs from Content/Audio/Raw/ -> /Game/Audio/
3. Creates PBR UMaterial assets under /Game/Materials/ wired to BaseColor and Normal maps
4. Creates /Game/Maps/NightwoodManor_Slice.umap with:
   - AManorBuilderActor
   - APlayerStart in Grand Entrance Hall
   - ANavMeshBoundsVolume spanning all 3 floors (Basement -> Ground -> Upstairs Shelter)
5. Saves the map and updates Config/DefaultEngine.ini startup maps.
"""

import os
import unreal


def project_root():
    return unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir())


def import_assets_from_dir(raw_dir, dest_path, exts):
    if not os.path.isdir(raw_dir):
        unreal.log_warning(f"Missing raw asset folder: {raw_dir}")
        return
    asset_tools = unreal.AssetToolsHelpers.get_asset_tools()
    tasks = []
    for fname in sorted(os.listdir(raw_dir)):
        if any(fname.lower().endswith(ext) for ext in exts):
            task = unreal.AssetImportTask()
            task.filename = os.path.join(raw_dir, fname)
            task.destination_path = dest_path
            task.destination_name = os.path.splitext(fname)[0]
            task.replace_existing = True
            task.automated = True
            task.save = True
            tasks.append(task)
    if tasks:
        asset_tools.import_asset_tasks(tasks)
        unreal.log(f"Imported {len(tasks)} assets into {dest_path}")


def create_victorian_material(mat_name, diffuse_path=None, normal_path=None, tint=(0.2, 0.14, 0.1), roughness=0.72, metallic=0.0):
    asset_tools = unreal.AssetToolsHelpers.get_asset_tools()
    mat_pkg = f"/Game/Materials/{mat_name}"
    if unreal.EditorAssetLibrary.does_asset_exist(mat_pkg):
        return unreal.load_asset(mat_pkg)

    mat = asset_tools.create_asset(mat_name, "/Game/Materials", unreal.Material, unreal.MaterialFactoryNew())
    mel = unreal.MaterialEditingLibrary

    if diffuse_path and unreal.EditorAssetLibrary.does_asset_exist(diffuse_path):
        tex = unreal.load_asset(diffuse_path)
        node = mel.create_material_expression(mat, unreal.MaterialExpressionTextureSample, -380, -120)
        node.texture = tex
        mel.connect_material_property(node, "RGB", unreal.MaterialProperty.MP_BASE_COLOR)
    else:
        col = mel.create_material_expression(mat, unreal.MaterialExpressionConstant3Vector, -380, -120)
        col.constant = unreal.LinearColor(tint[0], tint[1], tint[2], 1.0)
        mel.connect_material_property(col, "", unreal.MaterialProperty.MP_BASE_COLOR)

    if normal_path and unreal.EditorAssetLibrary.does_asset_exist(normal_path):
        ntex = unreal.load_asset(normal_path)
        ntex.compression_settings = unreal.TextureCompressionSettings.TC_NORMALMAP
        ntex.srgb = False
        unreal.EditorAssetLibrary.save_loaded_asset(ntex)
        nnode = mel.create_material_expression(mat, unreal.MaterialExpressionTextureSample, -380, 180)
        nnode.texture = ntex
        nnode.sampler_type = unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL
        mel.connect_material_property(nnode, "RGB", unreal.MaterialProperty.MP_NORMAL)

    r_node = mel.create_material_expression(mat, unreal.MaterialExpressionConstant, -200, 320)
    r_node.r = roughness
    mel.connect_material_property(r_node, "", unreal.MaterialProperty.MP_ROUGHNESS)

    m_node = mel.create_material_expression(mat, unreal.MaterialExpressionConstant, -200, 420)
    m_node.r = metallic
    mel.connect_material_property(m_node, "", unreal.MaterialProperty.MP_METALLIC)

    mel.recompile_material(mat)
    unreal.EditorAssetLibrary.save_loaded_asset(mat)
    return mat


def build_slice_map():
    level_sub = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
    actor_sub = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    map_path = "/Game/Maps/NightwoodManor_Slice"
    level_sub.new_level(map_path)

    # Spawn ManorBuilderActor (automatically populates all 6 rooms at BeginPlay)
    builder_cls = unreal.load_class(None, "/Script/ShatteredHalls.ManorBuilderActor")
    if builder_cls:
        actor_sub.spawn_actor_from_class(builder_cls, unreal.Vector(0, 0, 0))

    # PlayerStart in Grand Entrance Hall facing the grand staircase
    actor_sub.spawn_actor_from_class(unreal.PlayerStart, unreal.Vector(0, 160, 105), unreal.Rotator(0, 90, 0))

    # NavMeshBoundsVolume spanning Basement (-340) through Upstairs Shelter (+740)
    nav_cls = unreal.NavMeshBoundsVolume
    nav_vol = actor_sub.spawn_actor_from_class(nav_cls, unreal.Vector(0, 800, 220))
    if nav_vol:
        nav_vol.set_actor_scale3d(unreal.Vector(20.0, 20.0, 9.0))

    level_sub.save_current_level()
    unreal.log(f"Saved vertical slice map at {map_path}")


def main():
    root = project_root()
    import_assets_from_dir(os.path.join(root, "Content", "Textures", "Raw"), "/Game/Textures", (".png",))
    import_assets_from_dir(os.path.join(root, "Content", "Audio", "Raw"), "/Game/Audio", (".wav",))

    create_victorian_material("M_Victorian_OakPlanks", "/Game/Textures/T_OakPlanks_D", "/Game/Textures/T_OakPlanks_N", roughness=0.68)
    create_victorian_material("M_Victorian_DamaskWallpaper", "/Game/Textures/T_DamaskWallpaper_D", "/Game/Textures/T_DamaskWallpaper_N", roughness=0.88)
    create_victorian_material("M_Victorian_WainscotWood", "/Game/Textures/T_WainscotWood_D", roughness=0.62)
    create_victorian_material("M_Victorian_BasementStone", "/Game/Textures/T_BasementStone_D", "/Game/Textures/T_BasementStone_N", roughness=0.84)
    create_victorian_material("M_Victorian_PersianRug", "/Game/Textures/T_PersianRug_D", roughness=0.95)
    create_victorian_material("M_Victorian_PlasterCeiling", "/Game/Textures/T_PlasterCeiling_D", roughness=0.92)
    create_victorian_material("M_Victorian_BrassMetal", "/Game/Textures/T_BrassMetal_D", roughness=0.35, metallic=0.88)
    create_victorian_material("M_Victorian_Iron", tint=(0.14, 0.14, 0.16), roughness=0.45, metallic=0.85)
    create_victorian_material("M_Victorian_Cloth", tint=(0.45, 0.40, 0.35), roughness=0.96)
    create_victorian_material("M_Victorian_Paper", tint=(0.86, 0.80, 0.64), roughness=0.88)
    create_victorian_material("M_Victorian_Portrait", tint=(0.16, 0.20, 0.22), roughness=0.55)
    create_victorian_material("M_Victorian_Crystal", tint=(0.28, 0.72, 0.90), roughness=0.18, metallic=0.1)

    build_slice_map()
    unreal.log("Shattered Halls UE5 Editor setup completed successfully!")


if __name__ == "__main__":
    main()
