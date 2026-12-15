"""Build the three indexed car meshes and tuning parts for Kodeck Racing.

Run with Python 3, no dependencies. The driving camera looks along +Z.
LOD 0 is for opponents at distance, 1 for the showroom and MAX, 2 for FAST.
Materials and baked corner normals use the existing RGB565 shader palette.
"""

import math
from pathlib import Path


OUTPUT = Path(__file__).resolve().parents[1] / "KodeckRacing" / "K3DMeshes.cpp"
VERTEX_LIMIT, FACE_LIMIT = 1350, 1120
PAINT, CARBON, GLASS, RED, TYRE, RIM, WHITE, BLACK, SKY, PEARL, STEEL, AMBER, PLATE = range(13)
GT, NEON, TITAN, RALLY, PHANTOM = range(5)


def blend(a, b, t):
    return tuple(x + (y - x) * t for x, y in zip(a, b))


def flip(p):
    x, y, z = p
    return -x, y, z


def sub(a, b):
    return tuple(x - y for x, y in zip(a, b))


def dot(a, b):
    return sum(x * y for x, y in zip(a, b))


def cross(a, b):
    return (a[1]*b[2] - a[2]*b[1], a[2]*b[0] - a[0]*b[2], a[0]*b[1] - a[1]*b[0])


def unit(v):
    scale = math.sqrt(dot(v, v))
    assert scale > 1e-8, v
    return tuple(x / scale for x in v)


def quantize(v):
    return tuple(round(x * 127) for x in v)


class Mesh:
    def __init__(self):
        self.v = []
        self.f = []
        self.index = {}
        self.stockwing = set()

    def vertex(self, point):
        key = tuple(round(q, 4) + 0.0 for q in point)
        if key not in self.index:
            self.index[key] = len(self.v)
            self.v.append(key)
        return self.index[key]

    def face(self, points, mat, mirror=False):
        # Tapered bands can end in a triangle. The renderer uses c == d for these.
        ids = list(dict.fromkeys(self.vertex(p) for p in points))
        assert len(ids) in (3, 4), points
        if len(ids) == 3:
            ids.append(ids[-1])
        else:
            # The diagonal matters at a wheel arch. Choose the split with
            # more nearly parallel triangle normals before baking either one.
            a, b, c, d = (self.v[j] for j in ids)
            ac = dot(unit(cross(sub(b, a), sub(c, a))), unit(cross(sub(c, a), sub(d, a))))
            if ac < .82:
                bd = dot(unit(cross(sub(c, b), sub(d, b))), unit(cross(sub(d, b), sub(a, b))))
                if bd > ac:
                    ids = ids[1:] + ids[:1]
        self.f.append((*ids, mat))
        if mirror:
            # Keep the same physical diagonal on both sides of a curved quad.
            self.face([flip(points[0]), *(flip(p) for p in points[:0:-1])], mat)

    def skin(self, a, b, materials, mirror=False):
        for j, mat in enumerate(materials):
            if mat is not None:
                k = (j + 1) % len(a)
                self.face([a[j], a[k], b[k], b[j]], mat, mirror)

# Profiles from rear to nose in metres. Body sections give z, half width, sill and deck.
# Roof sections give z, glazing half width and crown height.
specs = [
    ('VORTEX GT', [
        (-2.23,.856,.17,.89),(-2.01,.966,.145,.92),(-1.32,1.005,.135,.97),
        (-.53,.929,.14,.87),(.45,.91,.14,.814),(1.32,.972,.14,.842),
        (1.91,.893,.135,.672),(2.21,.757,.16,.634)],
     [(-1.70,.78,.95),(-1.22,.64,1.141),(-.72,.572,1.299),(-.34,.565,1.336),
      (.16,.574,1.30),(.55,.648,1.103),(.996,.75,.84)],.893,1.32,.36,0),
    ('NEON R', [
        (-2.072,.781,.198,.823),(-1.88,.893,.159,.874),(-1.253,.924,.15,.897),
        (-.52,.864,.152,.839),(.62,.854,.16,.811),(1.253,.912,.148,.839),
        (1.828,.844,.163,.72),(2.083,.717,.184,.663)],
     [(-1.507,.74,.88),(-1.14,.596,1.13),(-.776,.543,1.279),(-.29,.552,1.316),
      (.23,.587,1.286),(.6,.615,1.087),(.95,.727,.82)],.818,1.253,.329,0),
    ('TITAN V8', [
        (-2.36,.898,.216,.964),(-2.16,.981,.18,.968),(-1.407,.998,.165,.98),
        (-.665,.93,.165,.912),(.261,.923,.16,.887),(1.407,.966,.17,.94),
        (2.138,.934,.185,.843),(2.382,.862,.202,.787)],
     [(-1.73,.78,.97),(-1.27,.64,1.203),(-.923,.606,1.383),(-.524,.617,1.416),
      (-.099,.631,1.385),(.198,.682,1.157),(.561,.78,.911)],.89,1.407,.36,0),
    ('RALLY X', [
        (-1.909,.81,.252,1.014),(-1.735,.902,.208,1.023),(-1.193,.945,.198,.984),
        (-.39,.861,.197,.942),(.4,.862,.192,.902),(1.193,.931,.193,.883),
        (1.75,.843,.217,.737),(1.976,.751,.228,.678)],
     [(-1.705,.751,1.01),(-1.633,.679,1.279),(-1.516,.629,1.524),(-.821,.646,1.559),
      (.084,.646,1.511),(.466,.681,1.236),(.819,.751,.913)],.83,1.193,.347,0),
    ('PHANTOM RS', [
        (-2.297,.858,.146,.741),(-2.047,.995,.126,.783),(-1.393,1.048,.118,.872),
        (-.64,.934,.129,.748),(.584,.926,.127,.706),(1.393,1.003,.115,.777),
        (1.97,.91,.138,.535),(2.23,.733,.142,.433)],
     [(-1.44,.63,.818),(-.994,.527,1.011),(-.537,.496,1.15),(-.091,.511,1.18),
      (.339,.528,1.147),(.768,.594,.952),(1.22,.719,.728)],.928,1.393,.34,0),
]


