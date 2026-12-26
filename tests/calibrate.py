import subprocess,re,sys
sys.path.insert(0,'tests'); import numpy as np
from loudness import *
T=[-13.0,-20.0,-24.0,-23.5,-17.0,-21.5,-23.5,-24.0]
P='core/gains.h'
g=[float(x) for x in re.findall(r'([\d.]+)f',open(P).read())]
for it in range(5):
    open(P,'w').write('/* made with tests/calibrate.py: how loud each one is heard (K weighting), a lane at LEVEL 90 and velocity 100 */\n'+''.join('%.4ff,%s'%(x,'\n' if i%8==7 else ' ') for i,x in enumerate(g)))
    subprocess.check_call('gcc -std=gnu99 -O2 core/*.c tests/loudness.c -lm -o /tmp/d2 && /tmp/d2 /tmp/new.raw',shell=True)
    R=[an(x) for x in load('/tmp/new.raw')]
    if it==4: break
    for i,(pk,k,h) in enumerate(R):
        ear=max(k, h+3); up=T[i//8]-ear
        up=min(up,(-4.5 if i<8 or N[i] in("DUST","CLICK","VINYL") else -7)-pk) ; g[i]*=10**(up/20)
for i,(a,b,c) in enumerate(R): print('%-6s %-6s peak %6.1f laut %6.1f klein %6.1f'%(G[i//8],N[i],a,b,c), 'x%.2f'%g[i])
