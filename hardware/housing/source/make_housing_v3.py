"""Theodor housing v3: closes the wires in.

Usage: python make_housing_v3.py v2_parts out     (writes the changed parts, in assembly position, as STEP and STL)

Housing frame: +Y front, X right (seen from behind), Z up, mm.
Head tilt axis runs along X through y=-6.5, z=46.5."""
import cadquery as cq, math, glob, os, sys
SRC=sys.argv[1]; OUT=sys.argv[2]; os.makedirs(OUT,exist_ok=True)
AY,AZ=-6.5,46.5
def part(n):
    return cq.importers.importStep(glob.glob(f'{SRC}/{n:02d}_*.step')[0])
def box(x0,x1,y0,y1,z0,z1): return cq.Workplane('XY').box(x1-x0,y1-y0,z1-z0,centered=False).translate((x0,y0,z0))
def pt(r,deg): a=math.radians(deg); return (AY+r*math.cos(a),AZ+r*math.sin(a))
def slab(w,hw): return w.close().extrude(hw,both=True)          # YZ profile -> symmetric in X
def yz(): return cq.Workplane('YZ')
def cylx(r,x0,x1,y,z): return cq.Workplane('YZ',origin=(x0,0,0)).center(y,z).circle(r).extrude(x1-x0)
def cyly(r,y0,y1,x,z): return cq.Workplane('XZ',origin=(0,y1,0)).center(x,z).circle(r).extrude(y1-y0)
def cylz(r,z0,z1,x,y): return cq.Workplane('XY',origin=(0,0,z0)).center(x,y).circle(r).extrude(z1-z0)

# ---- 28 wire cover -------------------------------------------------------
LIP=94
def dome(prof,hw,fa,fr,rear):
    """extrude a side profile, round the roof edges by fa, then the two rear corners by fr"""
    s=slab(prof,hw)
    s=s.newObject([e for e in s.edges().vals() if abs(abs(e.Center().x)-hw)<1e-6 and e.geomType()=='CIRCLE']).fillet(fa)
    if fr:
        s=s.newObject([e for e in s.edges('|Z').vals() if abs(e.Center().y-rear)<1e-6]).fillet(fr)
    return s
def prof(r,rear,zb,ed,front=None):
    # roof arc about the tilt axis, eased into the rear wall with a radius ed
    if front is None: w=yz().moveTo(pt(r,65)[0],zb).lineTo(*pt(r,65)); t0=65
    else: w=yz().moveTo(front,zb).lineTo(*pt(r,LIP)); t0=LIP
    # blend circle centre: distance r-ed from the axis, ed from the rear wall
    cy=rear+ed; cz=AZ+math.sqrt((r-ed)**2-(cy-AY)**2); t1=math.degrees(math.atan2(cz-AZ,cy-AY))
    q=pt(r,t1); am=math.radians((t1+180)/2); m=(cy+ed*math.cos(am),cz+ed*math.sin(am))
    return w.threePointArc(pt(r,(t0+t1)/2),q).threePointArc(m,(rear,cz)).lineTo(rear,zb)
outer=dome(prof(44.4,-41.2,53.5,13.8,-9.5),21.2,7,0,-41.2)
inner=dome(prof(42.6,-39.4,53,12),19.4,5.2,0,-39.4)
cov=outer.cut(inner)
cov=cov.cut(box(-30,30,-29.5,-23.5,50,61))                       # slot for the body shell's cross bar
for s in(-1,1):                                                   # M2 screws into the lid lugs
    cov=cov.cut(cylx(1.2,min(s*18,s*23),max(s*18,s*23),-21.5,60)).cut(cylx(2.2,min(s*20.5,s*23),max(s*20.5,s*23),-21.5,60))
cov=cov.cut(cyly(1.2,-43,-38,0,60)).cut(cyly(2.2,-43,-40.5,0,60))
for x in(-9,-3,3,9): cov=cov.cut(box(x-.9,x+.9,-46,-36,64,70).edges('|Y').fillet(.85))     # vents
# ---- 11 lid --------------------------------------------------------------
lid=part(11)
lid=lid.cut(box(3,16.6,-18.8,1,46,57).edges('|Z').fillet(1.5))    # plugs and wires rise through here
for x0,x1 in((-19.1,-13),(13,19.1)):
    lid=lid.union(box(x0,x1,-23.4,-19.4,55,63.2))