def interp(rows, z):
    for a, b in zip(rows, rows[1:]):
        if z <= b[0]:
            return blend(a[1:], b[1:], max(0, (z - a[0]) / (b[0] - a[0])))
    return rows[-1][1:]


def shell(m, idx, body, cabin, axle, radius, showroom):
    tail, nose = body[0][0], body[-1][0]
    rear, front = cabin[0][0], cabin[-1][0]
    stations = {tail, nose, rear, front}
    steps = (0, .54, .929, 1.073, 1.11) if showroom else (0, .76, 1.11)
    for center in (-axle, axle):
        for sign in (-1, 1):
            for q in steps:
                z = center + sign*q*radius
                if min(abs(z-p) for p in stations) > .009:
                    stations.add(z)
    for z in [tail+.222, nose-.261, cabin[3][0], cabin[5][0]]:
        if min(abs(z-p) for p in stations) > (.032 if showroom else .25):
            stations.add(z)

    rows = []
    for z in sorted(stations):
        w, sill, deck = interp(body, z)
        q = abs(abs(z)-axle)/radius
        bottom = radius * interp([(0,2.095),(.54,1.946),(.76,1.797),(.929,1.56),
                                  (1.073,1.082),(1.11,sill/radius)], q)[0]
        flare = max(0, min(1, (1.26-q)*6.5))
        h = max(deck, bottom+.082)
        dz = 1 if z == tail else -1 if z == nose else 0
        y = h-bottom
        width = (.824,.861,.867,.888,.749)[idx]
        row = [
            (w*(.882+.122*flare), bottom, z+dz*.071),
            (w*(.957+.055*flare), bottom+y*.245, z-dz*.017),
            (w*(.946+.05*flare), bottom+y*.571, z+dz*.018),
            (w, bottom+y*.871, z+dz*.061),
            (w*.964, h+.003, z+dz*.128),
            (w*width, deck-.019, z+dz*.169)]
        if not showroom and not dz:
            row[1] = row[0]
            row[4] = row[3]
        rows.append(row)

    for a,b in zip(rows,rows[1:]):
        z0,z1 = a[-1][2], b[-1][2]
        mid = (z0+z1)*.5
        arch = abs(abs(mid)-axle) < radius*1.11
        if arch:
            u,v = a[0], b[0]
            ax = interp(body,math.copysign(axle,mid))[0]*.72
            m.face([u,v,(ax,v[1],v[2]),(ax,u[1],u[2])], BLACK, True)
        for i in range(5):
            if a[i] == a[i+1] and b[i] == b[i+1]:
                continue
            mat = PAINT
            if i == 0 and not arch and abs(mid)<axle:
                mat = CARBON
            u,r,s,v = a[i],a[i+1],b[i+1],b[i]
            if i==1 and idx in (GT,PHANTOM) and -axle+radius*1.11 <= mid < cabin[3][0]:
                cut = .86 if idx == PHANTOM else .66
                p,q = blend(u,v,.29),blend(r,s,cut)
                m.face([u,r,q,p],CARBON,True)
                u,r = p,q
            if showroom and i in (1,2,3) and any(abs(z0-cabin[k][0])<.001 for k in (3,5)):
                p,q = blend(u,v,.016/(z1-z0)),blend(r,s,.016/(z1-z0))
                m.face([u,r,q,p],CARBON,True)
                u,r = p,q
                if i==2 and abs(z0-cabin[3][0])<.001:
                    def handle(t,d):
                        x,y,z = blend(u,r,t)
                        return x+.016,y,z+d
                    m.face([handle(.52,.05),handle(.71,.061),handle(.71,.228),handle(.52,.21)],CARBON,True)
            m.face([u,r,s,v],mat,True)
        if z1 <= rear or z0 >= front:
            u,v = a[-1],b[-1]
            if showroom:
                def crown(p):
                    return 0,p[1]+.019,p[2]
                m.face([u,crown(u),crown(v),v],PAINT,True)
            else:
                m.face([u,flip(u),flip(v),v],PAINT)

    for center in (-axle, axle):
        x = interp(body, center)[0] * .72
        lo,hi = center-1.11*radius,center+1.11*radius
        m.face([(x,.177,lo),(x,2.12*radius,lo),(x,2.12*radius,hi),(x,.177,hi)],BLACK,True)
    return rows[0],rows[-1],[r[-1] for r in rows if rear <= r[-1][2] <= front]


