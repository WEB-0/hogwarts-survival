import re,json
from pathlib import Path
def lines(name,a,b=999):
 return '\n'.join(Path('src/'+name+'.metal').read_text().splitlines()[a-1:b])+'\n'
def gl(t):
 t=re.sub(r'\b(?:float|half)([234])',r'vec\1',t)
 t=t.replace('half(','float(').replace('int3','ivec3').replace('atan2','atan').replace('rsqrt','inversesqrt').replace('discard_fragment()','discard').replace('texture2d_array<float>','sampler2DArray').replace('texture2d<float>','sampler2D')
 t=re.sub(r'(sky|film|reflected|mirror)\.sample\(\w+,(.*?),level\((.*?)\)\)\.rgb',lambda m:'(textureLod('+m[1]+','+m[2]+','+m[3]+').rgb'+('*1.31' if m[1]=='sky' else '')+')',t)
 t=re.sub(r'(img|bumps)\.sample\(materialS,(.*?),([a-zA-Z0-9?:=]+)\)',r'texture(\1,vec3(\2,float(\3)))',t)
 t=re.sub(r'lights\[(.*?)\]',r'fetchLight(\1)',t)
 t=t.replace('uint layer=','int layer=').replace(':m==62?.244:.218',':vec2(m==62?.244:.218)').replace('j*1.21','float(j)*1.21').replace('vec3 bloom=0.;','vec3 bloom=vec3(0.);')
 t=t.replace('v.clip.xy','gl_FragCoord.xy').replace('float2(gid)','gl_FragCoord.xy').replace('vec2(gid)','gl_FragCoord.xy').replace('s.impact.y,-s.impact.z','s.impact.y,s.impact.z')
 t=t.replace('mix(a,b,.136)','mix(a,b,reflectOn?.136:.91)').replace('color+=mirror*intensity','color+=mirror*float(reflectOn)*intensity')
 return t.replace("6.*k,abs", "6.*float(k),abs")
common=re.sub(r'constexpr sampler.*\n','',lines('loch',12))
sky=lines('sky',10)
duel=lines('duel',34,40)+'''vec4 surface(ObjectIn v){\n'''+lines('duel',97,472)
hart='vec4 spirit(ObjectIn v){\n'+lines('duel',43,94)
post='void main(){vec2 uv=gl_FragCoord.xy/s.screen.zw;\n'+lines('duel',515,549)+'pixel=vec4(col,1.);}'
data={k:gl(v) for k,v in dict(common=common,sky=sky,duel=duel,hart=hart,post=post).items()}
Path('public/material.js').write_text('export const metal='+json.dumps(data,ensure_ascii=False)+';\n')
