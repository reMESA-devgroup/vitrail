import argparse, hashlib, json, re, tarfile, xml.etree.ElementTree as ET
from pathlib import Path
p=Path(__file__).resolve().parents[1]
ap=argparse.ArgumentParser();ap.add_argument('mesa_archive',type=Path);a=ap.parse_args()
sha=hashlib.sha256(a.mesa_archive.read_bytes()).hexdigest()
assert sha=='7c726b21c074d14d31d253d638b741422f3c0a497ce7f1b4aaaa917d10bd8d4f'
with tarfile.open(a.mesa_archive,'r:xz') as t:
 xml=t.extractfile('mesa-25.2.0/src/mapi/glapi/registry/gl.xml').read()
root=ET.fromstring(xml)
api={};defs={}
for c in root.findall('commands/command'):
 name=c.findtext('proto/name')
 if name:
  defs[name]=' '.join(''.join(c.find('proto').itertext()).split())+'('+', '.join(' '.join(''.join(x.itertext()).split()) for x in c.findall('param'))+')'
for f in root.findall('feature'):
 if (f.get('api')=='gl' and float(f.get('number'))<=2.1) or (f.get('api')=='gles2' and f.get('number')=='2.0'):
  label='GL '+f.get('number') if f.get('api')=='gl' else 'GLES 2.0'
  for c in f.findall('require/command'):
   n=c.get('name'); api.setdefault(n,[]).append(label)
groups={};ops={}
for line in (p/'tools/hardware-operation-catalog.psv').read_text().splitlines():
 if not line.strip():continue
 v=line.split('|')
 if len(v)==5:
  g,title,short,doc,source=v;groups[g]={'title':title,'doc':doc,'source':source,'ops':[]}
 elif len(v)==6:
  id,title,stages,management,evidence,failure=v
  assert id not in ops
  ops[id]={'id':id,'title':title,'group':g,'units':stages.split(','),'management':management,'evidence':evidence,'failure':failure,'doc':groups[g]['doc']}
  groups[g]['ops'].append(id)
 else:raise ValueError((len(v),line))
units={
 'API':('Graphics API','Application state and API semantics'), 'CPU':('Atom CPU','Host compiler, command planning and management'), 'NIR':('NIR IR','Shader intermediate representation, not hardware ISA'),
 'VDM':('Vertex Data Master','Vertex and index/control stream; exact SGX535 hardware grammar partial'), 'PDS':('Programmable Data Sequencer','Stages inputs and dispatch; exact ISA and task binary layout incomplete'),
 'USSE':('Unified Scalable Shader Engine','Programmable vertex/fragment execution; partial ISA references'), 'TA':('Tile Accelerator','Geometry tiling and parameter lists'), 'ISP':('Image Synthesis Processor','Coverage, visibility, depth/stencil before shading where legal'),
 'PBE':('Pixel Back End','Attachment writeback'), 'DPM':('Dynamic parameter memory','Intermediate tile/parameter storage management; exact telemetry unresolved'), 'TEX':('Texture sampling','Texture addressing, filtering and data access'),
 'MMU':('GPU MMU / GEM','GPU address translation and file-owned backing'), 'DRM':('Kernel DRM','UAPI ownership, validation, submission and recovery'), 'DMA':('DMA transfers','Asynchronous data movement, lifetime and mapping'),
 'CACHE':('Cache / coherency','Producer-consumer visibility and transitions'), 'FENCE':('Synchronization','Qualified retirement, fences, publish and release'),
 '2D':('Native 2D engine','Bounded fill, copy and desktop acceleration'), 'MSVDX':('MSVDX video decoder','Video bitstream and decoded surfaces; separate from SGX 3D'),
 'MTX':('MTX processor','Video firmware/message work; PRISM compute experimental'), 'DISPLAY':('Display controller / Overlay2','Modes, scanout, planes and display retirement'),
 'BUS':('US15W interconnect / DDR2','Shared memory and system I/O'), 'POWER':('Power / EC / RTC','Power, suspend, wake and board management')}