def canopy(m,idx,cabin,rail,showroom):
    top = []
    for i,(z,w,h) in enumerate(cabin):
        if i in (0,6):
            p = rail[0 if i==0 else -1]
            c = (0,p[1]+(.019 if showroom else 0),p[2])
            e = blend(p,c,.15)
        else:
            p = (w+.047,h-.046,z)
            e = (w-.021,h-.011,z)
            c = (0,h,z+(-.052 if i<3 else .052 if i>3 else 0))
        top.append((p,e,c))
    for i,(a,b) in enumerate(zip(top,top[1:])):
        mat = GLASS if i in (0,1,4,5) else PAINT
        m.skin(a,b,(PAINT,mat),True)
    stations = [p[0] for p in cabin[1:6]]
    if idx==RALLY:
        stations.extend((-.55,-.455))
    for z in stations:
        for j,(a,b) in enumerate(zip(rail,rail[1:])):
            if a[2]+.01 < z < b[2]-.01:
                rail.insert(j+1,blend(a,b,(z-a[2])/(b[2]-a[2])))
                break
    def roof(z):
        return interp([(p[2],*p) for p,_,_ in top],z)
    for a,b in zip(rail,rail[1:]):
        r,s = roof(a[2]),roof(b[2])
        mid = (a[2]+b[2])*.5
        if mid < cabin[1][0]:
            m.face([a,r,s,b],PAINT,True)
            continue
        if abs(a[2]-cabin[1][0])<.011:
            cut = (.76,.4,.81,.77,.82)[idx]
            p,q = blend(a,b,cut),blend(r,s,.21)
            m.face([a,r,q,p],PAINT,True)
            a,r = p,q
        if idx==RALLY and -.55 <= mid < -.455:
            m.face([a,r,s,b],CARBON,True)
            continue
        if abs(a[2]-cabin[3][0])<.011 and idx!=RALLY:
            f=min(.92,.047/(b[2]-a[2]))
            p,q = blend(a,b,f),blend(r,s,f)
            m.face([a,r,q,p],CARBON,True)
            a,r = p,q
        if showroom:
            p,q = blend(a,r,.067),blend(b,s,.067)
            m.face([a,p,q,b],CARBON,True)
            a,b = p,q
        m.face([a,r,s,b],GLASS,True)


