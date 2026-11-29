# Blobulator port notes (retail Portal 2 paint blob isosurface)

Source of truth: 2014 dev build `client.so` (+ `.dbg`) decompiled with Ghidra
(scratchpad `ghidra/blob_all.c`, helper `fn.py`, constants `rd.py`), layouts from
`Client.pdb` via `tools/pdbtypes.py` (dump in `build/blobulator_layouts.txt`).
Ghidra addresses = ELF vaddr + 0x10000. Linux vtables: dtor takes 2 slots, so
offsets are Windows offsets + 4.

## Path used on PC
`Blobulator::RenderBlob(bUseBlobulator, ctx, material, info, matrices, nMat, particles, n)`
- `!bUseBlobulator || !r_paintblob_draw_isosurface` -> `Paintblob_DrawSpheres`.
- else `Paintblob_BeginDraw` + `PaintBlob_WaitEndOfDraw` (threaded when
  `r_threaded_blobulator`), or `Paintblob_DrawIsoSurface_Synchronous`.
- Renderer back-end: `LightBucketImplementation` (ImpRendererFactory creates
  `CSectionBlobRenderer` per tile, `LightweightRenderer` per tiler, one shared
  `CFragmentedVertexBuffer`, one `CSectionPool`).

## ImpTiler (implicit/imptiler.cpp) - fully read
- beginFrame(offset, tileMode, skipRendererBeginFrame): renderer(Lightweight)
  SetCubeWidth/SetRenderRadius/SetCutoffRadius; m_Offset=offset; m_bTileMode;
  m_RenderDimension = renderer->GetInnerDimensions(); m_fRenderMargin =
  GetMarginWidth(); m_CornerOffset = offset - 0.5*m_RenderDimension (w=0);
  if (!skip) renderer->BeginFrame(...)  [vtable+8 Linux].
- insertParticle(p): tile index i = int((p - corner)/dim) per axis; particle is
  also added to neighbour tiles when within m_fRenderMargin of a tile face
  (lo side: p <= tileMin + margin -> also i-1; hi side: p >= tileMax - margin ->
  also i+1). Loops dx,dy,dz in {-1,0,1} gated by those flags; addParticleToTile.
- createTile(x,y,z): find or new ImpTile (64 B, ctor acquires a tile renderer =
  CSectionBlobRenderer), center = corner + (x,y,z)*dim (Point3D.w copied from
  m_CornerOffset.w), dist 0; sets cube/render/cutoff on its renderer; appended.
- drawTile(tile, deferEnd): r->SetPortalMatrices(m_pMatrices,n); r->BeginFrame(
  m_bTileMode, m_pRenderContext); r->BeginTile(tile->center); r->AddParticle(p,
  false) for each; r->DrawTile(); if (!deferEnd) { r->EndTile(); r->EndFrame(); }
  m_LastTileOffset = tile->center.
- drawSurface(defer): drawTile for each tile (or only m_nTileIndexToDraw if != -1).
- drawSurfaceSorted(eye, defer): dist=|center-eye|, sort ascending, then draw.
- endFrame(deferred): if deferred: tiler renderer BeginFrame(tileMode, ctx), then
  for each tile EndTile()+EndFrame(); delete tiles; count=0; tiler renderer EndFrame.

## LightweightRenderer::RecalculateConstants
- oneOverCube = 1/cube; renderR = min(renderR, cutoff); cutoffSq = cutoff^2
- fieldCalcSteps = int(cutoff/cube); marginNCubes = int(cutoff/cube + 0.001 + 1)
- marginWidth = marginNCubes*cube
- scaler = 1/(sqrt(2)*cutoff); scalerSq = scaler^2
- outer dims = 100*cube (xyz); inner dims = (50 - marginNCubes)*2*cube
- r2s = renderR^2 * scalerSq; threshold = r2s^2 - r2s + 0.25  ( = (0.5-r2s)^2 )
- field of one particle at d^2: x = d^2*scalerSq; f = x^2 - x + 0.25 = (0.5-x)^2
  (0.25 at centre, 0 at d = cutoff). oneOverThreshold = 1/threshold.
- SIMD: m_f4WOnly = (0,0,0,~0); m_f4Threshold = threshold & WOnly;
  m_f4Fourpt25s = 0.25; m_f4scalerSq; m_f4cutoffRSq.

## CSectionBlobRenderer (tile renderer)
- BeginFrame: Lightweight::BeginFrame; copy f4 constants into 4 CJobCache
  (Threshold<-0x30?, see code), each SetPortalMatrices + BeginFrame.
- BeginTile(center): m_offset=center; RecalculateBoundingBoxes (outer = center
  +- 0.5*outerDims, inner = center +- 0.5*innerDims); JobCache[i].BeginTile;
  m_nNumberOfParticles=0; m_nCurrentCacheSection=1.
- AddParticle(p, force): if !force require strictly inside outer box; max 256
  particles per tile (copies center + scale).
- DrawTile: BuildCache(); SeedSurface(); SortSections(); for 4 job caches
  ResetBetweenFrames(outerMins, cube, threshold, particles, n, marginNCubes,
  polygonizationEnabled, tileMode); StartRenderSlices().
