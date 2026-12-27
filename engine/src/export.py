"""Write study meshes and the animated silver stag from the exact runtime vertex buffers. Requires NumPy."""
import numpy as np
import json, pathlib, struct, sys
out=pathlib.Path(sys.argv[1])
def stag(asset,store):
    v=np.fromfile('bin/stag.vertices','<f4').reshape(-1,16)
    faces=np.fromfile('bin/stag.triangles','<u4').reshape(-1,3)
    motion=np.fromfile('bin/stag.motion','<f4').reshape(-1,18,9)
    assert np.isfinite(motion).all() and np.isfinite(v).all()
    xyz=v[:,[0,2,1]].copy()
    xyz[:,2]*=-1
    n=v[:,[4,6,5]].copy()
    n[:,2]*=-1
    n/=np.maximum(1e-7,np.linalg.norm(n,axis=1)[:,None])
    j=v[:,8:12].astype('<u2')
    w=v[:,12:16].clip(0,1)
    w/=w.sum(axis=1,keepdims=True)
    j[w==0]=0
    assert j.max()<18 and np.allclose(w.sum(axis=1),1.)
    part=v[:,3].astype(int)
    palette=np.array([[.52,.74,.94],[.77,.89,1.],[.19,.33,.45],[.018,.04,.065],
                      [.71,.96,1.],[1.,1.,1.],[.22,.39,.54],[.52,.74,.91]],dtype='<f4')
    # Remove zero-area triangles at the poles, and orient for glTF's CCW front faces.
    a,b,c=xyz[faces].transpose(1,0,2)
    normal=np.cross(b-a,c-a)
    flip=(n[faces].sum(axis=1)*normal).sum(axis=1)<0
    faces[flip]=faces[flip,::-1]
    faces=faces[np.linalg.norm(normal,axis=1)>1e-10]
    for ident,(label,ids,glow) in enumerate([
        ('Silver coat',[0,7],[.064,.12,.185]),('Ivory crown',[1],[.21,.32,.44]),
        ('Velvet and hooves',[2,3,6],[.004,.012,.018]),('Eyes',[4,5],[.44,.89,1.])]):
        subset=faces[np.isin(part[faces[:,0]],ids)]
        rows,tri=np.unique(subset,return_inverse=True)
        att={'POSITION':store(xyz[rows],'VEC3'),'NORMAL':store(n[rows],'VEC3'),
             'COLOR_0':store(palette[part[rows]],'VEC3'),'JOINTS_0':store(j[rows],'VEC4',5123),
             'WEIGHTS_0':store(w[rows],'VEC4')}
        asset['meshes'][0]['primitives'].append(dict(attributes=att,material=ident,
             indices=store(tri.flatten().astype('<u4'),'SCALAR',5125)))
        asset['materials'].append(dict(name=label,emissiveFactor=glow,doubleSided=True,
             pbrMetallicRoughness=dict(metallicFactor=.21,roughnessFactor=.41)))
    asset['nodes'][0]['skin']=0
    asset['scenes'][0]['nodes'].append(1)
    names=['Body','Neck']+[leg+' '+joint for leg in ['Hind R','Hind L','Fore R','Fore L']
                             for joint in ('Upper','Lower','Cannon','Pastern')]
    ibm=np.repeat(np.eye(4,dtype='<f4')[None],18,axis=0)
    ibm[:,3,:3]=-motion[0,:,1:4] # column-major translation
    asset['skins']=[dict(name='Stag',skeleton=1,joints=list(range(1,19)),inverseBindMatrices=store(ibm,'MAT4'))]
    keys=store(motion[:,0,0],'SCALAR')
    asset['accessors'][keys].update(min=[0.],max=[float(motion[-1,0,0])])
    anim=dict(name='Gallop',channels=[],samplers=[])
    asset['animations']=[anim]
    for i,name in enumerate(names):
        track=motion[:,i,:]
        translation=track[:,4:7]
        z,y=track[:,7]/2,track[:,8]/2
        rotation=np.column_stack([np.sin(y)*np.sin(z),np.sin(y)*np.cos(z),
                                    np.cos(y)*np.sin(z),np.cos(y)*np.cos(z)])
        node=dict(name=name,translation=translation[0].tolist(),rotation=rotation[0].tolist())
        if i==0:node['children']=list(range(2,19))
        asset['nodes'].append(node)
        for path,data,kind in [('translation',translation,'VEC3'),('rotation',rotation,'VEC4')]:
            if np.max(np.abs(data-data[0]))<1e-6:continue
            data=data.copy()
            data[-1]=data[0]
            anim['channels'].append(dict(sampler=len(anim['samplers']),target=dict(node=i+1,path=path)))
            anim['samplers'].append(dict(input=keys,output=store(data,kind),interpolation='LINEAR'))