assert all(u in units for op in ops.values() for u in op['units'])
# Lexical grouping of API entry points only: not a claim of observed underlying call graph.
rules=[
 (r'^(gl)(Begin$|End$|Vertex[234]|Color[34]|Normal3|TexCoord[1234]|Index[dfs]|EdgeFlag|ArrayElement)', 'immediate'),
 (r'^(gl)(MatrixMode|LoadIdentity|LoadMatrix|MultMatrix|PushMatrix|PopMatrix|Translate|Rotate|Scale|Frustum|Ortho|TransposeMatrix)', 'matrix-stack'),
 (r'^(gl)(Light|Material|ColorMaterial|ShadeModel|NormalPointer)', 'lighting'),
 (r'^(gl)(Fog|TexEnv|TexGen)', 'fog'),
 (r'^(gl)(NewList|EndList|CallList|CallLists|ListBase|GenLists|DeleteLists|IsList)', 'display-list'),
 (r'^(gl)(Eval|Map[12]|MapGrid)', 'evaluator'),
 (r'^(gl)(SelectBuffer|FeedbackBuffer|RenderMode|InitNames|LoadName|PushName|PopName|PassThrough)', 'selection'),
 (r'^(gl)(PixelStore|PixelTransfer|PixelMap|PixelZoom|RasterPos|WindowPos|DrawPixels|CopyPixels|Bitmap)', 'pixel-transfer'),
 (r'^(gl)(ReadPixels|GetTexImage)', 'readpixels'),
 (r'^(gl)(DrawElements|DrawRangeElements|MultiDrawElements)', 'indexed'),
 (r'^(gl)(DrawArrays|MultiDrawArrays)', 'primitive-assembly'),
 (r'^(gl)(VertexAttrib|VertexPointer|EnableClientState|DisableClientState|EnableVertexAttribArray|DisableVertexAttribArray|InterleavedArrays)', 'vertices'),
 (r'^(gl)(Viewport)', 'viewport'),(r'^(gl)(ClipPlane)', 'clipping'),(r'^(gl)(CullFace|FrontFace)', 'culling'),(r'^(gl)(Scissor)', 'scissor'),
 (r'^(gl)(PointSize|PointParameter)', 'points'),(r'^(gl)(LineWidth|LineStipple)', 'lines'),
 (r'^(gl)(DepthRange|PolygonOffset)', 'depth-range'),(r'^(gl)(DepthFunc|DepthMask)', 'depth'),(r'^(gl)(Stencil)', 'stencil'),
 (r'^(gl)(Blend)', 'blending'),(r'^(gl)(ColorMask)', 'color-mask'),(r'^(gl)(AlphaFunc)', 'alpha-test'),
 (r'^(gl)(SampleCoverage)', 'multisample'),(r'^(gl)(BeginQuery|EndQuery|GenQueries|DeleteQueries|IsQuery|GetQuery)', 'queries'),
 (r'^(gl)(Clear)', 'clear'),(r'^(gl)(Framebuffer|Renderbuffer|CheckFramebuffer|BindFramebuffer|BindRenderbuffer|GenFramebuffer|DeleteFramebuffer|GenRenderbuffer|DeleteRenderbuffer|IsFramebuffer|IsRenderbuffer)', 'framebuffer'),
 (r'^(gl)(Flush|Finish)', 'flush'),(r'^(gl)(CompressedTex)', 'texture-pvrtc'),
 (r'^(gl)(TexSubImage)', 'texture-update'),(r'^(gl)(TexImage)', 'texture-image'),(r'^(gl)(CopyTex)', 'texture-copy'),(r'^(gl)(GenerateMipmap)', 'texture-mip'),
 (r'^(gl)(TexParameter|GetTexParameter)', 'texture-filter'),(r'^(gl)(ActiveTexture|ClientActiveTexture|MultiTexCoord)', 'texture-multi'),
 (r'^(gl)(Uniform|GetUniform)', 'uniforms'),(r'^(gl)(CompileShader|ShaderSource|LinkProgram|ValidateProgram|AttachShader|DetachShader|CreateShader|CreateProgram|UseProgram|BindAttribLocation|GetAttribLocation|GetShader|GetProgram|GetActiveAttrib|GetActiveUniform|GetAttachedShaders|ShaderBinary|ReleaseShaderCompiler)', 'nir-lowering'),
 (r'^(gl)(BufferData|BufferSubData|MapBuffer|UnmapBuffer|GetBufferSubData|GetBufferPointerv)', 'bo'),
 (r'^(gl)(Get|Is|AreTexturesResident|Enable|Disable|Hint)', 'state-query'),
 (r'^(gl)(Bind|Gen|Delete|Create|PrioritizeTextures)', 'objects'),
]
apirecords=[]
for n,versions in sorted(api.items()):
 assert n in defs,n
 op=next((o for pat,o in rules if re.search(pat,n)), 'state-query')
 apirecords.append({'name':n,'versions':versions,'signature':defs[n],'op':op})
# CompressedTexImage is generic compression, not specifically PVRTC; label as format family only.
for x in apirecords:
 if x['name'].startswith('glCompressed'):x['op']='texture-image'
