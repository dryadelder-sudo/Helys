#!/usr/bin/env python3
"""Lossless topology import of the three supplied Helys GLBs into CPU HWM2.
Only uniform normalization and coordinate-axis conversion; no remeshing."""
import hashlib, json, pathlib, re, struct, sys, zipfile

ROOT = pathlib.Path(__file__).resolve().parents[2]
DEST = ROOT / 'assets/two_fronts/models'
SOURCES = [('helys_revolver_v5.glb','energy-revolver',0),('helys_sniper_v3.glb','energy-sniper',1),('helys_gatling_v2.glb','energy-gatling',2)]

def convert(blob, family):
    magic,version,length,jlen,jtype = struct.unpack_from('<5I',blob)
    assert (magic,version,length,jtype)==(0x46546c67,2,len(blob),0x4e4f534a)
    doc=json.loads(blob[20:20+jlen])
    blen,btype=struct.unpack_from('<2I',blob,20+jlen)
    assert btype==0x004e4942
    binary=blob[28+jlen:28+jlen+blen]
    def accessor(index):
        a=doc['accessors'][index]; bv=doc['bufferViews'][a['bufferView']]
        assert 'sparse' not in a and bv['buffer']==0
        fmt={5126:'f',5125:'I',5123:'H',5121:'B'}[a['componentType']]
        n={'SCALAR':1,'VEC3':3}[a['type']]
        s=struct.Struct('<'+fmt*n); start=bv.get('byteOffset',0)+a.get('byteOffset',0)
        return [s.unpack_from(binary,start+i*bv.get('byteStride',s.size)) for i in range(a['count'])]
    meshes={}
    for node in doc['nodes']:
        assert not any(k in node for k in ('matrix','translation','rotation','scale')), node
        if 'mesh' not in node: continue
        name=node['name']; assert name not in meshes
        mesh=doc['meshes'][node['mesh']]
        assert len(mesh['primitives'])==1
        p=mesh['primitives'][0]; assert p.get('mode',4)==4
        vertices=accessor(p['attributes']['POSITION']); indices=[i[0] for i in accessor(p['indices'])]
        assert len(indices)%3==0 and max(indices)<len(vertices)
        role={'Graphite':0,'Ceramic':1,'Plasma':2}[doc['materials'][p['material']]['name']]
        meshes[name]=(vertices,indices,role)
    assert all('orb'+str(i) in meshes for i in range(6))
    assert sum(n.startswith('orb') for n in meshes)==6
    assert 'grip' in meshes and 'trigger0' in meshes and 'guard0' in meshes
    max_abs=max(abs(v) for verts,_,_ in meshes.values() for p in verts for v in p)
    # Keep hand placement close to the legacy normalized forward size.
    scale=1.0/max_abs
    def transform(p): return (-p[1]*scale,p[0]*scale,p[2]*scale)
    def center(name,front=False):
        verts=meshes[name][0]
        lo=[min(p[i] for p in verts) for i in range(3)]
        hi=[max(p[i] for p in verts) for i in range(3)]
        return tuple(hi[i] if front and i==0 else (lo[i]+hi[i])/2 for i in range(3))
    orbs=[center('orb'+str(i)) for i in range(6)]
    pivot=tuple(sum(p[i] for p in orbs)/6 for i in range(3))
    muzzles=[center('tip'+str(i),True) for i in range(6)] if family==2 else [center('muzzle',True)]*6
    muzzle=tuple(sum(p[i] for p in muzzles)/6 for i in range(3))
    # Fixed named attachment slots: chamber pivot, muzzle, six barrel
    # muzzles, six orb centers, grip, trigger, optic, barrel pivot.
    attachments=[pivot,muzzle,*muzzles,*orbs,center('grip'),center('trigger0'),center('optic') if 'optic' in meshes else pivot,(0,0,0) if family==2 else pivot]
    faces=bytearray(); count=0
    for name,(verts,indices,role) in meshes.items():
        rotor=(family in (0,2) and name.startswith('orb')) or (family==2 and (re.fullmatch(r'(barrel|tip)\d',name) or name=='rotor collar'))
        flags=role | (4 if rotor else 0)
        for i in range(0,len(indices),3):
            faces+=struct.pack('<B9f',flags,*(x for j in indices[i:i+3] for x in transform(verts[j])))
            count+=1
    data=b'HWM2'+struct.pack('<I',count)+b''.join(struct.pack('<3f',*transform(p)) for p in attachments)+faces
    return data,{'triangles':count,'nodes':len(meshes),'source_sha256':hashlib.sha256(blob).hexdigest(),'runtime_sha256':hashlib.sha256(data).hexdigest(),'source_scale':scale,'attachments':['chamber_pivot','muzzle',*[f'barrel_muzzle_{i}' for i in range(6)],*[f'orb_{i}' for i in range(6)],'grip','trigger','optic','barrel_pivot']}

if __name__=='__main__':
    archive=zipfile.ZipFile(sys.argv[1]) if len(sys.argv)>1 else None
    manifest={}
    for src,target,family in SOURCES:
        blob=archive.read(src) if archive else (pathlib.Path(__file__).parent/'source'/src).read_bytes()
        data,info=convert(blob,family)
        (DEST/(target+'.hwm')).write_bytes(data)
        manifest[src]=info
    if archive: archive.close()
    (DEST/'energy-models.json').write_text(json.dumps(manifest,indent=2)+'\n')
    print(json.dumps(manifest,indent=2))
