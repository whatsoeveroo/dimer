"""Printability check for printed pieces: finds every region thinner than a limit.

Method: voxelise the solid (ray parity along Z), then a morphological opening with a ball of the limit's
diameter. Material the opening removes lies in a feature thinner than the limit. Removed material that
stays within a shallow skin (sharp outside edges and corners) is ignored; the rest is grouped into
regions and reported with its thickness (twice the deepest distance to the surface) and position.

    python v2/cad/lib/printcheck.py piece.step [more.step ...]   (or import check(shape))
"""
import sys
import numpy as np
from scipy import ndimage
import trimesh


def to_mesh(shape, tol=0.03):
    v, t = shape.tessellate(tol, 0.2)
    return trimesh.Trimesh(np.array([p.toTuple() for p in v]), np.array(t), process=True)


def voxels(mesh, pitch):
    lo, hi = mesh.bounds[0] - 2 * pitch, mesh.bounds[1] + 2 * pitch
    nx, ny, nz = np.ceil((hi - lo) / pitch).astype(int)
    xs = lo[0] + (np.arange(nx) + 0.5) * pitch
    ys = lo[1] + (np.arange(ny) + 0.5) * pitch
    zs = lo[2] + (np.arange(nz) + 0.5) * pitch
    X, Y = np.meshgrid(xs, ys, indexing="ij")
    origins = np.column_stack([X.ravel(), Y.ravel(), np.full(X.size, lo[2] - 1.0)])
    dirs = np.tile([0.0, 0.0, 1.0], (origins.shape[0], 1))
    locs, ray_i, _ = mesh.ray.intersects_location(origins, dirs, multiple_hits=True)
    grid = np.zeros((nx, ny, nz), bool)
    order = np.lexsort((locs[:, 2], ray_i))
    locs, ray_i = locs[order], ray_i[order]
    splits = np.flatnonzero(np.diff(ray_i)) + 1
    for zl, r in zip(np.split(locs[:, 2], splits), np.split(ray_i, splits)):
        if len(zl) < 2: continue
        zl = np.unique(np.round(zl, 5))
        ix, iy = np.unravel_index(r[0], (nx, ny))
        for a, b in zip(zl[0::2], zl[1::2]):
            k0, k1 = np.searchsorted(zs, a), np.searchsorted(zs, b)
            grid[ix, iy, k0:k1] = True
    return grid, lo, pitch


def check(shape, limit=1.6, pitch=0.15, skin=0.3, min_vox=6):
    """regions thinner than `limit` mm: list of (thickness_mm, volume_mm3, (xmin,xmax,ymin,ymax,zmin,zmax))"""
    g, lo, p = voxels(to_mesh(shape), pitch)
    r = limit / 2
    dt_in = ndimage.distance_transform_edt(g) * p
    core = dt_in >= r
    opened = ndimage.distance_transform_edt(~core) * p <= r
    removed = g & ~opened & (dt_in >= skin)
    lab, n = ndimage.label(removed, structure=np.ones((3, 3, 3)))
    out = []
    for i, sl in enumerate(ndimage.find_objects(lab), 1):
        m = lab[sl] == i
        if m.sum() < min_vox: continue
        t = 2 * dt_in[sl][m].max()
        idx = np.argwhere(m) + np.array([s.start for s in sl])
        a, b = lo + idx.min(0) * p, lo + (idx.max(0) + 1) * p
        section = m.sum() * p ** 3 / max(b - a)              # mean cross-section; a sharp or rounded outside edge leaves < 0.5 mm2
        if section < 0.5: continue
        out.append((round(float(t), 2), round(float(m.sum() * p ** 3), 2), tuple(round(float(x), 1) for x in (a[0], b[0], a[1], b[1], a[2], b[2]))))
    return sorted(out)


if __name__ == "__main__":
    import cadquery as cq
    for f in sys.argv[1:]:
        s = cq.importers.importStep(f).val()
        res = check(s)
        print(f.split("/")[-1], "OK" if not res else "%d thin regions" % len(res))
        for t, v, bb in res:
            print("   %.2f mm thick, %.1f mm3, x %.1f..%.1f y %.1f..%.1f z %.1f..%.1f" % ((t, v) + bb))
