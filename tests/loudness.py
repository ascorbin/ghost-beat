import numpy as np,sys,re
from scipy.signal import butter,sosfilt,lfilter
def load(f): return np.fromfile(f,'<i4').reshape(-1,172*256,2).mean(2)/8388608.
def K(x):  # BS.1770 shelf + RLB at 48k coefs approx ok for 44.1k
    x=lfilter([1.53512485958697,-2.69169618940638,1.19839281085285],[1,-1.69065929318241,.73248077421585],x)
    return lfilter([1,-2,1],[1,-1.99004745483398,.99007225036621],x)
hp=butter(4,250,'hp',fs=44100,output='sos')
def loud(y,n=int(.1*44100)):
    e=np.convolve(y*y,np.ones(n)/n,'valid')[::200]; return 10*np.log10(e.max()+1e-12)
def an(x): return 20*np.log10(abs(x).max()+1e-9),loud(K(x)),loud(sosfilt(hp,x))
src=open('core/inst.c').read(); N=re.findall(r'^    \{"(\w+)"',src,re.M); G="BODY SNAP TICK GLITCH LOW TONE DRIFT FIELD".split()
if __name__=='__main__':
    if len(sys.argv)<3:
        o=load('/tmp/old.raw')
        for i,x in enumerate(o): print('OM2',["BOOM","TSS","SUB","HAUS","SAW"][i//8],i%8,'peak %.1f  laut %.1f  kleiner LS %.1f'%an(x))
    for i,x in enumerate(load(sys.argv[1])): print(G[i//8],N[i],'peak %.1f  laut %.1f  kleiner LS %.1f'%an(x))