- ShouldRender: m_nCurrentCacheSection > 1.

## Particles (retail C_PaintStream::DrawBlobs)
- skip silent blobs and blobs within paintblob_draw_distance_from_eye of the eye.
- ImpParticle{ center.xyz = pos, center.w = invScaleSq, scale = s }, invScaleSq =
  (s>1) ? 1 : (s>0 ? 1/(s*s) : 999999.9). Blobs with a ghost portal are added a
  second time at the portal-transformed position.

## Sections / seeds
- Tile grid: 100 cubes per axis (outer), sections of 8x8x8 cubes, 13x13x13 section
  index grid (short m_nSectionIndices[2197], 0 = none -> s_ZeroSection).
- BuildCache: per particle p (index i): c = (p - outerMins)/cube, r = cutoff*scale/
  cube; x range [max(1,int(c-r+1))-2, (int(c+r)<99 ? int(c+r)+2 : 101)] etc ->
  FillSections(i, x0,x1,y0,y1,z0,z1): sections (x>>3 .. (x1+7)>>3 clamped 0..12):
  allocate (m_nCurrentCacheSection++, CSection from pool, origin = section*8,
  particles={i}) or append i (max 256).
- SeedSurface(): for each particle SeedSurface(p,false) (cube coords = int((p-mins)
  /cube + 0.5)); if none seeded, retry all with force=true (steps +16).
  Seed: march from the particle cube along +/-x, +/-y, +/-z for steps =
  fieldCalcSteps+2 (forced +18) testing CalcSign(section, pos); at first
  OUTSIDE point push seed packed (x | y<<8 | z<<16) to the section's m_SeedList
  (max 64). (The point before the step is pushed when it lies in another section.)
- CalcSign(section, pos): sum over section particles with d2*w <= cutoffSq of
  x=d2*w*scalerSq; f=x*x-x+0.25; inside as soon as sum > threshold.

## RenderSection (CJobCache) = marching-cubes surface crawl inside one section
- pop seeds; skip if cube already done (m_InternalDoneState bit: byte at
  0x30 + (x&7)*8 + (y&7), bit z&7); mark done.
- 8 corners via corner groups (2x2x2 at even coords, 125 groups per section,
  computed by Calculate). Corner bit index = (x&1)<<2 | (y&1)<<1 | (z&1);
  corners: c0 (0,0,0) c1 (0,0,1) c2 (0,1,0) c3 (0,1,1) c4 (1,0,0) c5 (1,0,1)
  c6 (1,1,0) c7 (1,1,1).
- cube index = OR of sign bits (value<0) : c0 bit0 .. c7 bit7.
- face table T_FACES[256] (0x14a8300): bit1 -x, 2 +x, 4 -y, 8 +y, 0x10 -z, 0x20 +z.
  Neighbour inside section & not done -> mark done + push; on section face (x&7==0
  for -x ...) set face grid bit (m_SectionXM byte (y&7), bit z&7; YM byte (x&7)
  bit z; ZM byte (x&7) bit (y&7)); -x only when x>0 etc.
- triangles only if polygonization enabled and (not tile mode or cube inside
  [margin, 100-margin) on all axes).
- edge table T_TRIS[256][17] (0x14a8400): edge ids, -1 terminated; 3 per triangle.
  Edges: 0 c0-c1 z slot c0.e[2]; 1 c0-c2 y c0.e[1]; 2 c1-c3 y c1.e[1]; 3 c2-c3 z
  c2.e[2]; 4 c0-c4 x c0.e[0]; 5 c1-c5 x c1.e[0]; 6 c2-c6 x c2.e[0]; 7 c3-c7 x
  c3.e[0]; 8 c4-c5 z c4.e[2]; 9 c4-c6 y c4.e[1]; 10 c5-c7 y c5.e[1]; 11 c6-c7 z
  c6.e[2]. Base position = corner position of the slot owner.
- vertex: t = v0/(v0-v1); pos = base + t*cube along axis; normal =
  normalize(lerp(n0,n1,t)); vbId (ushort fragmentTime, ushort index) cache per
  corner edge; portal exclusion: for each portal matrix, local = M*pos; if local in
  box x[-128,0] y[-80,80] z[-112,112] -> pos = Minv*local (taken from inverted set).
  Vertex = float pos[3], normal[3] (vertex size from fragment).
- Calculate(group at even x,y,z): for 8 corners acc = (0,0,0,-threshold); for each
  section particle: d = corner - p; d2 = |d|^2 * p.w; if d2 <= cutoffSq: s =
  d2*scalerSq; f = s*s - s + 0.25; acc += f * (d.x, d.y, d.z, 1). Edge caches 0.

