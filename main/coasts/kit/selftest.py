"""Prove new port setup, cache invalidation and rollback in a temporary directory."""
from base import *
import tempfile,shutil
with tempfile.TemporaryDirectory() as t:
    d=Path(t)
    for part in ['reference','P11.lock.json']:
        (d/part).symlink_to(ROOT/part)
    shutil.copytree(KIT,d/'kit')
    for part in ['cities','build','review']:(d/part).mkdir()
    def run(step,ok=True):
        p=sp.run(PYTHON+[d/'kit/cli.py',step,'P54'],capture_output=True,text=True)
        if (p.returncode==0)!=ok:raise RuntimeError(p.stdout+p.stderr)
        print(step,'passed' if ok else 'expected rejection',p.stdout.splitlines()[-1:] if ok else '',flush=True)
    run('new');run('new',False);run('build');run('preview')
    good=hashes(d/'build/P54/port')
    run('film',False)
    file=d/'cities/P54/scene.py'
    file.write_text(file.read_text().replace('20,0,1)','20,0,2)'))
    run('build',False)
    assert good==hashes(d/'build/P54/port')
    print('failed typology check preserved the last good bundle')
