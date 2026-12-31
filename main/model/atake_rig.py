"""31 • Broad fifteen-panel square course and a high stern standard.
The fixed brace bitts are built into the gallery bulwarks in atake_castle."""
jpCode,jpDeck,jpFlagStep,jpPanels=31,4.28,4.28,15
jpX,jpOffset=2.,.804
jpTop,jpFoot,jpWidth=22.40,9.20,16.50
jpNobori=(-14.42,17.40,0)
jpStreamer=(jpX,26.60,0)
jpBindings=[(x,5.20,z) for x in (9.30,-3.40) for z in (-3.05,3.05)]
if 'root' not in globals():
 from pathlib import Path
 root=Path(__file__).resolve().parent
 variant='seki' if jpCode==30 else 'atake'
exec(compile((root/'wasen.py').read_text(),str(root/'wasen.py'),'exec'))
