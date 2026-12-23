"""Load an STL as a closed solid for mesh booleans, repairing small open seams."""
import trimesh,numpy as np,manifold3d as M,pymeshfix,glob,sys
def man(f,R=None,info=False):
    m=trimesh.load(f)
    if R is not None: m.apply_transform(R)
    m.merge_vertices()
    try: return M.Manifold(M.Mesh(np.asarray(m.vertices,np.float32),np.asarray(m.faces,np.uint32)))
    except Exception: pass
    v0=m.volume; nb=len(trimesh.grouping.group_rows(m.edges_sorted,require_count=1))
    m.merge_vertices(digits_vertex=2); m.update_faces(m.nondegenerate_faces()); m.update_faces(m.unique_faces())
    v,fc=pymeshfix.clean_from_arrays(np.asarray(m.vertices),np.asarray(m.faces))
    r=trimesh.Trimesh(v,fc); print('repaired',f.split('/')[-1],'open edges',nb,'volume %.1f -> %.1f'%(v0,r.volume))
    return M.Manifold(M.Mesh(np.asarray(r.vertices,np.float32),np.asarray(r.faces,np.uint32)))
