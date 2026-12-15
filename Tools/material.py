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
# Vertex RGB carries paint. Alpha controls roughness for each material.
car_target=path+'/M_ApexBody'
if not unreal.EditorAssetLibrary.does_asset_exist(car_target):
    tools=unreal.AssetToolsHelpers.get_asset_tools()
    body=tools.create_asset('M_ApexBody',path,unreal.Material,unreal.MaterialFactoryNew())
    if not body:
        raise RuntimeError('Could not create vehicle material')
    body.set_editor_property('two_sided',True)
    body.set_editor_property('shading_model',unreal.MaterialShadingModel.MSM_DEFAULT_LIT)
    lib=unreal.MaterialEditingLibrary
    vertex=lib.create_material_expression(body,unreal.MaterialExpressionVertexColor,-420,0)
    if not lib.connect_material_property(vertex,'',unreal.MaterialProperty.MP_BASE_COLOR):
        raise RuntimeError('Vehicle base color connection failed')
    if not lib.connect_material_property(vertex,'A',unreal.MaterialProperty.MP_ROUGHNESS):
        raise RuntimeError('Vehicle roughness connection failed')
    # A small ambient component preserves the shape in unlit sections of the entry map.
    ambient=lib.create_material_expression(body,unreal.MaterialExpressionMultiply,-230,260)
    ambient.set_editor_property('const_b',0.23)
    if not lib.connect_material_expressions(vertex,'',ambient,'A'):
        raise RuntimeError('Vehicle ambient input failed')
    if not lib.connect_material_property(ambient,'',unreal.MaterialProperty.MP_EMISSIVE_COLOR):
        raise RuntimeError('Vehicle ambient connection failed')
    lib.recompile_material(body)
    if not unreal.EditorAssetLibrary.save_loaded_asset(body,False):
        raise RuntimeError('Cannot save vehicle material')
unreal.log('APEX track and vehicle materials are ready.')