def encode(name,path,scale):
    src=np.empty((0,3,12)) if path=='stag' else np.fromfile('bin/'+path+'.mesh','<f4').reshape(-1,3,12)
    assert np.isfinite(src).all()
    asset={'asset':{'version':'2.0','generator':'Moonward | C++ surface nets and parametric cloth'},'scenes':[{'nodes':[0]}],'scene':0,'nodes':[{'name':name,'mesh':0}],'materials':[],'meshes':[{'primitives':[]}],'accessors':[],'bufferViews':[]}
    buf=bytearray()
    def store(a,kind,ctype=5126):
        index=len(asset['accessors'])
        asset['bufferViews'].append(dict(buffer=0,byteOffset=len(buf),byteLength=a.nbytes))
        buf.extend(a.tobytes())
        acc=dict(bufferView=index,componentType=ctype,count=len(a),type=kind)
        if kind=='VEC3':
            acc['min']=a.min(axis=0).tolist()
            acc['max']=a.max(axis=0).tolist()
        asset['accessors'].append(acc)
        return index
    if path=='stag':stag(asset,store)
    for m in np.unique(src[:,0,3]).astype(int):
        data=src[src[:,0,3]==m].reshape(-1,12)
        data,ids=np.unique(data,axis=0,return_inverse=True)
        points=data[:,[0,2,1]]*scale;points[:,2]*=-1
        n=data[:,[4,6,5]].copy();n[:,2]*=-1
        mag=np.linalg.norm(n,axis=-1);n[mag<1e-6]=[0,1,0];n/=np.linalg.norm(n,axis=-1)[:,None]
        faces=ids.reshape(-1,3).astype('<u4')
        a,b,c=points[faces].transpose(1,0,2)
        cross=np.cross(b-a,c-a)
        faces[(n[faces].sum(axis=1)*cross).sum(axis=1)<0]=faces[(n[faces].sum(axis=1)*cross).sum(axis=1)<0][:,::-1]
        faces=faces[np.linalg.norm(cross,axis=1)>1e-11]
        primitive=dict(attributes={'POSITION':store(points,'VEC3'),'NORMAL':store(n,'VEC3'),'COLOR_0':store(np.clip(data[:,8:11],0,1),'VEC3')},material=len(asset['materials']),indices=store(faces.flatten(),'SCALAR',5125))
        material=dict(name=['','Floor','Stone','Antique brass','Turquoise','Black robe and crimson lining','Sewn leather','Veil and mantle','Hands','Wand light','Glass','Flame','Black walnut','Shadow','Nimbus rosewood and willow','Engraved brass'][m],doubleSided=True,pbrMetallicRoughness=dict(metallicFactor=.74 if m in [3,15] else 0,roughnessFactor=.29 if m in [3,4,12,14,15] else .69))
        if m==9:material['emissiveFactor']=[.17,.85,1.]
        asset['materials'].append(material);asset['meshes'][0]['primitives'].append(primitive)
    for chunk in asset['meshes'][0]['primitives']:
        for idx in chunk['attributes'].values():
            asset['bufferViews'][asset['accessors'][idx]['bufferView']]['target']=34962
        asset['bufferViews'][asset['accessors'][chunk['indices']]['bufferView']]['target']=34963
    asset['buffers']=[{'byteLength':len(buf)}]
    meta=json.dumps(asset,separators=(',',':')).encode();meta+=b' '*(-len(meta)%4)
    blob=struct.pack('<4s4I',b'glTF',2,len(meta)+len(buf)+28,len(meta),0x4E4F534A)+meta+struct.pack('<II',len(buf),0x004E4942)+buf
    (out/(name+'.glb')).write_bytes(blob)
    print(name,len(blob))
encode('Dementor','dementor',1.)
encode('Wand-and-Glove','grip',.001)

encode('Nimbus-2000','nimbus',1.)

encode('Silver-Stag','stag',1.)
