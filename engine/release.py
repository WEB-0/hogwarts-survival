"""Create the self-contained HTML game, with index.html at the ZIP root."""
import sys,zipfile,hashlib
from pathlib import Path
dest=Path(sys.argv[1]) if len(sys.argv)>1 else Path("dist")
dest.mkdir(parents=True,exist_ok=True)
web=dest/'Hogwarts-Survival-4.3-Web.zip'
files = Path('web-files.txt').read_text().splitlines()
with zipfile.ZipFile(web,'w',zipfile.ZIP_DEFLATED,compresslevel=6) as z:
 for name in files:
  assert Path(name).name == name and not name.startswith('.')
  z.write(Path('public') / name, name)
with zipfile.ZipFile(web) as z:
 assert z.testzip() is None and 'index.html' in z.namelist()
 assert len(z.namelist())<=1000 and len(set(z.namelist()))==len(z.namelist())
 assert sum(f.file_size for f in z.infolist())<=500000000
 assert max(f.file_size for f in z.infolist())<=200000000
 assert max(len(f.filename) for f in z.infolist())<=240
 print('archive',len(z.namelist()),web.stat().st_size,'unpacked',sum(f.file_size for f in z.infolist()),'largest',max(f.file_size for f in z.infolist()))
 print(hashlib.file_digest(web.open('rb'),'sha256').hexdigest(),web.name)
 if '--extract' in sys.argv:z.extractall('build/check/game/files')
