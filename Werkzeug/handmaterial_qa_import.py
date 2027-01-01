# Generate a first-person-only material family whose texture coordinates come from
# immutable mesh vertices, not reconstructed post-camera world positions. Existing
# art materials remain untouched for world geometry and remote players.
from pathlib import Path
root=Path('D:/BuildTheEiffel/Werkzeug'); art=(root/'art_materialien.py').read_text(encoding='utf-8-sig')
ns={}; exec(compile(art[:art.index("exec(compile(src,'art_materialien_from_original','exec'))")],'<hand-material-config>','exec'),ns)
src=ns['src']; a=src.index("m=neu('M_Natur')"); b=src.index('DING='); c=src.index("m=neu('M_Matt')",b); d=src.index("m=neu('M_Stoff')",c); e=src.index("m=neu('M_Leucht')",d)
src=src[:a]+src[b:c]+src[d:e]
src=src.replace("n=n.replace('M_','M_Art_',1)","n=n.replace('M_','M_Art_Hand',1)")
old="L=ex(m,u.MaterialExpressionLocalPosition); NL=ex(m,u.MaterialExpressionTransform,transform_source_type=u.MaterialVectorCoordTransformSource.TRANSFORMSOURCE_WORLD,transform_type=u.MaterialVectorCoordTransform.TRANSFORM_INSTANCE); E.connect_material_expressions(nw,'',NL,'')"
new="""p=ex(m,u.MaterialExpressionPreSkinnedPosition); pn=ex(m,u.MaterialExpressionPreSkinnedNormal)
        L=ex(m,u.MaterialExpressionVertexInterpolator); NL=ex(m,u.MaterialExpressionVertexInterpolator)
        assert E.connect_material_expressions(p,'',L,'VS') or E.connect_material_expressions(p,'',L,'')
        assert E.connect_material_expressions(pn,'',NL,'VS') or E.connect_material_expressions(pn,'',NL,'')"""
assert old in src; src=src.replace(old,new)
# Hand-held steel uses the same authored pigments but no world-position texture projection.
src=src.replace("['Stahl','Metall'],fi,True)","['Stahl','Metall'],fi,False)")
# Ich-Sicht-Teile bekommen kaum Streulicht von Lumen: ein Hauch Eigenlicht, sonst sind Hand und Werkzeug im Schatten schwarz
assert src.count('float3(R,G,B)*E;')==1; src=src.replace('float3(R,G,B)*E;','float3(R,G,B)*(E+.09);')
old="anfarbe(m,k); zu(konst(m,.25),P.MP_SPECULAR); fertig(m)"; assert src.count(old)==1
src=src.replace(old,"anfarbe(m,k); zu(hlsl(m,'return pow(max(V.rgb,0),2.2)*.09;',F3,fi),P.MP_EMISSIVE_COLOR); zu(konst(m,.25),P.MP_SPECULAR); fertig(m)")
exec(compile(src,'handmaterial_vertex_anchored','exec'))
for n in ('Ding','Stoff','Eisen'):
    m=u.load_asset('/Game/KZ/M_Art_Hand'+n); assert m and isinstance(m,u.Material), n
    u.log('KZ_HANDMATERIAL_OK '+n)
u.log('KZ_HANDMATERIAL_COMPLETE')