assoc={k:[] for k in ops}
for x in apirecords:assoc[x['op']].append(x['name'])
for k,o in ops.items():o['api']=assoc[k]
source_families={
 '3d':'Gallium draw_vbo, clear, framebuffer state and vertex state: vitrail_screen.c, vitrail_draw.c, vitrail_native_draw_plan.c. Exact native route selected by admitted state; not every API entry point issues GPU work.',
 'texture':'Gallium resource_create, transfer_map/unmap and sampler-view/state paths: vitrail_texture_state.c, vitrail_texture_descriptor.c, vitrail_texture_binding.c, resource.c. Validate exact format and role in the paired implementation.',
 'shader':'NIR lowering / native compiler: vitrail_nir.c, vitrail_usse_native_nir.c, vitrail_usse_native.c, vitrail_usse_native_link.c; PDS: vitrail_pds.c and vitrail_pds_structure.c.',
 'tiles':'Typed draw/scene and kernel: vitrail_ta_scene.c, vitrail_ta_index.c, vitrail_render_pass.c, remesa_scene_service.c, remesa_scene_backend_abi.c. The source maps do not establish all hardware opcodes.',
 'memory':'Gallium resource and fence callbacks; vitrail_linux_memory.c, vitrail_persistent.c, kernel/remesa_gem_memory.c, remesa_retained_submit.c and remesa_sequence.c. Kernel independently owns UAPI validation.',
 '2d':'Gallium resource_copy_region, blit, flush_resource; vitrail_twod.c, vitrail_present.c, vitrail_dri.c, vitrail_drm_display.c and paired 2D UAPI. Xorg/Wayland consumers have separate ownership.',
 'video':'VA-API/Gallium Video plus historical public PSB video headers and separately tracked independent reconstruction. Never equate the prior working firmware/legacy decode path with the new independent implementation.',
 'platform':'Kernel DRM/KMS, PCI driver ownership, ACPI and distribution build tools; exact board device routing requires a publicly authorized schematic or read-only observed topology.',
 'legacy':'Mesa compatibility state tracker and core GL frontend; conversion into programmable Gallium work is a general design route, not proof of exact Vitrail behavior.'}
for o in ops.values():o['source_family']=source_families[o['group']]
for id,g in groups.items():
 lines=[f"# {g['title']}",'',f"[Source reference]({g['source']}) · [Implementation and evidence]({g['doc']}) · [Interactive hardware atlas](assets/hardware/index.html)","",
 "These entries describe operation-level contracts. The API and general architecture are documented separately from the bounded Vitrail implementation and actual SGX535 evidence. Hardware register/command bits are included only when already independently established; a software state name is not itself a hardware register.",""]
 for k in g['ops']:
  op=ops[k];lines += [f"## {op['title']}",f"**Operation ID:** `{k}` · **Units:** "+' → '.join(op['units']),"",op['management'],"",f"**Implementation anchor:** {op['source_family']}","",f"**Evidence / limits:** {op['evidence']}.","",f"**Failure modes and oracle:** {op['failure']} Save inputs, compare exact expected results and unchanged guard regions, identify the first rejecting stage, and require the paired completion before marking this operation native.",""]
  if op['api']:lines += ["**Related core API entries (semantic grouping, not observed call graph):** "+', '.join('`'+x+'`' for x in op['api'])+". See [complete API index](api-reference.md).",""]
 (p/'docs'/f'ops-{id}.md').write_text('\n'.join(lines))
api_count={'gl':sum(any(x.startswith('GL ') for x in v) for v in api.values()), 'gles2':sum('GLES 2.0' in v for v in api.values()),'unique':len(api)}
lines=["# Complete OpenGL 2.1 and GLES 2.0 core entry-point index","",f"**{api_count['gl']} desktop GL entries · {api_count['gles2']} GLES 2.0 entries · {api_count['unique']} distinct names.** Generated directly from the Khronos GL registry XML bundled in the exact Mesa 25.2.0 release archive, SHA-256 verified against [Mesa release notes](https://docs.mesa3d.org/relnotes/25.2.0.html). The XML is the identifier and prototype source. This is an API requirement index, not a support matrix, hardware ISA or observed execution trace.","","[Khronos API reference pages](https://registry.khronos.org/OpenGL-Refpages/) · [Interactive hardware atlas](assets/hardware/index.html)","","| Name | Introduced / included | Semantic operation family |","| --- | --- | --- |"]
for x in apirecords:
 o=ops[x['op']];lines.append(f"| `{x['name']}` | {', '.join(x['versions'])} | [{o['title']}](ops-{o['group']}.md) |")
(p/'docs/api-reference.md').write_text('\n'.join(lines)+'\n')
meta={'groups':groups,'operations':ops,'units':{u:{'title':v[0],'description':v[1]} for u,v in units.items()},'api':apirecords,'counts':{'operations':len(ops),'units':len(units),'groups':len(groups),**api_count},'xml_sha256':hashlib.sha256(xml).hexdigest(),'archive_sha256':sha}
(p/'docs/assets/hardware/catalog.json').write_text(json.dumps(meta,ensure_ascii=False,separators=(',',':')))
print(json.dumps(meta['counts']))
