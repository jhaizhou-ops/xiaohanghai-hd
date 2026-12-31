"""Write-once city snapshot, excluding duplicated engine files and raw captures."""
from base import *
from datetime import datetime
import tempfile,shutil
def snapshot(k):
    src=SRC/k
    q=QA/k
    dest=ROOT/'snapshots'/k
    dest.mkdir(parents=True,exist_ok=True)
    suffix=datetime.now().strftime('%Y%m%d-%H%M%S')
    with tempfile.TemporaryDirectory(dir=dest) as t:
        temp=Path(t)
        shutil.copytree(src,temp/'source',ignore=shutil.ignore_patterns('__pycache__'))
        shutil.copytree(OUT/k/'port',temp/'port')
        shutil.copytree(KIT,temp/'kit',ignore=shutil.ignore_patterns('__pycache__'))
        shutil.copy2(ROOT/'P11.lock.json',temp/'P11.lock.json')
        shutil.copy2(OUT/k/'stamp.json',temp/'stamp.json')
        shutil.copytree(q,temp/'review',ignore=shutil.ignore_patterns('superseded','courts','third','*.tmp.*'))
        write(temp/'files.json',hashes(temp))
        target=dest/suffix
        require_free=not target.exists()
        if not require_free:raise FileExistsError(target)
        temp.rename(target)
    print('已存档，未改变审定状态',target)
