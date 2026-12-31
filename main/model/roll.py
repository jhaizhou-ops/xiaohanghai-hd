"""An independent surface for the exposed turn of cloth.
The free panel always keeps every row. UV.y in [-2,-1] identifies
the turn, UV.x outside [0,1] identifies triangular end sections.
A narrow rest strip keeps exported triangles non-degenerate."""
def roll_faces(edge,columns,triangle,far):
    turns=6 if far else 14
    def grid(i,n,wing):
        q=i/n
        if not wing:return q, (.25+.5*q if triangle else q)
        return (-1+q,.25*q) if wing<0 else (1+q,.75+.25*q)
    regions=([(-1,3 if far else 8),(0,columns),(1,3 if far else 8)]
             if triangle else [(0,columns)])
    for wing,n in regions:
        for i in range(n):
            for j in range(turns):
                pos=[];tex=[]
                for du,dv in ((0,0),(1,0),(1,1),(0,1)):
                    u,x=grid(i+du,n,wing)
                    v=-1-(j+dv)/turns
                    a,b,c=edge(x,0.)
                    pos.append((a,b+.024*v,c))
                    tex.append((u,v))
                yield pos,tuple(tex)
