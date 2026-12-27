import subprocess as sp, gzip, concurrent.futures as cf
from pathlib import Path as P
pub=P('public')
def zipbin(file):
 name=P(file)
 with name.open('rb') as src, (pub/name.name).open('wb') as out,gzip.GzipFile(filename='',fileobj=out,mode='wb',compresslevel=6,mtime=0) as z:
  import shutil
  shutil.copyfileobj(src,z)
def conv(job):
 n,size,maps=job
 a=np.memmap('data/'+n,mode='r',dtype='u1').reshape(maps,size,size,4)
 for i,layer in enumerate(a):
  web(n+str(i),layer,94)
def web(name,a,q):
 h,w=a.shape[:2]
 sp.run(['ffmpeg','-y','-loglevel','error','-f','rawvideo','-pixel_format','rgba','-video_size',f'{w}x{h}','-i','pipe:0','-frames:v','1','-c:v','libwebp','-quality',str(q),str(pub/(name+'.webp'))],input=a.tobytes(),check=True)
def mp3(n):
 args=[] if n=='Nocturne' else ['-f','s16le','-ar','24000','-ac','1']
 sp.run(['ffmpeg','-y','-loglevel','error',*args,'-i','data/'+n+('.wav' if not args else '.pcm'),'-c:a','libmp3lame','-q:a','2',str(pub/(n+'.mp3'))],check=True)
if __name__=='__main__':
 import sys
 with cf.ThreadPoolExecutor(4) as e:
  if 'data' in sys.argv:
   list(e.map(zipbin, (P('build')/n for n in P('web-files.txt').read_text().splitlines() if n.endswith('.bin'))))
  else:
   import numpy as np
   a=np.memmap('data/day.sky',mode='r',dtype='<f2').reshape(1024,4096,4)
   b=(np.clip(a.astype('f')/1.31,0,1)*255+.5).astype('u1');b[:,:,3]=255
   web('night',b,93)
   list(e.map(conv,[('base',1024,12),('bump',512,10)]))
   list(e.map(mp3,['Nocturne','lake','drain']))
