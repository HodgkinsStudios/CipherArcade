import pathlib,zipfile,subprocess,tempfile,concurrent.futures
import sys
exe=pathlib.Path(sys.argv[1]).resolve();root=pathlib.Path(sys.argv[2]).resolve()
def test(p):
 with tempfile.TemporaryDirectory() as td,zipfile.ZipFile(p) as src:
  f=pathlib.Path(td)/'renamed.dat';files=[(x.filename,src.read(x)) for x in src.infolist() if not x.is_dir()];
  def write(values):
   with zipfile.ZipFile(f,'w',compression=zipfile.ZIP_DEFLATED) as z:
    for n,v in values:z.writestr(n,v)
  def verify():return subprocess.run([str(exe),'--verify-rom',str(f)],capture_output=True,text=True)
  write(files+[('notes.txt',b'extra file tolerated')]);r=verify();positive=r.returncode==0 and r.stdout.startswith(p.stem+' verified')
  write(files[1:]);r=verify();missing=r.returncode!=0
  n,b=files[0];changed=bytes([b[0]^0x80])+b[1:];write([(n,changed)]+files[1:]);r=verify();modified=r.returncode!=0
  return p.stem,positive,missing,modified
expected={line.split('\t')[0] for line in subprocess.check_output([str(exe),'--list-games'],text=True).splitlines()}
fixtures=sorted(root.glob('*.zip'))
if {p.stem for p in fixtures}!=expected: raise SystemExit('Fixture directory must contain exactly one ZIP per supported game')
with concurrent.futures.ThreadPoolExecutor(max_workers=4) as ex:
 out=list(ex.map(test,fixtures))
for id,*s in out:print(id,'renamed+extra='+str(s[0]),'missing='+str(s[1]),'modified='+str(s[2]))
print(f'{sum(all(x[1:]) for x in out)}/{len(expected)} all checks PASS');raise SystemExit(not all(all(x[1:]) for x in out))