def fascia(m,idx,ring,front,showroom):
    sill,chin,belt,brow,crest,deck = ring
    def patch(a,b,bounds,colors):
        # Curved bumper corners taper away from the straight central stamping.
        def point(p,x):
            return p[0]*x,p[1],p[2]+(-1 if front else 1)*.121*(max(0,(abs(x)-.57)/.43)**2-1)
        cuts = [(x,x) if isinstance(x,(int,float)) else x for x in bounds]
        assert len(cuts)==len(colors)+1
        for ((u,v),(s,t)),color in zip(zip(cuts,cuts[1:]),colors):
            center = u==v==0
            quad = [point(a,s),point(a,-s if center else u),point(b,-t if center else v),point(b,t)]
            m.face(quad[::-1] if front else quad,color,not center)
    def cap():
        # Return the lip to the bonnet edge.
        a = (0,deck[1]+(.019 if showroom else 0),deck[2])
        b = (0,deck[1],deck[2]+(.121 if front else -.121))
        c = (.57*deck[0],deck[1],b[2])
        for q in ([deck,c,b,a],):
            m.face(q[::-1] if front else q,PAINT,True)
    if front:
        # Brake ducts and the upper light units are part of the outer skin.
        lower = blend(sill,chin,.24)
        patch(sill,lower,(0,.57,.85,1),(CARBON,CARBON,PAINT))
        a,b,c = ((.56,.48,.41),(.42,.52,.56),(.52,.46,.39),
                 (.49,.56,.47),(.19,.28,.14))[idx]
        duct = (.632,.685,.647,.705,.395)[idx]
        patch(lower,chin,(0,(a,b),duct,(.92,.865),1),(BLACK,PAINT,CARBON,PAINT))
        patch(chin,belt,(0,(b,c),(duct,duct+.068),(.865,.941),1),(CARBON,PAINT,BLACK,PAINT))
        line = blend(belt,brow,(.35,.20,.12,.19,.27)[idx])
        lens = blend(line,brow,.61)
        if idx==GT:
            patch(belt,line,(0,.52,.8,1),(PAINT,PAINT,PAINT))
            patch(line,lens,(0,(.39,.51),(.61,.67),(.85,.96),1),(PAINT,BLACK,WHITE,CARBON))
            patch(lens,brow,(0,(.51,.59),(.96,.982),1),(PAINT,SKY,BLACK))
            patch(brow,crest,(0,(.59,.78),(.982,.902),1),(PAINT,WHITE,PAINT))
        elif idx==NEON:
            patch(belt,line,(0,(.56,.42),.63,.93,1),(CARBON,PAINT,BLACK,PAINT))
            patch(line,lens,(0,.42,.56,(.62,.675),.89,.94,1),
                  (PAINT,PAINT,WHITE,SKY,BLACK,PAINT))
            patch(lens,brow,(0,.5,(.56,.66),.94,1),(PAINT,BLACK,WHITE,PAINT))
            patch(brow,crest,(0,.66,(.94,.83),1),(PAINT,SKY,PAINT))
        elif idx==TITAN:
            patch(belt,line,(0,.48,.83,1),(PAINT,PAINT,PAINT))
            patch(line,brow,(0,(.43,.5),(.48,.55),.71,.953,1),
                  (BLACK,STEEL,CARBON if showroom else WHITE,CARBON if showroom else WHITE,PAINT))
            patch(brow,crest,(0,.50,.92,1),(PAINT,PAINT,PAINT))
        elif idx==RALLY:
            patch(belt,line,(0,.44,.53,.9,1),(PAINT,PAINT,PAINT,PAINT))
            patch(line,lens,(0,(.39,.485),.56,.7,.87,.96,1),
                  (BLACK,PAINT,WHITE,SKY,WHITE,PAINT))
            patch(lens,brow,(0,.485,.56,.94,1),(CARBON,PAINT,WHITE,PAINT))
            patch(brow,crest,(0,.56,(.94,.79),1),(PAINT,CARBON,PAINT))
        else:
            patch(belt,line,(0,.31,.49,.93,1),(PAINT,PAINT,CARBON,PAINT))
            patch(line,lens,(0,(.31,.53),(.48,.73),(.93,.99),1),(PAINT,WHITE,CARBON,PAINT))
            patch(lens,brow,(0,(.53,.73),(.73,.85),(.99,.967),1),(PAINT,WHITE,SKY,CARBON))
            patch(brow,crest,(0,(.73,.79),(.967,.94),1),(PAINT,WHITE,PAINT))
        patch(crest,deck,(0,.57,.91,1),(PAINT,PAINT,PAINT))
        cap()
        if showroom and idx in (TITAN,RALLY):
            # Twin round projectors on the V8, low driving lamps on Rally.
            def projector(cx,cy,cz,radius):
                def circle(r,z):
                    return [(cx+r*math.cos(i*math.pi/4),cy+r*math.sin(i*math.pi/4),z)
                            for i in range(8)]
                rim = circle(radius,cz)
                optic = circle(radius*.755,cz+.016)
                # The outer edge of the housing returns into the swept fender.
                base = circle(radius*.96,cz-.135)
                m.skin(base,rim,(BLACK,)*8,True)
                m.skin(rim,optic,(STEEL,RIM,RIM,STEEL,STEEL,STEEL,STEEL,STEEL),True)
                m.face(optic[:4],WHITE,True)
                m.face([optic[0],optic[3],optic[4],optic[7]],WHITE,True)
                m.face(optic[4:],SKY,True)
            if idx == TITAN:
                projector(.536,.5*(line[1]+brow[1]),line[2]+.109,.081)
                projector(.708,.5*(line[1]+brow[1]),line[2]+.079,.079)
            else:
                projector(.566,chin[1]+.011,chin[2]+.101,.068)
        if showroom:
            for t in ((.17,.54,.88) if idx!=PHANTOM else (.5,)):
                x,y,z = blend(chin,belt,t)
                w = x*(b+(c-b)*t)*.92
                p,q = (w,y-.006,z+.128),(w,y+.006,z+.129)
                m.face([flip(p),p,q,flip(q)],STEEL if idx==TITAN else CARBON)
        return
    lo,hi = ((.49,.746),(.573,.774),(.503,.799),(.572,.782),(.095,.36))[idx]
    patch(sill,chin,(0,lo,hi,.894,1),(BLACK,CARBON,CARBON,PAINT))
    # Chamfered metal exhausts, open to a deep graphite bore.
    x = (lo+hi)*.5*chin[0]
    y = (sill[1]+chin[1])*.5
    def outlet(scale):
        return [(x+dx*(hi-lo)*sill[0]*.49*scale,y+dy*.059*scale,
                 chin[2]-.147) for dx,dy in [(1,-1),(-1,-1),(-.78,1),(.78,1)]]
    outer,inner = outlet(1),outlet(.725)
    m.skin(outer,inner,(STEEL,RIM,RIM,STEEL),True)
    m.face(inner,BLACK,True)
    if idx != PHANTOM:
        for x in (.12,.288):
            m.face([(x+.029,sill[1]-.018,sill[2]-.157),(x,sill[1]-.018,sill[2]-.157),
                    (x,chin[1],chin[2]-.13),(x+.018,chin[1],chin[2]-.13)],STEEL,True)
    # One UV rectangle per car, ordered BR BL TL TR, plus a recessed frame.
    if showroom:
        # Bumper return, shoulder reflectors and painted crease below the boot.
        ledge = blend(chin,belt,.67)
        ledge = (ledge[0]+.018,ledge[1],ledge[2]-.033)
        strip = blend(ledge,belt,.27)
        patch(chin,ledge,(0,(.39,.333),.57,(.71,.59),(.88,.925),1),
              (CARBON,PAINT,PAINT,PAINT,PAINT))
        patch(ledge,strip,(0,(.333,.329),.59,.66,.872,.925,1),
              (CARBON,PAINT,PAINT,RED,PAINT,PAINT))
        patch(strip,belt,(0,(.329,.31),.57,.872,1),(CARBON,PAINT,PAINT,PAINT))
    else:
        patch(chin,belt,(0,(.39,.31),.57,.836,1),(CARBON,PAINT,PAINT,PAINT))
    y = (chin[1]+belt[1])*.5
    z = min(chin[2],belt[2])-.155
    a,b = (.222,y-.059,z),(.222,y+.059,z+.009)
    surround = [(.246,y-.078,z+.006),(-.246,y-.078,z+.006),
                (-.246,y+.078,z+.015),(.246,y+.078,z+.015)]
    plate = [a,flip(a),flip(b),b]
    m.skin(surround,plate,(BLACK,STEEL,BLACK,STEEL))
    m.face(plate,PLATE)
    low,high = blend(belt,brow,.226),blend(belt,brow,.886)
    mid = blend(low,high,.545)
    patch(belt,low,(0,.35,.57,.877,1),(PAINT,PAINT,PAINT,PAINT))
    # Polished kite at the trunk release, set proud of the black lens mask.
    x,y,z = mid
    m.face([(.086,y,z-.146),(0,y-.046,z-.154),(0,y+.045,z-.154)],RIM,True)
    if idx==GT:
        patch(low,mid,(0,(.39,.297),.52,.766,(.91,.982),1),(BLACK,RED,CARBON,RED,BLACK))
        patch(mid,high,(0,(.297,.227),.52,.766,.982,1),(BLACK,RED,RED,RED,BLACK))
    elif idx==NEON:
        patch(low,mid,(0,.33,.62,(.72,.821),.962,1),(PAINT,CARBON,RED,AMBER,BLACK))
        patch(mid,high,(0,.33,.62,.962,1),(RED,RED,RED,BLACK))
    elif idx==TITAN:
        bars = [(.319,.37),(.454,.493),(.544,.584),(.676,.709),(.749,.782),(.888,.93)]
        patch(low,high,(0,*bars,1),(BLACK,RED,BLACK,RED,BLACK,RED,BLACK))
    elif idx==RALLY:
        patch(low,mid,(0,.555,(.739,.665),.92,1),(PAINT,BLACK,RED,BLACK))
        patch(mid,high,(0,.555,.665,.92,1),(PAINT,RED,RED,AMBER))
    else:
        patch(low,mid,(0,.129,.421,(.799,.616),.955,1),(RED,BLACK,CARBON,RED,BLACK))
        patch(mid,high,(0,(.341,.16),.616,.955,1),(BLACK,RED,RED,BLACK))
    patch(high,brow,(0,.57,.91,1),(BLACK,BLACK,BLACK))
    patch(brow,crest,(0,.57,.91,1),(PAINT,PAINT,PAINT))
    patch(crest,deck,(0,.57,.91,1),(PAINT,PAINT,PAINT))
    cap()



