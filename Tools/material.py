"""Run with UnrealEditor-Cmd -run=pythonscript -script=... before cooking."""
import unreal
path='/Game/ApexAssets'
target=path+'/M_ApexVertex'
if not unreal.EditorAssetLibrary.does_asset_exist(target):
    unreal.EditorAssetLibrary.make_directory(path)
    tools=unreal.AssetToolsHelpers.get_asset_tools()
    material=tools.create_asset('M_ApexVertex',path,unreal.Material,unreal.MaterialFactoryNew())
    if not material:
        raise RuntimeError("Could not create vertex material")
    material.set_editor_property('two_sided',True)
    material.set_editor_property('shading_model',unreal.MaterialShadingModel.MSM_UNLIT)
    lib=unreal.MaterialEditingLibrary
    vertex=lib.create_material_expression(material,unreal.MaterialExpressionVertexColor,-300,0)
    if not lib.connect_material_property(vertex,'',unreal.MaterialProperty.MP_EMISSIVE_COLOR):
        raise RuntimeError("Vertex color connection failed")
    lib.recompile_material(material)
    if not unreal.EditorAssetLibrary.save_loaded_asset(material,False):
        raise RuntimeError("Cannot save vertex material")
unreal.log('APEX vertex paint is ready.')
