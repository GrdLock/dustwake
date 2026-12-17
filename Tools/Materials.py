"""Run with Unreal's PythonScript commandlet in the target project."""
import unreal as u
from pathlib import Path
maps=Path(__file__).resolve().parent/'Maps'
lib=u.EditorAssetLibrary
ed=u.MaterialEditingLibrary
tools=u.AssetToolsHelpers.get_asset_tools()
folder='/Game/Surfaces'
lib.make_directory(folder)
def texture(name):
    path=folder+'/T_'+name
    if not lib.does_asset_exist(path):
        task=u.AssetImportTask()
        for key,val in dict(filename=str(maps/('T_'+name+'.png' if (maps/('T_'+name+'.png')).exists() else name+'.png')),destination_path=folder,destination_name='T_'+name,automated=True,replace_existing=True,save=True).items():
            task.set_editor_property(key,val)
        tools.import_asset_tasks([task])
        names=task.get_editor_property('imported_object_paths')
        if not names: raise RuntimeError('Import failed '+name)
        tex=lib.load_asset(names[0])
    else: tex=lib.load_asset(path)
    if name.endswith('N'):
        tex.set_editor_property('compression_settings',u.TextureCompressionSettings.TC_NORMALMAP)
        tex.set_editor_property('srgb',False)
    else:
        tex.set_editor_property('compression_settings',u.TextureCompressionSettings.TC_DEFAULT)
        tex.set_editor_property('srgb',True)
    lib.save_loaded_asset(tex,False)
    return tex
def make(i,style,metal,rough,glow):
    name='M_DW'+str(i)
    path=folder+'/'+name
    if lib.does_asset_exist(path): return
    mat=tools.create_asset(name,folder,u.Material,u.MaterialFactoryNew())
    mat.set_editor_property('two_sided',True)
    def node(cls,x,y,**props):
        n=ed.create_material_expression(mat,cls,x,y)
        for k,v in props.items(): n.set_editor_property(k,v)
        return n
    def link(n,prop):
        if not ed.connect_material_property(n,'',getattr(u.MaterialProperty,'MP_'+prop)):raise RuntimeError('Material input '+prop)
    def product(a,b,y):
        m=node(u.MaterialExpressionMultiply,-320,y)
        ed.connect_material_expressions(a,'',m,'A')
        ed.connect_material_expressions(b,'',m,'B')
        return m
    def const(v,y):return node(u.MaterialExpressionConstant,-500,y,r=float(v))
    vc=node(u.MaterialExpressionVertexColor,-900,0)
    if i in (8,9):
        mat.set_editor_property('blend_mode',u.BlendMode.BLEND_ADDITIVE if i==9 else u.BlendMode.BLEND_TRANSLUCENT)
        mat.set_editor_property('shading_model',u.MaterialShadingModel.MSM_UNLIT)
        tex=node(u.MaterialExpressionTextureSample,-700,200,texture=texture('Plume'),sampler_type=u.MaterialSamplerType.SAMPLERTYPE_COLOR)
        alpha=node(u.MaterialExpressionScalarParameter,-700,470,parameter_name='Fade',default_value=.8)
        link(product(tex,alpha,310),'OPACITY')
        link(product(vc,const(11.0 if i==9 else 1.25,-170),10),'EMISSIVE_COLOR')
    elif glow:
        mat.set_editor_property('shading_model',u.MaterialShadingModel.MSM_UNLIT)
        link(product(vc,const(glow,-160),0),'EMISSIVE_COLOR')
    else:
        if style:
            tex=node(u.MaterialExpressionTextureSample,-800,190,texture=texture(style))
            link(product(vc,tex,15),'BASE_COLOR')
            normal=node(u.MaterialExpressionTextureSample,-330,470,texture=texture(style+'N'),sampler_type=u.MaterialSamplerType.SAMPLERTYPE_NORMAL)
            link(normal,'NORMAL')
        else:link(vc,'BASE_COLOR')
        link(const(rough,300),'ROUGHNESS')
        link(const(metal,187),'METALLIC')
    ed.layout_material_expressions(mat)
    ed.recompile_material(mat)
    lib.save_loaded_asset(mat,False)
for i,values in enumerate([('Enamel',.19,.47,0),('Dune',0,.94,0),('Mesa',0,.84,0),('Alloy',.79,.31,0),('Enamel',.35,.23,0),(None,.65,.095,0),(None,0,0,5),(None,0,0,24),(None,0,0,0)]):
    make(i,*values)
make(9,None,0,0,0)
u.log('DUSTWAKE_SURFACES_READY')
