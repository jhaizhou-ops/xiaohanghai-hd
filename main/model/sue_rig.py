"""32 • The game's two-mast trader. A sliding transverse course and
a separately sheeted Chinese battened sail. Dimensions are a design choice."""
jpCode,jpDeck,jpFlagStep,jpPanels=32,4.38,6.64,13
jpX,jpOffset=7.65,.822
jpTop,jpFoot,jpWidth=19.80,8.28,13.80
jpNobori=(-15.70,17.74,0)
jpStreamer=(jpX,24.0,0)
jpBindings=[(x,5.30,z) for x in (13.20,3.30) for z in (-3.27,3.27)]
exec(compile((root/'wasen.py').read_text(),str(root/'wasen.py'),'exec'))
sueCourse=rigging
aftRows=[(2.69,9.90,-8.56,11.27),(2.79,11.45,-8.76,13.12),
 (2.92,13.04,-8.84,15.01),(3.02,14.62,-8.78,16.92),
 (3.01,16.20,-8.47,18.81),(2.88,17.79,-7.98,20.71),
 (2.70,19.37,-7.32,22.55),(2.41,20.96,-6.25,24.18),
 (1.95,22.50,-4.70,25.70)]
sueBatten=[(-4.90,28.0,aftRows)]
exec(compile((root/'rig29.py').read_text(),str(root/'rig29.py'),'exec'))
def rigging():
 sueCourse()
 battenRig()