## Draw path (Paintblob_BeginDraw / SetupRenderContext / CFragmentedVertexBuffer)
- BlobRenderInfo_t = { cubeWidth, cutoffRadius, renderRadius, viewScale, viewID }.
- base = paintblob_isosurface_box_width (8) * r_paintblob_blr_scale (1.0).
  cube = base * viewScale * res, res = r_paintblob_highres_cube (0.8) when the view
  is high-res, else 2.5 * highres_cube. Main view high-res = r_paintblob_mainview_
  highres (1); other views = r_paintblob_otherviews_highres (0);
  r_paintblob_only_mainview_displayed (0) skips other views.
  render = base * r_paintblob_blr_render_radius (1.3); cutoff = base * cutoff (5.5).
  -> main view cube 6.4, render 10.4, cutoff 44; margin 7 cubes; tile 550.4 units.
- tiler offset = Blobulator::CalculateCenter = mean particle position; tile mode =
  !r_paintblob_debug_draw_margin. Tiles drawn in creation order (r_paintblob_rotate 0).
- ImpTiler::createTile: tile center = offset + (i,j,k)*innerDim; insertParticle tile
  index = int((p - (offset - innerDim/2)) / innerDim) (truncation toward zero).
- SetupRenderContext: MatrixMode(MATERIAL_MODEL); Bind(material); PushMatrix;
  LoadIdentity; Rotate(0,0,0,1); Translate(0,0,0); ... PopMatrix at the end.
- Mesh: GetDynamicMesh(buffered) + MeshBuilder MATERIAL_TRIANGLES, 8000 verts /
  32000 indices per fragment; vertices are raw 6-float copies (pos, normal) at
  the mesh's vertex stride; 16-bit indices offset by the fragment's first vertex.
- Portal flatten (RenderSection): for each of up to 4 portal matrices M
  (portal->world, AngleMatrix(angles, origin - 5*normal)): local = inv(M)*pos;
  if local in [-128,0]x[-80,80]x[-112,112], pos = M*(0, local.y, local.z). Last
  matching portal wins.
- Seeding (r_paintblob_seeding_with_simd 0): per particle start =
  int((p-mins)/cube + 0.5); try SeedX<-1>, SeedY<-1>, SeedZ<-1>, SeedX<1>, SeedY<1>,
  SeedZ<1> (first success wins). <-1>: march v = s-1 .. s-steps (exclusive), skip
  zero sections, push first outside point. <1>: march v = s+1 ..; push v-1 if it is
  in the same section or its section exists, else v. Ranges clamped to [0,100].
- ConVar default values were read from the ConVar registrations in .text (string
  addresses are absolute, relocated by R_386_RELATIVE).

## Port
- src/game/client/portal2/paint/portal2_native_blobulator.h (+ _faces.inc / _tris.inc
  generated from the tables above). Single-threaded: the per-section crawl and the
  face-grid hand-off between sections is one flood fill over the allocated
  sections, which visits the same cubes.
- Threading (like retail's CThreadData/CJobCache): tiles in order; inside a tile the
  seeded sections go on a work queue crawled by up to r_paintblob_max_number_of_threads
  (retail default 4) threads, the calling thread included. Each section has its own
  corner cache (points 0..8, from its own particles) and is owned by one thread at a
  time; crossing a section face hands the cube to that section's seed list and
  queues it. Each thread writes its own vertex batches. Workers join in
  CAutoGameSystem::Shutdown.
- Paint bombs (C_PropPaintBomb::DrawModel) use the same renderer: blobs scaled by
  their radius, no portal matrices, no sphere renderable.
- Names follow the retail symbols/PDB: public ImpParticle (setFieldScale), Point3D,
  ImpParticleList, Blobulator::BlobRenderInfo_t, Blobulator::RenderBlob(retail
  signature); internal Blobulator::LightBucketImplementation::{LightweightRenderer,
  CSectionBlobRenderer, CSection, CCornerInfo, vbId_t, CJobCache, CFragmentInfo},
  ImpTiler / ImpTile, Blobulator::CDrawInfo / CalculateCenter / SetupRenderContext.
  The per-frame mesh is shared between views by a hash of the particles + portals.

## Source layout (matches the retail debug-info paths)
- src/common/blobulator/: point3d.h, iblob_renderer.h (BlobRenderInfo_t, RenderBlob,
  FrameUpdate, Shutdown), implicit/impparticle.h, implicit/imptiler.h,
  light_bucket_implementation/light_{details,ccorner_info,cfragment_info,csection,
  cjob_cache,csection_blob_renderer,cthread_data,cfragmented_vertex_buffer}.h
- src/blobulator/: common/blobrender.cpp, implicit/imptiler.cpp,
  implicit/impconsttable_winding_ccw2_tris.h (g_CubeTriangles, g_CubeFaces),
  light_bucket_implementation/light_{csection_blob_renderer,cjob_cache,cthread_data,
  cfragmented_vertex_buffer}.cpp. Built into the client without the PCH (vpc folder
  "Blobulator").
- The old empty Alien Swarm placeholders in common/blobulator were removed.
- Point3D / ImpParticle / ImpTiler / ImpTile live in namespace Blobulator (retail:
  global) because the Alien Swarm particles.lib defines different global classes
  with those names; move them back to global once particles.lib comes from Portal 2.
- Client: Blobulator::FrameUpdate / Shutdown from C_Blobulator_AutoGameSystemPerFrame
  in c_paintblob_render.cpp; p2n_paintblob_isosurface lives in c_paint_stream.cpp.
