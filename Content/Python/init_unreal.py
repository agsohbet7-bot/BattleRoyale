"""Generate the cookable vertex-colour material for the runtime mesh kit."""
import unreal as ue
path = '/Game/KH/M_Field'
def prepare():
    assets = ue.EditorAssetLibrary
    if assets.does_asset_exist(path):
        return
    mat = ue.AssetToolsHelpers.get_asset_tools().create_asset('M_Field','/Game/KH',ue.Material,ue.MaterialFactoryNew())
    if not mat:
        raise RuntimeError('Cannot create ' + path)
    mat.set_editor_property("two_sided", True)
    editor = ue.MaterialEditingLibrary
    rgb = editor.create_material_expression(mat, ue.MaterialExpressionVertexColor,-430,0)
    if not editor.connect_material_property(rgb,'',ue.MaterialProperty.MP_BASE_COLOR):
        raise RuntimeError('Material wiring failed')
    editor.recompile_material(mat)
    if not assets.save_loaded_asset(mat,False):
        raise RuntimeError('Material was not saved')
prepare()
