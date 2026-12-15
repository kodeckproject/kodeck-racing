from pathlib import Path
import random, math
r=random.Random(270)
root=Path(__file__).resolve().parents[1]/'KodeckRacing'
def write(name,arr):return 'static const uint8_t '+name+'['+str(len(arr))+']={\n'+',\n'.join(','.join(map(str,arr[i:i+32])) for i in range(0,len(arr),32))+'\n};\n'
asphalt=[]
for y in range(64):
 for x in range(64):
  # Periodic aggregate, compressed wheel paths and long tar seams.
  u=x*math.tau/64;v=y*math.tau/64
  grain=r.gauss(0,5.5)
  stone=3*math.sin(5*u+2*v)+2*math.cos(3*v-u)+2*math.sin(9*u-v)
  rubber=-9*math.exp(-((abs(x-32)-8+.5*math.sin(v))/2.4)**2)
  seam=-8 if x==int(17+math.sin(2*v)+.55*math.cos(5*v)) else 0
  asphalt.append(max(96,min(159,round(131+grain+stone+rubber+seam))))
# Separate 2x2 footprint for the horizon, identical indexing in both renderers.
distant=[]
for y in range(64):
 for x in range(64):
  distant.append(round(sum(asphalt[((y+j)&63)*64+((x+i)&63)] for i in [0,1] for j in [0,1])/4))
textures=[]
for kind in range(6):
 for y in range(32):
  for x in range(32):
   if kind==0: v=128+r.choice([-1,0,0,0,1]) # paint
   elif kind==1: v=105+42*math.exp(-((y-x*.19)%32-15)**2/3)+18*math.cos(y*math.tau/32) # glass reflection
   elif kind==2: v=127+17*(x%4==0)+17*(y%5==1)-13*(y%5==0) # lamp optics
   elif kind==3: v=105+25*((x//4+y//3)%2) # tire tread
   elif kind==4: v=125+17*math.sin(x*math.pi/4)+6*math.cos(y*math.pi/4) # metal
   else: v=102+34*((x+(y//2)%2)%3==0)+18*(y%3==0) # carbon / dark plastic
   textures.append(max(75,min(180,round(v))))
# Each plate uses a 16 by 8 design enlarged to one UV tile.
glyphs={
 'K':(5,5,6,5,5), '-':(0,0,7,0,0), '0':(7,5,5,5,7),
 '1':(2,6,2,2,7), '2':(7,1,7,4,7), '3':(7,1,7,1,7),
 '4':(5,5,7,1,1),'5':(7,4,7,1,7)}
for number in range(1,6):
 for y in range(32):
  for x in range(32):
   col,row=(x-1)//2,(y-3)//5
   cell,pixel=divmod(col,4)
   ink=False
   if 0<=row<5 and 0<=cell<4 and pixel<3:
    ink=glyphs[('K-0'+str(number))[cell]][row] & (4>>pixel)
   textures.append(12 if ink else (88 if x in (0,31) or y in (0,1,30,31) else 139))
(root/'K3DTextures.h').write_text('// Original generated grayscale maps. Included in K3D namespace.\n'+write('asphaltMap',asphalt)+write('asphaltFar',distant)+write('materialMaps',textures)+'''inline unsigned texel(float u,float v,int kind){int x=int(floorf(u*32.f))&31,y=int(floorf(v*32.f))&31;return materialMaps[kind*1024+y*32+x];}\ninline uint16_t modulate(uint16_t c,unsigned t){return uint16_t((min(31u,(((c>>11)&31u)*t+64)>>7)<<11)|(min(63u,(((c>>5)&63u)*t+64)>>7)<<5)|min(31u,((c&31u)*t+64)>>7));}\n''')
