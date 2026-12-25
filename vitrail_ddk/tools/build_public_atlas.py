import tarfile, re, json, hashlib, collections, posixpath, sys, math
from pathlib import Path
archive=Path(sys.argv[1]);out=Path(sys.argv[2])
expected='7c726b21c074d14d31d253d638b741422f3c0a497ce7f1b4aaaa917d10bd8d4f'
assert hashlib.sha256(archive.read_bytes()).hexdigest()==expected
nodes=[]; edges=[]; ids={};filenames={}; includes=[]; macros=[]
scope=('src/gallium/','src/imagination/','src/compiler/','src/mesa/','src/util/','src/egl/','src/glx/','src/gbm/','src/loader/','include/')
def node(key,label,kind,group,parent=None,detail=''):
 if key in ids:return ids[key]
 i=len(nodes);ids[key]=i;nodes.append([label,kind,group,parent,detail]);return i
def group(p):
 a=p.split('/')
 return '/'.join(a[:2]) if a[0]=='src' and len(a)>1 else a[0]
root=node('dir:','Mesa 25.2.0','dir','root')
def directory(p):
 if not p:return root
 parent=directory(posixpath.dirname(p)); i=node('dir:'+p,p,'dir',group(p),parent);return i
with tarfile.open(archive,'r|xz') as tar:
 for m in tar:
  if not m.isfile():continue
  p=m.name.split('/',1)[1]; par=directory(posixpath.dirname(p))
  i=node('file:'+p,p,'file',group(p),par);filenames[p]=i
  if not p.endswith(('.h','.c','.cpp','.hpp','.cc','.inl')):continue
  data=tar.extractfile(m).read()
  for mat in re.finditer(rb'(?m)^\s*#\s*include\s*[<"]([^>"]+)[>"]',data): 
   val=mat.group(1).decode('utf-8','replace')
   if not val.startswith('/') and '..' not in val.split('/') and '\\' not in val:includes.append((i,p,val))
  if p.startswith(scope):
   for mat in re.finditer(rb'(?m)^\s*#\s*define\s+([A-Za-z_]\w*)',data):
    name=mat.group(1).decode('ascii');macros.append((i,p,name))
# Each directory and file owns one parent edge; each definition name is scoped to its exact file.
for i,n in enumerate(nodes):
 if n[3] is not None:edges.append([n[3],i,0])
for i,p,name in macros:
 key='macro:'+p+':'+name
 if key not in ids:
  j=node(key,name,'macro',group(p),i,p);edges.append([i,j,2])
suffix=collections.defaultdict(list)
for p,i in filenames.items():suffix[posixpath.basename(p)].append((p,i))
seen=set()
for i,p,t in includes:
 candidates=[posixpath.normpath(posixpath.join(posixpath.dirname(p),t)),t,'src/'+t,'include/'+t]
 matches={filenames[x] for x in candidates if x in filenames}
 if len(matches)==1:
  j=next(iter(matches))
 elif not matches:
  # only exact unique suffix resolution, explicitly marked as lexical not build semantics
  tail=[j for q,j in suffix[posixpath.basename(t)] if q==t or q.endswith('/'+t)]
  if len(tail)!=1:continue
  j=tail[0]
 else:continue
 if j!=i and (i,j) not in seen:seen.add((i,j));edges.append([i,j,1])
groups=sorted({n[2] for n in nodes})
# Map group names to indexes; label metadata only, no source bodies/values.
for n in nodes:n[2]=groups.index(n[2])
assert all(0<=a<len(nodes) and 0<=b<len(nodes) for a,b,t in edges)
stats={'nodes':len(nodes),'edges':len(edges),'kinds':dict(collections.Counter(n[1] for n in nodes)),'edge_kinds':dict(collections.Counter(t for a,b,t in edges)),'archive_sha256':expected,'definition_scope':scope}
out.write_text(json.dumps({'groups':groups,'nodes':nodes,'edges':edges,'stats':stats},separators=(',',':')))
print(json.dumps(stats))
