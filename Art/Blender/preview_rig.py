from clay import *
def rigged(r,PARTS,ALL,name):
    pos={}; out=[]; head=.5
    for p in r['parts']:
        b=pos.get(p['par'],(0,0,0)); q=tuple(b[i]+p['p'][i] for i in range(3)); pos[p['n']]=q; o=PARTS.get(p['m']) or ALL[p['m']](); k=o.build(); k.location=q; k.scale=[p.get('s',1)]*3; out.append(k)
        if p.get('flip'): k.scale[1]*=-1
        if p['n']=='Head': head=q[2]+.2
        if p.get('tint'):
            ca=k.data.color_attributes[0]; a=np.empty(len(ca.data)*4,np.float32); ca.data.foreach_get('color',a); a=a.reshape(-1,4); a[:,:3]*=rgb(p['tint']); ca.data.foreach_set('color',a.ravel())
    return out,head