lid=lid.union(box(-4,4,-39.0,-33.2,55,63.2))
lid=lid.cut(cylx(.85,-19.2,-12.9,-21.5,60)).cut(cylx(.85,12.9,19.2,-21.5,60)).cut(cyly(.85,-39.1,-33.1,0,60))
# amp: board 17.8 (Y) x 19.4 (X), header row near the middle, 2 screws on the left
AMP=dict(x0=-16.6,x1=2.8,y0=-18.6,y1=-0.8)
for y in(-16.05,-3.35): lid=lid.union(cylz(2.6,55,57.8,-13.1,y))
lid=lid.union(box(-0.6,2.2,-17.5,-13.5,55,57.8)).union(box(-0.6,2.2,-5.9,-1.9,55,57.8))
for y in(-16.05,-3.35): lid=lid.cut(cylz(.85,53.2,60,-13.1,y))
# ---- 10 back plate -------------------------------------------------------
bp=part(10)
win=cq.Workplane('XZ',origin=(0,20,0)).polyline([(-14.5,55),(14.5,55),(14.5,69),(11.2,71),(11.2,76),(-11.2,76),(-11.2,71),(-14.5,69)]).close().extrude(10).edges('|Y').fillet(1)
bp=bp.cut(win)
CX0,CX1,CZ=-13.4,-7.4,36.4                                       # sensor-wire tunnel under the head
bp=bp.cut(box(CX0,CX1,12,18,30,CZ))
# ---- 08 head body left: tunnel -------------------------------------------
hb=part(8)
hb=hb.union(box(CX0-1.5,CX1+1.5,17.6,38.6,33.2,CZ+1.6)).cut(box(CX0,CX1,16,52,30,CZ))
face=part(7).cut(box(CX0,CX1,50.5,55,30,CZ))
# ---- 12 bay: wider front slot ---------------------------------------------
bay=part(12).cut(box(CX0,-7,7.5,10.5,33.4,42.5))
# ---- 16 head ring: loop off, sliding shroud on ----------------------------
ring=part(16)
cutp=[(-20,50),(3.9,50),(3.9,63.9),(12,63.9),(22.6,78),(22.6,82.6),(25,84.4),(30,85.5),(37,86.05),(52,86.05),(52,95),(-20,95)]
loop=yz().polyline(cutp).close().extrude(5.6,both=True)
cutter=loop.cut(box(-8,8,38,60,70,99))
ring2=ring.cut(cutter,tol=1e-3)
def sh(ro,hw,fil,t0,t1):
    p1,p0=pt(ro,t0),pt(ro,t1)
    w=yz().moveTo(*pt(23,t1)).lineTo(*p0).threePointArc(pt(ro,(t0+t1)/2),p1).lineTo(24,83.2 if ro>41 else 80.6).lineTo(24,70).lineTo(12.6,61).lineTo(*pt(16,45))
    s=slab(w,hw)
    return s.newObject([e for e in s.edges().vals() if abs(abs(e.Center().x)-hw)<1e-6 and e.geomType()=='CIRCLE']).fillet(fil)
so=sh(42.0,18.7,4.6,60,101)
wi=yz().moveTo(pt(40.2,106)[0],40).lineTo(*pt(40.2,106)).threePointArc(pt(40.2,75),pt(40.2,58)).lineTo(pt(40.2,58)[0],40)
si=slab(wi,17.0); si=si.newObject([e for e in si.edges().vals() if abs(abs(e.Center().x)-17)<1e-6 and e.geomType()=='CIRCLE']).fillet(2.8)
shroud=so.cut(si).cut(box(-19.4,19.4,12.85,60,30,78.45))
ring3=ring2.union(shroud,tol=1e-3)
ring3=ring3.newObject([ring3.val().fix()])
cutter.val().exportStl(f'{OUT}/_ct.stl',.06,.25); shroud.val().exportStl(f'{OUT}/_sh.stl',.06,.25)
res={7:('07_front_frame',face),8:('08_side_cage_A',hb),10:('10_back_plate',bp),11:('11_lid_plate',lid),12:('12_inner_tray',bay),16:('16_head_ring',ring3),28:('28_wire_cover',cov)}
for k,(n,s) in res.items():
    v=s.val() if len(s.vals())==1 else cq.Compound.makeCompound(s.vals())
    so_=v.Solids(); print(n,'solids',len(so_),[round(q.Volume()) for q in so_],'valid',v.isValid())
    v.exportStep(f'{OUT}/{n}.step'); v.exportStl(f'{OUT}/{n}.stl',.06,.25)

import trimesh,manifold3d as M,numpy as np
from mesh_tools import man
# the v2 ring has a few open seams, so its STL is built from repaired meshes
part(16).val().exportStl(f'{OUT}/_r.stl',.06,.25)
u=man(f'{OUT}/_r.stl')-man(f'{OUT}/_ct.stl')+man(f'{OUT}/_sh.stl'); q=u.to_mesh()
trimesh.Trimesh(q.vert_properties[:,:3],q.tri_verts).export(f'{OUT}/16_head_ring.stl'); print('ring mesh',round(u.volume()),'step',round(ring3.val().Volume()),'bodies',len(u.decompose()))
os.remove(f'{OUT}/_ct.stl'); os.remove(f'{OUT}/_sh.stl'); os.remove(f'{OUT}/_r.stl')
