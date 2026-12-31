"""33 • Wide single course. The covered forecastle stays below the rolled foot."""
jpCode,jpDeck,jpFlagStep,jpPanels=33,4.42,4.42,17
jpX,jpOffset=2.,.865
jpTop,jpFoot,jpWidth=22.05,9.25,17.60
jpNobori=(-14.42,18.85,0)
jpStreamer=(jpX,26.25,0)
jpBindings=[(x,5.34,z) for x in (9.30,-3.40) for z in (-3.36,3.36)]
if 'root' not in globals():
 from pathlib import Path
 root=Path(__file__).resolve().parent
 variant='tekko'
exec(compile((root/'wasen.py').read_text(),str(root/'wasen.py'),'exec'))
