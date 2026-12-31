def read_port(d):
    import numpy as np
    if (d/'cape.p32').is_file():
        p=np.fromfile(d/'cape.p32',dtype=[('geo','<f4',6),('colour','<f2',4)])
        return np.column_stack((p['geo'],p['colour']))
    return np.fromfile(d/'cape.vtx','f').reshape(-1,10)
