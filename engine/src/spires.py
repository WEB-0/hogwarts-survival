"""Rebuild static indexed skyline from the original Moonward orbit mesh (Z up)."""
from pathlib import Path
import numpy as np
import sys
if len(sys.argv) != 2:
    raise SystemExit('Usage: python3 src/spires.py PATH_TO_ORBIT_MESH (optional legacy import only)')
folder=Path(sys.argv[1])
p=np.fromfile(folder/'pos.bin','<f').reshape(-1,4)
tri=np.fromfile(folder/'idx.bin','<u4').reshape(-1,3)
norm=np.fromfile(folder/'norm','<u4')
mat=p[:,3]
mountain=(mat==21)
# Turn the old lake frontage west, with the peak of the grand tower behind the two doors.
u,v,h=p[:,:3].copy().T
p[:,0],p[:,1]=v+20,-u-66
# Leave space for the playable entrance facade and remove the old drone route's piers.
keep=(mat<=16)|((mat>=22)&(mat<=30))
keep &= (p[:,0]>-28.03)&(h>=-8)
p[:,2]+=9.64
p[mountain,0]=u[mountain]*.58
p[mountain,1]=v[mountain]*.58
p[mountain,2]=h[mountain]*.6+7
tri=tri[(keep|mountain)[tri].all(1)]
# The old skyline has a solid plinth behind the west gate. Its underside
# and end cap must not bisect the walkable corridor when seen from outside.
plinth = (mat == 2) & (p[:,2] < 9.6)
west = (p[:,0] <= -27.99)
crosses = np.zeros(len(tri),dtype=bool)
ys=p[tri,1]
for door in (-35.,-64.):
    crosses |= (ys.min(1)<door+3.15) & (ys.max(1)>door-3.15)
reject = plinth[tri].all(1) & west[tri].any(1) & crosses & (p[tri,2].min(1)<8.)
print('Plinth triangles removed:', reject.sum())
tri=tri[~reject]
# Reduce the distant terrain resolution and remove microscopic trim.
i,j,k=tri.T
a,b,c=p[i,:3],p[j,:3],p[k,:3]
area=np.linalg.norm(np.cross(a-b,a-c),axis=1)
tri=tri[area>.003]
distant=mountain[tri[:,0]]
backdrop=int(3*distant.sum())
tri=np.vstack((tri[distant],tri[~distant]))
used,indices=np.unique(tri,return_inverse=True)
q=p[used]
b=norm[used]
r=((b>>10)&1023)|((1022-np.minimum(1022,b&1023))<<10)|(b&0x3ff00000)
r=np.where(mountain[used],b,r)
print('archive',q.shape,tri.shape)
with open('data/spires','wb') as f:
 np.asarray([len(q),indices.size,backdrop,0],'<u4').tofile(f)
 q.astype('<f').tofile(f)
 r.astype('<u4').tofile(f)
 indices.astype('<u4').tofile(f)
