"""30 • One transverse yard, a sliding parrel and narrow stitched panels.
This is the project's 35-unit loft. Later preserved Japanese sailing tools
informed the hoist, not the specification of any one original vessel."""
jpX=1.95
jpOffset=.804
jpTop=20.20
jpFoot=6.80
jpWidth=14.50
jpNobori=(-14.20,12.10,0)
jpStreamer=(jpX,24.40,0)
jpBindings=[(11.04,4.25,-1.07),(11.04,4.25,1.07),(-11.04,4.25,-1.07),(-11.04,4.25,1.07)]
jpCode,jpDeck,jpFlagStep,jpPanels=30,1.22,4.85,13
if 'root' not in globals():
 from pathlib import Path
 root=Path(__file__).resolve().parent
 variant='seki' if jpCode==30 else 'atake'
exec(compile((root/'wasen.py').read_text(),str(root/'wasen.py'),'exec'))
