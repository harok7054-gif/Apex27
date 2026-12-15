"""Fit MIT-licensed geographic centre lines to historical timing reference laps.
Python 3.7+, no third party libraries. See Data/SOURCES.md."""
import math, json, pathlib, bisect
ROOT = pathlib.Path(__file__).resolve().parents[1]
CACHE = ROOT / 'Tools' / 'cache'
def load(name):
    return json.loads((CACHE/name).read_text(encoding='utf8'))
# geo index, timing id, venue, track, local race date/time, sprint, pit side, theme, elevation amplitude
rounds=[
 (1,'sakhir','Bahrain','Bahrain International','03-14 18:00',1,1,0,5),
 (30,'jeddah','Saudi Arabia','Jeddah Corniche','03-21 21:00',0,-1,1,1),
 (0,'melbourne','Australia','Albert Park','04-04 15:00',1,1,2,2),
 (15,'suzuka','Japan','Suzuka','04-11 15:00',1,1,3,12),
 (2,'shanghai','China','Shanghai International','04-18 15:00',0,1,2,3),
 (31,'miami','Miami','Miami International','05-02 16:00',0,-1,2,1),
 (5,'montreal','Canada','Gilles Villeneuve','05-23 15:00',1,1,3,2),
 (4,'monte-carlo','Monaco','Circuit de Monaco','06-06 15:00',1,1,4,5),
 (22,'portimao','Portugal','Algarve / Portimao','06-20 15:00',0,1,3,12),
 (8,'silverstone','Great Britain','Silverstone','07-04 15:00',1,1,2,4),
 (7,'spielberg','Austria','Red Bull Ring','07-11 15:00',0,1,3,21),
 (11,'spa-francorchamps','Belgium','Spa-Francorchamps','07-25 15:00',0,1,3,26),
 (10,'hungaroring','Hungary','Hungaroring','08-01 15:00',0,1,3,8),
 (12,'monza','Italy','Monza','09-05 15:00',1,1,3,2),
 (33,'madring','Spain','MADRING','09-12 15:00',0,-1,4,4),
 (34,'baku','Azerbaijan','Baku City','09-26 15:00',0,-1,4,5),
 (25,'istanbul','Turkiye','Istanbul Park','10-03 15:00',0,-1,3,12),
 (13,'singapore','Singapore','Marina Bay','10-10 20:00',0,-1,1,1),
 (16,'austin','United States','Circuit of the Americas','10-24 15:00',0,-1,3,10),
 (17,'mexico-city','Mexico','Hermanos Rodriguez','10-31 14:00',0,1,2,2),
 (18,'interlagos','Brazil','Interlagos','11-07 14:00',1,-1,3,10),
 (35,'las-vegas','Las Vegas','Las Vegas Strip','11-20 20:00',0,-1,1,2),
 (32,'lusail','Qatar','Lusail','12-05 19:00',1,1,0,1),
 (19,'yas-marina-circuit','Abu Dhabi','Yas Marina','12-12 17:00',1,1,0,2)]
def resample(points,n):
    p = list(points)
    if p[-1]!=p[0]: p.append(p[0])
    ds=[0]
    for a,b in zip(p,p[1:]): ds.append(ds[-1]+abs(b-a))
    def lerp(d):
        i=bisect.bisect_right(ds,d)-1
        return p[i]+(p[i+1]-p[i])*((d-ds[i])/(ds[i+1]-ds[i]))
    return [lerp(ds[-1]*i/n) for i in range(n)],ds[-1]
def normalized(p):
    mean=sum(p)/len(p)
    sd=math.sqrt(sum(abs(v-mean)**2 for v in p)/len(p))
    return [(v-mean)/sd for v in p]
def align(points, ref):
    # Compare centred, uniformly resampled closed paths up to translation, scale and rotation.
    n=256
    a=normalized(resample(points,n)[0])
    b=normalized(resample(ref,n)[0])
    def score(k,sign):
        return abs(sum(a[(k+sign*i)%n]*b[i].conjugate() for i in range(n)))/n
    quality,k,sign=max((score(k,sign), k, sign) for k in range(n) for sign in [1,-1])
    n2=len(points)
    a=normalized(points)
    def fine(shift):
        return abs(sum(a[(shift+sign*i*(n2//n))%n2]*b[i].conjugate() for i in range(n)))/n
    k=k*n2//n
    shift=max(range(k-32,k+33),key=fine)
    return [points[(shift+i*sign)%n2] for i in range(n2)],shift/n2,sign,quality
def make():
    geo=load('world.geojson')['features']
    timing={c['circuit_id']:c for c in load('timing.json')['circuits']}
    out=[]
    for index,key,venue,track,date,sprint,side,theme,amplitude in rounds:
        g=geo[index]
        coords=g['geometry']['coordinates']
        lon,lat=coords[0]
        p=[complex((x-lon)*math.cos(math.radians(lat)),lat-y)*111200 for x,y in coords]
        p,_=resample(p,4096)
        length=g['properties']['length']
        if key in timing:
            t=timing[key]
            length=t['fia_centreline_m'] or length
            length={'austin':5513,'lusail':5419}.get(key,length)
            ref=[complex(x,-y) for x,y in zip(t['track']['x'],t['track']['y'])]
            p,shift,sign,quality=align(p,ref)
            print('%-20s  shift %+5dm  direction %+2d  fit %.5f'%(key,((shift+.5)%1-.5)*length,sign,quality))
            sectors=[round(d*length/t['lap_length_m']) for d in t['sector_boundaries_m']]
        elif key=='portimao': sectors=[1461-270,2762+80]
        else: sectors=[round(1904*5338/5307)-108,round(3890*5338/5307)-82]
        # Gentle circular smoothing avoids unphysical tangent steps at survey vertices.
        for _ in range(16):
            p=[(p[i-1]+2*a+p[(i+1)%len(p)])*.25 for i,a in enumerate(p)]
        p,measure=resample(p,1024)
        unit=(p[6]-p[-6])/abs(p[6]-p[-6])
        p=[(v-p[0])/unit*(length/measure) for v in p]
        points=[(round(v.real*100),round(v.imag*100)) for v in p]
        out.append(dict(id=key,venue=venue,track=track,local='2027-'+date,sprint=sprint,
           pitSide=side,theme=theme,height=amplitude,length=length,sector=sectors,cm=points))
    target=ROOT/'Data'/'circuits.json'
    target.write_text(json.dumps(out,separators=(',',':')),encoding='utf8')
def generate():
    rows=json.loads((ROOT/'Data'/'circuits.json').read_text(encoding='utf8'))
    result=['// Generated by Tools/routes.py. See Data/CIRCUITS-LICENSE.txt.','inline constexpr Circuit calendar[24] = {']
    for t in rows:
        result.append('{"%s","%s","%s",%d,%d,%d,%d,%d,%d,%d,{' % (
            t['venue'],t['track'],t['local'],t['length'],*t['sector'],t['sprint'],t['pitSide'],t['theme'],t['height']))
        for i in range(0,len(t['cm']),16):
            result.append(''.join('{%d,%d},'%tuple(pt) for pt in t['cm'][i:i+16]))
        result.append('}},')
    result.append('};')
    (ROOT/'Source/Apex27/Core/Routes.inl').write_text('\n'.join(result)+'\n',encoding='utf8')
if __name__=='__main__':
    import sys
    if '--refresh' in sys.argv: make()
    generate()
