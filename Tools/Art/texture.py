import numpy as np
from PIL import Image,ImageFilter
r=np.random.default_rng(947)
n=768
grain=r.normal(0,1,(n,n))
strokes=r.normal(0,1,(n,1))*0.5+r.normal(0,1,(1,n))*0.25
g=np.asarray(Image.fromarray(np.uint8(np.clip(128+grain*22,0,255))).filter(ImageFilter.GaussianBlur(.55)),dtype=float)
lines=np.asarray(Image.fromarray(np.uint8(np.clip(128+strokes*11+g-128,0,255))).resize((n,160)).resize((n,n)),dtype=float)-128
blob=np.asarray(Image.fromarray(np.uint8(r.uniform(0,255,(22,22)))).resize((n,n),Image.Resampling.BICUBIC).filter(ImageFilter.GaussianBlur(15)),dtype=float)
height=(g-128)*.010+lines*.045
gy,gx=np.gradient(height)
z=np.ones_like(g);norm=np.sqrt(gx*gx+gy*gy+z*z)
Image.fromarray(np.uint8(np.clip(np.stack([-gx/norm,gy/norm,z/norm],-1)*127+128,0,255))).save('stn_metal_normal.png')
rgb=np.array([153,113,74])[None,None,:]+lines[:,:,None]*.55+(blob[:,:,None]-128)*.06+(g[:,:,None]-128)*.09
Image.fromarray(np.uint8(np.clip(rgb,0,255))).save('stn_bronze_base.png')
Image.fromarray(np.uint8(np.clip(89+(blob-128)*.30+lines*.51+(g-128)*.12,36,170))).save('stn_bronze_roughness.png')