def wheel(m, x, z, radius, showroom, idx):
    # One side, mirrored. Tyre and rim share a contour, with the rim recessed
    # into the shoulder and a second machined lip only at showroom distances.
    n = (15, 12, 15, 16, 15)[idx] if showroom else 8
    outside, inside = x + .107, x - .165
    tyre = (.736, .705, .707, .655, .774)[idx]

    # Thin swept vanes on the compact, chunky five-spokes on the muscle
    # car, a multi-spoke rally casting and a split star on the flagship.
    pitch = (3, 2, 3, 2, 3)[idx]
    neck = ((0,.51,1.12),(0,.43),(0,1.23,1.57),(0,.72),(0,.44,1.12))[idx]
    def loop(at, scale, alloy=False, twist=0):
        points = []
        for i in range(n):
            phase = (i//pitch)*pitch+neck[i%pitch]+twist if alloy else i
            if not showroom and scale==tyre:
                # The two edges of each FAST spoke meet the existing sidewall.
                # Vary the width by casting without adding another rim loop.
                spread = (.32,.30,.45,.39,.27)[idx]
                phase += (spread-.5) if i%2 else (.5-spread)
            angle = 2*math.pi*phase/n
            points.append((at, radius*(1 + scale*math.cos(angle)), z + radius*scale*math.sin(angle)))
        return points

    tread = loop(outside-.02, 1)
    inner = loop(inside, 1)
    rim = loop(outside, tyre)
    bore = loop(outside-.012, tyre*.85, True) if showroom else None
    cap = loop(outside+.023, tyre*.235, True, (.38,-.55,.18,.01,.58)[idx]) if showroom else None
    for i in range(n):
        j = (i + 1) % n
        if i not in (0, n-1):
            m.face([inner[i], inner[j], tread[j], tread[i]], TYRE, True)
        m.face([tread[i], tread[j], rim[j], rim[i]], TYRE, True)
        if not showroom:
            hub = (outside+.014,radius,z)
            m.face([rim[i],rim[j],hub],RIM if i%2==0 else BLACK,True)
            continue
        m.face([rim[i], rim[j], bore[j], bore[i]], RIM, True)
        mat = (RIM, STEEL, BLACK)[i%pitch] if pitch==3 else (RIM, BLACK)[i%2]
        m.face([bore[i],bore[j],cap[j],cap[i]],mat,True)
        if i%2==0:
            hub = (outside+.028,radius,z)
            arc = [cap[i],cap[j]]
            if i+2 <= n:
                arc.append(cap[(i+2)%n])
            m.face(arc+[hub],STEEL if idx!=TITAN else RIM,True)
    if showroom:
        half = radius*.102
        m.face([(outside+.032, radius+dy*half,z+dz*half)
                for dy,dz in ((1,0),(0,1),(-1,0),(0,-1))],CARBON if idx==TITAN else RIM,True)
    else:
        # Eight triangles and a single hub quad replace the old three quads.
        half=radius*.146
        m.face([(outside+.019,radius+dy*half,z+dz*half)
                for dy,dz in ((1,0),(0,1),(-1,0),(0,-1))],STEEL,True)


def aero(m, idx, body, replacement=False):
    if not specs[idx][-1] and not replacement:
        return
    start = len(m.f)
    back, w, _, base = body[0]
    z = back + (.19 if replacement else .22)
    y = (base + (.84 if idx == RALLY else .65) if replacement else
         (1.21, 1.01, 0, 1.57, 1.01)[idx])
    if idx == RALLY:
        z = back + .28
    span = w*(1.20 if replacement else (1.09, 1.04, 1, 1.10, 1.26)[idx])
    chord = .216 if replacement else (.15, .108, 0, .18, .157)[idx]
    upper = CARBON if replacement or idx in (NEON, PHANTOM) else PAINT
    # Swept pylons with distinct front and rear edges.
    u = span*.55
    foot = y-.22 if idx == RALLY and not replacement else base
    p = [(u-.045, foot, z), (u+.045, foot, z),
         (u+.045, foot, z+.15), (u-.045, foot, z+.15)]
    q = [(x, y+.01, depth-.09) for x, _, depth in p]
    m.skin(q, p, (CARBON, CARBON, CARBON, CARBON), True)

    def airfoil(t):
        outer = abs(t) > .9
        h = y - (.067 if outer and idx in (GT, RALLY) and not replacement else 0)
        c = chord*(.67 if outer and not replacement else 1)
        return [(t*span, h, z-c), (t*span, h+.062, z-c), (t*span, h+.041, z+c), (t*span, h, z+c)]

    a, b = airfoil(.77), airfoil(1)
    m.skin(airfoil(-.77), a, (CARBON, upper, upper))
    m.skin(a, b, (PAINT, PEARL, PAINT), True)
    if idx == PHANTOM or replacement:
        edge = [(span, y-.095, z-chord*1.21), (span, y+.14, z-chord*1.21),
                (span, y+.10, z+chord*.83), (span, y-.055, z+chord*1.22)]
        outer = [(span+.04, h, depth) for _, h, depth in edge]
        m.skin(edge, outer, (PAINT, PEARL, PAINT, CARBON), True)
        m.face(edge[::-1], CARBON, True)
        m.face(outer, PAINT, True)
    else:
        m.face(b, PAINT, True)
    if not replacement:
        m.stockwing.update(range(start, len(m.f)))


def mirrors(m, idx, body, cabin):
    z = cabin[-1][0] - .14
    w, _, h = interp(body, z)
    a = [(.80*w, h-.04, z-.04), (w*1.186, h+.036, z-.04),
         (w*1.224, h+.136, z-.04), (.982*w, h+.117, z-.04)]
    b = [(w + (x-w)*.74, h+.066+(y-h-.08)*.42, depth+.15) for x, y, depth in a]
    m.skin(a, b, (None, PAINT, PEARL, PAINT), True)
    inset = [blend(p,(1.104*w,h+.087,z-.063),.264) for p in a]
    m.skin(inset,a,(CARBON,PAINT,PAINT,CARBON), True)
    m.face(inset[::-1], GLASS, True)
    m.face(b, PAINT, True)


def distant(idx):
    # No tiny rim facets, lens cells or duplicated tyre edges. The three
    # visible tyre surfaces still reach the ground in the low-poly silhouette.
    _, body, cabin, x, axle, r, wing = specs[idx]
    m = Mesh()
    rows = []
    for z in (body[0][0], -axle, 0, axle, body[-1][0]):
        w, base, deck = interp(body, z)
        rows.append([(w*.88, base, z), (w, deck-.10, z), (w*.76, deck, z)])
    for a, b in zip(rows, rows[1:]):
        m.skin(a, b, (PAINT, PEARL), True)
        if a is rows[0]:
            m.face([a[-1],flip(a[-1]),flip(b[-1]),b[-1]],PAINT)
        else:
            m.face([a[-1], flip(a[-1]), flip(b[-1]), b[-1]], PAINT)

    def band(a, b, color):
        m.face([a, flip(a), flip(b), b], color)

    # Keep the light signatures wide enough to survive a 160x120 race.
    # A thin dark valance separates them from the road and the body paint.
    a, b, c = rows[0]
    low, high = blend(a,b,.505), blend(a,b,.832)
    diffuser = blend(a,b,.149)
    band(a,diffuser,CARBON)
    band(diffuser,low,PAINT)
    # A muted plate at grid distance, without a sampled texture.
    def tag(t):
        x,y,z = blend(a,b,t)
        return (.196,y,z-.013)
    band(tag(.255),tag(.395),STEEL)
    band(high,b,PAINT)
    band(b, c, PAINT)
    lights = (
        ((.30, .46, .89, 1), (BLACK, AMBER, RED, BLACK)),
        ((.65, .88, 1), (RED, AMBER, RED)),
        ((.24, .42, .50, .67, .75, .93, 1), (BLACK, RED, BLACK, RED, BLACK, RED, BLACK)),
        ((.55, .81, 1), (BLACK, RED, AMBER)),
        ((.13, .33, .90, 1), (RED, BLACK, RED, CARBON)),
    )
    def part(v, t):
        return (v[0]*t, v[1], v[2])
    x0 = 0
    for x1, color in zip(*lights[idx]):
        if x0 == 0:
            band(part(low, x1), part(high, x1), color)
        else:
            m.face([part(low, x1), part(low, x0), part(high, x0), part(high, x1)], color, True)
        x0 = x1
    a, b, c = rows[-1]
    band(b, a, CARBON)
    band(c, b, PAINT)
    path = []
    for i in (0, 2, len(cabin)-2, len(cabin)-1):
        z, w, y = cabin[i]
        base = interp(body, z)[2]-.026
        end = i in (0, len(cabin)-1)
        path.append(((w*.84 if end else w, base, z), (w*.84, base if end else y, z)))
    for i, ((a, b), (c, d)) in enumerate(zip(path, path[1:])):
        m.face([a, b, d, c], GLASS, True)
        band(b, d, PAINT if i == 1 else GLASS)
    for z in (-axle, axle):
        a = [(x+.065, 0, z-r*.68), (x+.029, 1.43*r, z-r*.92),
             (x+.029, 1.43*r, z+r*.92), (x+.065, 0, z+r*.68)]
        b = [(x-.15, h, depth) for _, h, depth in a]
        b[1] = b[2] = (x-.15, 1.78*r, z)
        m.face(a, TYRE, True)
        m.skin(b, a, (TYRE, None, TYRE), True)
    if wing:
        top = (1.24, 1.05, 0, 1.60, 1.04)[idx]
        z, w, *_ = body[0]
        a, b = (w, top, z+.07), (w, top, z+.36)
        c = (w, top-.06, z+.07)
        band(a, b, PEARL)
        band(c, a, CARBON)
        m.face([(w*.68, rows[0][-1][1], z+.14), (w*.53, rows[0][-1][1], z+.14),
                (w*.53, top-.03, z+.10), (w*.68, top-.03, z+.10)], CARBON, True)
        m.stockwing.update(range(len(m.f)-4, len(m.f)))
    return m


def factory_trim(m,idx,body,cabin,showroom):
    # Individual deck edges. A replacement wing takes the place of the lip.
    tail,width,_,height=body[0]
    start=len(m.f)
    if idx==RALLY:
        z,y,w,depth=-1.783,1.505,.713,.37
    else:
        z=tail+(.008,.066,.059,.02,-.018)[idx]
        y=height+(.048,.014,.028,0,.056)[idx]
        w=width*(.922,.877,.937,1,1.016)[idx]
        depth=(.274,.18,.206,.37,.31)[idx]
    def lip(x):
        rise=(.031 if idx==PHANTOM else -.038)*max(0,(abs(x)-.68)/.32)
        rear=z+.068*x*x
        top=y+rise
        return [(w*x,top-.053,rear+.014),(w*x,top,rear),
                (w*x,y-.036,z+depth),(w*x,y-.083,z+depth-.016)]
    inner,outer=lip(.68),lip(1.)
    lid=CARBON if idx==PHANTOM else PAINT
    m.skin(lip(-.68),inner,(CARBON,lid,PAINT,BLACK))
    m.skin(inner,outer,(CARBON,lid,PAINT,BLACK),True)
    m.face(outer,lid,True)
    # Third brake light in the trailing edge.
    p,q=(.184,y-.041,z+.024),(.184,y-.015,z+.021)
    m.face([p,flip(p),flip(q),q],RED)
    m.stockwing.update(range(start,len(m.f)))
    if not showroom:
        return
    if idx==RALLY:
        # Swept rear wiper anchored on the raised tailgate.
        m.face([(.27,1.081,-1.709),(-.356,1.107,-1.701),
                (-.369,1.139,-1.699),(.27,1.111,-1.709)],CARBON)
    if idx in (RALLY,TITAN):
        # Forward facing bonnet scoop set into the centre stamping.
        near,far=(1.03,1.525) if idx==RALLY else (.93,1.73)
        w=.294 if idx==RALLY else .358
        a=interp(body,near)[2]-.01
        b=interp(body,far)[2]+.086
        p,q=(w*.91,a,near),(w,b,far)
        lower=(w+.085,b-.144,far-.038)
        m.face([p,flip(p),flip(q),q],PAINT)
        m.face([p,q,lower,(w+.026,a-.071,near)],PAINT,True)
        m.face([flip(lower),lower,q,flip(q)],CARBON)
        p,q=(w*.83,b-.065,far+.004),(w*.75,b-.018,far+.012)
        m.face([flip(p),p,q,flip(q)],BLACK)
    if idx==PHANTOM:
        # Contrasting heat extraction slats on either side of the glass.
        for i in range(4):
            rear=-1.93+i*.109
            front=rear+.059
            def vent(z,x):
                return (x,interp(body,z)[2]+.02,z)
            m.face([vent(rear,.643),vent(rear,.215),vent(front,.247),vent(front,.651)],CARBON,True)


def make(idx, lod):
    if lod == 0:
        return distant(idx)
    _, body, cabin, x, axle, radius, _ = specs[idx]
    m = Mesh()
    rear, front, rail = shell(m, idx, body, cabin, axle, radius, lod == 1)
    fascia(m, idx, rear, False, lod == 1)
    fascia(m, idx, front, True, lod == 1)
    canopy(m, idx, cabin, rail, lod == 1)
    factory_trim(m,idx,body,cabin,lod==1)
    aero(m, idx, body)
    mirrors(m, idx, body, cabin)
    for z in (-axle, axle):
        wheel(m, x, z, radius, lod == 1, idx)
    return m


def kit(idx):
    _, body, _, x, axle, radius, _ = specs[idx]
    m = Mesh()
    length = axle - radius*1.08
    a = [(x-.13, .092, -length), (x+.129, .105, -length),
         (x+.072, .29, -length), (x-.13, .27, -length)]
    b = [(width, height, length) for width, height, _ in a]
    m.skin(a, b, (BLACK, CARBON, PEARL, CARBON), True)
    m.face(a[::-1], BLACK, True)
    m.face(b, BLACK, True)
    front, w, base, _ = body[-1]
    a = [(w*1.13, base-.135, front-.28), (w*.98, base-.135, front+.15),
         (w*.96, base-.057, front+.15), (w*1.12, base+.028, front-.28)]
    m.skin(a, [flip(p) for p in a], (BLACK, CARBON, PEARL, CARBON))
    m.face(a[::-1], CARBON, True)
    back, w, base, _ = body[0]
    a = [(w*.82, base-.085, back-.12), (w*.84, base+.025, back-.12),
         (w*.97, base+.033, back+.12), (w*.97, base-.085, back+.12)]
    m.skin([flip(p) for p in a], a, (CARBON, BLACK, CARBON, BLACK))
    m.face(a, CARBON, True)
    for x in (.12, .39):
        a = [(x*w, base-.131, back-.18), (x*w, base-.003, back-.18),
             (x*w, base-.003, back+.015), (x*w, base-.085, back+.015)]
        b = [(xx+.047, y, z) for xx, y, z in a]
        m.skin(a, b, (STEEL, CARBON), True)
        m.face(a[::-1], BLACK, True)
        m.face(b, BLACK, True)
    return m


def normals(m):
    # Both projected triangles contribute to the face normal. Otherwise,
    # highly tapered fenders can pop as their narrow end turns away.
    groups = (PAINT, CARBON, GLASS, RED, TYRE, RIM, PAINT, BLACK, GLASS, PAINT, STEEL, AMBER, PLATE)
    values = []
    adjacency = [[] for _ in m.v]
    for i, (a, b, c, d, mat) in enumerate(m.f):
        assert 0 <= mat < len(groups)
        va, vb, vc, vd = (m.v[j] for j in (a, b, c, d))
        n = cross(sub(vb, va), sub(vc, va))
        if c != d:
            other = cross(sub(vc, va), sub(vd, va))
            assert dot(unit(n), unit(other)) > -.1, (i, va, vb, vc, vd)
            n = tuple(x+y for x, y in zip(n, other))
        values.append(unit(n))
        for vertex in {a, b, c, d}:
            adjacency[vertex].append(i)

    # Smooth paint across the panels. Preserve hard gaps at the glass,
    # metal lips and wheel wells, without computing any normals on the ESP32.
    corners = []
    for i, (a, b, c, d, mat) in enumerate(m.f):
        channels = []
        for v in (a, b, c, d):
            near = [values[j] for j in adjacency[v]
                    if groups[m.f[j][4]] == groups[mat] and dot(values[i], values[j]) > .52]
            channels.extend(quantize(unit(tuple(map(sum, zip(*near))))))
        corners.append(channels)
    return list(map(quantize, values)), corners


def generate():
    meshes = {}
    for idx, spec in enumerate(specs):
        extra = Mesh()
        aero(extra, idx, spec[1], True)
        skirt = kit(idx)
        for lod in range(3):
            m = make(idx, lod)
            assert lod == 0 or sum(f[4] == PLATE for f in m.f) == 1
            assert len(m.v) + len(skirt.v) + len(extra.v) <= VERTEX_LIMIT
            assert len(m.f) + len(skirt.f) + len(extra.f) <= FACE_LIMIT
            meshes[f"m{idx}{lod}"] = m
        meshes[f"kit{idx}"] = skirt
        meshes[f"wing{idx}"] = extra
    return meshes


def write_meshes(meshes):
    lines = ['// Generated by tools/generate_models.py. Edit the profiles there.',
             '#include "Kodeck3D.h"', 'namespace K3D {']

    def array(kind, name, rows):
        lines.append(f'static const {kind} {name}[]={{')
        lines.extend('{' + ','.join(map(str, row)) + '},' for row in rows)
        lines.append('};')

    def ref(name):
        return ('{' + f'{name}v,{name}f,sizeof({name}v)/sizeof(Vec),'
                f'sizeof({name}f)/sizeof(Face),{name}n' + '}')

    for name, m in meshes.items():
        face_normals, corners = normals(m)
        array('Vec', name+'v', ([f'{x}f' for x in v] for v in m.v))
        array('CornerNormals', name+'n', corners)
        array('Face', name+'f', ((*face, *face_normals[i], int(i in m.stockwing))
                                for i, face in enumerate(m.f)))
        tris = sum(1 if c == d else 2 for a, b, c, d, mat in m.f)
        print(f'{name:>5}  {len(m.v):4d} vertices  {len(m.f):4d} faces  {tris:4d} triangles')

    lines.append('const Mesh models[5][3]={')
    for idx in range(5):
        lines.append('{' + ','.join(ref(f'm{idx}{d}') for d in range(3)) + '},')
    lines.append('};')
    for prefix in ('kit', 'wing'):
        lines.append('const Mesh ' + prefix + 's[5]={' +
                     ','.join(ref(f'{prefix}{idx}') for idx in range(5)) + '};')
    lines.append('} // namespace K3D')
    OUTPUT.write_bytes(('\n'.join(lines) + '\n').encode('ascii'))
    header = ('// Generated mesh declarations. Included inside namespace K3D.\n'
              '// LOD 0 = distant, 1 = showroom/MAX, 2 = FAST.\n'
              f'constexpr int MeshVertexLimit={VERTEX_LIMIT}, MeshFaceLimit={FACE_LIMIT};\n'
              'extern const Mesh models[5][3];\nextern const Mesh kits[5];\nextern const Mesh wings[5];\n')
    OUTPUT.with_suffix('.h').write_bytes(header.encode('ascii'))


if __name__ == '__main__':
    write_meshes(generate())
