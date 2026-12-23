"""Pack the parts on 256 x 256 mm plates (10 mm margin, left corners clear) and write 3MF/STL + a preview."""
import trimesh,numpy as np,glob,os,sys
from shapely.geometry import box,Polygon
from shapely.ops import unary_union
from shapely import affinity
import matplotlib; matplotlib.use('Agg'); import matplotlib.pyplot as plt
PARTS,OUT=sys.argv[1],sys.argv[2]
SETS={'plate_A_supports_on':'00 01 03 04 05 06 07 10 11 13 14 16 23 26 28','plate_B_supports_on':'02 08 09 12 15 17 18 19 20 21 22 24 27','plate_upgrade_only':'07 08 10 11 12 16 28'}
area=box(10,10,246,246).difference(unary_union([box(0,0,40,40),box(0,216,40,256)]))
def shadow(m):
    p=m.vertices[m.faces][:,:,:2]; u,v=p[:,1]-p[:,0],p[:,2]-p[:,0]; a=u[:,0]*v[:,1]-u[:,1]*v[:,0] 
    return unary_union([Polygon(t).buffer(.05) for t in p[a>.02]]).simplify(.2)
def run(name):
    keys=SETS[name].split(); items=[]
    for k in keys:
        f=glob.glob(f'{PARTS}/{k}_*.stl')[0]; m=trimesh.load(f); s=shadow(m); items.append((os.path.basename(f)[:-4],m,s))
    items.sort(key=lambda i:-i[2].convex_hull.area); placed=[]; sc=trimesh.Scene(); fig,ax=plt.subplots(figsize=(8,8)); gap=5 if 'B' in name else 6
    for n,m,s in items:
        best=None
        for ang in (range(0,360,30) if len(placed) else [0]):
            r=affinity.rotate(s,ang,origin=(0,0)); b=r.bounds; r=affinity.translate(r,-b[0],-b[1]); big=r.buffer(gap); w,h=b[2]-b[0],b[3]-b[1]
            occ=unary_union([q for q in placed]) if placed else Polygon()
            for y in np.arange(10,246-h,6):
                if best and y+h*.3>best[0]: break
                hit=False
                for x in np.arange(10,246-w,6):
                    if area.covers(affinity.translate(box(*r.bounds),x,y)) or area.covers(affinity.translate(r,x,y)):
                        if not affinity.translate(big,x,y).intersects(occ): best=min(best,(y+h*.3+x*.01,ang,x-b[0],y-b[1],affinity.translate(r,x,y))) if best else (y+h*.3+x*.01,ang,x-b[0],y-b[1],affinity.translate(r,x,y)); hit=True; break
                if hit: break
        if not best: print(name,'NO ROOM',n); return
        placed.append(best[4]); T=trimesh.transformations.rotation_matrix(np.radians(best[1]),[0,0,1]); T[0,3],T[1,3]=best[2],best[3]
        m.apply_transform(T); m.apply_translation([0,0,-m.bounds[0][2]]); sc.add_geometry(m,geom_name=n,node_name=n)
        for g in getattr(best[4],'geoms',[best[4]]): ax.fill(*g.exterior.xy,alpha=.75); [ax.fill(*i.xy,color='#eee') for i in g.interiors]
        c=best[4].representative_point(); ax.text(c.x,c.y,n[:2],ha='center',weight='bold')
    ax.set(xlim=(0,256),ylim=(0,256),aspect='equal',title=name.replace('_',' ')+' (256 x 256 mm)'); fig.savefig(f'{OUT}/{name}.png',dpi=90)
    sc.export(f'{OUT}/{name}.3mf'); print(name,'ok',len(placed),min(a.distance(b) for i,a in enumerate(placed) for b in placed[:i]),flush=True)
run(sys.argv[3])
