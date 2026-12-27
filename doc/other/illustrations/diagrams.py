# Draws the diagrams of the documentation, which are written in doc/source/figures
import os, math
OUT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "../../source/figures/")
INK, SOFT, LINE   = "#24303a", "#5b6975", "#dfe4ea"
REGION, REGION_L  = "#cfe2f6", "#3b7cb8"
KEEP, DROP, SEED  = "#14875f", "#cf3f52", "#f0932b"
SIDE_A, SIDE_B    = "#c2187a", "#2a9d34"

def text(x, y, s, size=15, color=INK, anchor="middle", weight="normal", extra=""):
    return f'<text x="{x}" y="{y}" font-size="{size}" fill="{color}" text-anchor="{anchor}" font-weight="{weight}" {extra}>{s}</text>'
def mono(x, y, s, size=15, color=INK, anchor="middle", weight="bold"):
    return text(x, y, s, size, color, anchor, weight, 'class="m"')
def path(d, color=INK, w=3, dash="", fill="none", extra=""):
    return f'<path d="{d}" stroke="{color}" stroke-width="{w}" fill="{fill}" stroke-linecap="round" stroke-linejoin="round"' + (f' stroke-dasharray="{dash}"' if dash else "") + f' {extra}/>'
def tube(d, color, w=6, dash="", extra=""):             # Streamline with a highlight, which looks like a tube
    return path(d, color, w, dash, extra=extra) + ("" if dash else path(d, "#ffffff", w*0.28, extra='opacity="0.45" transform="translate(-0.6,-1.2)"'))
def dot(x, y, color=INK, r=5): return f'<circle cx="{x}" cy="{y}" r="{r}" fill="{color}" stroke="#fff" stroke-width="1.5"/>'
def ellipse(x, y, rx, ry, fill=REGION, line=REGION_L, w=2, extra=""): return f'<ellipse cx="{x}" cy="{y}" rx="{rx}" ry="{ry}" fill="{fill}" stroke="{line}" stroke-width="{w}" {extra}/>'
def card(x, y, w, h): return f'<rect x="{x}" y="{y}" width="{w}" height="{h}" rx="12" fill="#f8f9fb" stroke="{LINE}" stroke-width="1.5"/>'
def group(x, y, s): return f'<g transform="translate({x},{y})">{s}</g>'
def arrow(x1, y1, x2, y2, color=INK, w=2, both=False):
    a = math.atan2(y2-y1, x2-x1);  L = 9
    def head(x, y, a): return f'<path d="M{x:.1f},{y:.1f} L{x-L*math.cos(a-0.42):.1f},{y-L*math.sin(a-0.42):.1f} L{x-L*math.cos(a+0.42):.1f},{y-L*math.sin(a+0.42):.1f} Z" fill="{color}"/>'
    t = lambda k: (x1+k*math.cos(a), y1+k*math.sin(a));  n = math.hypot(x2-x1, y2-y1);  p, q = t(6 if both else 0), t(n-6)
    return path(f"M{p[0]:.1f},{p[1]:.1f} L{q[0]:.1f},{q[1]:.1f}", color, w) + head(x2,y2,a) + (head(x1,y1,a+math.pi) if both else "")
def save(name, w, h, body, title):
    with open(OUT+name+".svg", "w") as f:
        f.write(f'<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 {w} {h}" width="{w}" height="{h}" role="img" font-family="Helvetica, Arial, sans-serif"><title>{title}</title>'
                f'<style>.m{{font-family:"DejaVu Sans Mono",Menlo,Consolas,monospace;letter-spacing:-0.4px}}</style><rect width="{w}" height="{h}" fill="#fff"/>{body}</svg>\n')
def legend(x, y, items):
    s = ""
    for kind, color, label, step in items:
        s += {"line": path(f"M{x},{y-5} h26", color, 5), "dash": path(f"M{x},{y-5} h26", color, 3.5, "1 7"), "dashed": path(f"M{x},{y-5} h26", color, 3.5, "7 7"), "dot": dot(x+13,y-5,color,6),
              "box": f'<rect x="{x+2}" y="{y-13}" width="22" height="15" rx="4" fill="{color}" stroke="{REGION_L}" stroke-width="1.5"/>'}[kind] + text(x+34, y, label, 14, SOFT, "start")
        x += step
    return s

def pathwayRules():
    rules = [("require_entry",1,1,0), ("require_exit",1,0,0), ("require_end_inside_A",0,1,0), ("discard_if_enters",0,0,1), ("discard_if_exits",0,1,1), ("discard_if_ends_inside",1,0,1)]
    b = ""
    for n, (name, *kept) in enumerate(rules):
        s = card(0,0,256,200) + mono(128,30,name) + ellipse(128,105,50,38)
        for d, k, end in zip(("M16,72 C70,80 95,100 128,98 S200,72 240,64", "M16,132 C60,136 90,126 124,120", "M16,174 C80,182 170,184 240,166"), kept, (None,(124,120),None)):
            s += tube(d, KEEP) if k else path(d, DROP, 3.5, "7 7")
            if end: s += dot(*end, KEEP if k else DROP, 6.5)
        b += group(8+264*(n%3), 8+208*(n//3), s)
    save("pathway_rules", 800, 456, b + legend(150,445,[("line",KEEP,"kept",95),("dashed",DROP,"discarded",130),("box",REGION,"region of the rule",170),("dot",SOFT,"end of a streamline",100)]), "Pathway rules")

def stopRules():
    b = ""
    for r, (event, cx) in enumerate((("entry",150),("exit",128))):
        for c, when in enumerate(("before","at","after")):
            y = 98;  rx = 62;  border = (cx+22-rx) if event == "entry" else (cx-4+rx)
            x = border + {"before":-13,"at":0,"after":13}[when]
            inside = "on the border" if when == "at" else ("inside" if (when == "after") == (event == "entry") else "outside")
            s  = card(0,0,256,186) + mono(128,30,f"stop_{when}_{event}") + ellipse(border+rx if event=="entry" else border-rx, y, rx, 42)
            s += path(f"M{x},{y} H246", SOFT, 3.5, "1 8") + tube(f"M18,{y} H{x}", KEEP) + dot(18,y,SEED,8) + dot(x,y,INK,6.5)
            s += text(128,168,f"end point is <tspan font-weight=\"bold\">{inside}</tspan>",15,SOFT)
            b += group(8+264*c, 8+194*r, s)
    save("stop_rules", 800, 428, b + legend(130,417,[("line",KEEP,"streamline",125),("dot",INK,"end point",115),("dash",SOFT,"cut part",110),("dot",SEED,"seed",85),("box",REGION,"region",100)]), "Stop rules")

def sides():
    b = mono(400,24,"-p require_entry_A region -p discard_if_enters_B region",14)
    cases = [("Kept","Only one side enters.",1,0,KEEP), ("Discarded","Both sides enter.",1,1,DROP), ("Discarded","No side enters.",0,0,DROP)]
    for n, (t, why, r, l, c) in enumerate(cases):
        s  = card(0,0,256,186) + ellipse(216,72,24,30) + ellipse(40,72,24,30) + ellipse(128,100,22,16,"#fde3c4",SEED)
        s += tube("M128,100 " + ("C160,98 185,90 216,72" if r else "C156,98 172,112 196,130"), SIDE_A if c==KEEP else SOFT) + tube("M128,100 " + ("C96,102 71,90 40,72" if l else "C100,102 84,114 60,130"), SIDE_B if c==KEEP else SOFT) + dot(128,100,SEED,7)
        if c == KEEP: s += text(170,82,"A",18,SIDE_A,weight="bold") + text(94,136,"B",18,SIDE_B,weight="bold")
        b += group(8+264*n, 36, s + text(128,28,t,16,c,weight="bold") + text(128,170,why,14,SOFT))
    b += text(400,252,"What is in the output when there is a seed?",15,INK,weight="bold")
    for n, (t, note) in enumerate((("default","Both sides"),("--oneSided","One side, starting from the seed point"),("--oneSided --skipSeed","One side, without the part in the seed"))):
        s  = card(0,0,256,150) + mono(128,28,t,14) + ellipse(118,82,34,24,"#fde3c4",SEED)
        L, R = "M112,82 C80,84 50,74 18,92", "C140,80 190,62 240,70"
        if n == 0: s += tube(L,KEEP) + tube("M112,82 "+R,KEEP)
        else: s += path(L,SOFT,3,"1 8")
        if n == 1: s += tube("M112,82 "+R,KEEP) + dot(112,82,INK,6)
        if n == 2: s += path("M112,82 L151,79",SOFT,3,"1 8") + tube("M151,79 C178,75 205,67 240,70",KEEP) + dot(151,79,INK,6)
        if n < 1:  s += dot(112,82,SEED,7)
        b += group(8+264*n, 264, s + text(128,136,note,13.5,SOFT))
    save("sides", 800, 452, b + legend(190,440,[("dot",SEED,"seed point",120),("box","#fde3c4","seed region",135),("box",REGION,"region of the rules",150)]), "Sides of a streamline")

def sheet():
    Y = lambda um: 150 - 55*um                          # 0 is the mesh, and the inner side is negative
    b  = card(8,8,784,392) + f'<rect x="90" y="{Y(0)}" width="620" height="110" fill="{REGION}"/>' + path(f"M90,{Y(0)} H710",REGION_L,4) + path(f"M90,{Y(-2)} H710",REGION_L,2,"6 6")
    for um in (1,0,-1,-2,-3): b += path(f"M80,{Y(um)} h10",SOFT,1.5) + text(74,Y(um)+5,f"{um} µm" if um else "0",14,SOFT,"end")
    for x in (400,): b += arrow(x,Y(0),x,Y(0)-48,REGION_L,2.5) + text(x+10,Y(0)-34,"normal",13.5,REGION_L,"start")
    b += text(400,40,"Outer side",16,INK,weight="bold") + text(400,378,"Inner side",16,INK,weight="bold") + text(400,Y(0)+20,"mesh",13.5,REGION_L) + text(400,Y(-1)+30,"sheet = the region",15,REGION_L,weight="bold")
    b += dot(400,Y(-1)+2,SEED,8) + text(414,Y(-1)+7,"seed",14,INK,"start")
    def side(x, down, tx, anchor):
        d = -1 if down else 1
        s = path(f"M{x},{Y(1.9) if down else Y(-3.75)} V{(Y(-3.55) if down else Y(1.9))}",KEEP,6,extra='opacity="0.35"') + arrow(x,Y(0.9*0+(-3.2 if down else 1.4))-(6 if down else -6),x,Y(-3.75 if down else 1.95),KEEP,5)
        P = {"before_entry":(1,-3), "at_entry":(0,-2), "after_entry":(-1,-1), "at_exit":(-2,0), "after_exit":(-3,1)}
        for k, v in P.items():
            um = v[0] if down else v[1];  s += dot(x,Y(um),INK,6.5)
            s += mono(tx,Y(um)+(-9 if um in (0,-2) else 5),"stop_"+k,13,INK,anchor,"normal") if k != "after_entry" else mono(tx,Y(um)-4,"stop_after_entry",13,INK,anchor,"normal") + mono(tx,Y(um)+14,"stop_before_exit",13,INK,anchor,"normal")
        return s
    b += side(140,True,154,"start") + side(660,False,646,"end")
    b += text(140,30,"from the outer side",13.5,KEEP) + text(660,30,"from the inner side",13.5,KEEP)
    save("sheet", 800, 408, b, "Open surfaces and surfaces used with 2D are 2 micrometer thick sheets")

def regions():
    blob = "M60,110 C50,70 90,48 130,56 S206,60 204,104 S170,150 130,146 S68,146 60,110 Z"
    arc  = "M56,132 C60,70 100,54 130,56 S206,74 204,132"
    top  = "M88,68 C104,57 118,56 130,56 S160,60 174,70"
    defs = f'<clipPath id="in"><path d="{blob}"/></clipPath><clipPath id="under"><path d="{arc} Z"/></clipPath><clipPath id="over"><path d="M0,0 H256 V160 H0 Z {arc} Z" clip-rule="evenodd"/></clipPath>'
    band = lambda d, clip: path(d,"#a9cdf0",18,extra=f'clip-path="url(#{clip})"').replace("round","butt")
    norm = lambda out: "".join(arrow(*(a if out else (a[0],a[1],2*a[0]-a[2],2*a[1]-a[3])),REGION_L,2) for a in ((78,79,60,62),(130,56,130,32),(183,79,201,62)))
    items = [("surf.vtk","Closed: the whole volume",path(blob,REGION_L,3,fill="#a9cdf0")),
             ("surf.vtk 2D","Closed: only the surface",path(blob,"none",0,fill="#fff")+band(blob,"in")+path(blob,REGION_L,3)),
             ("surf.vtk","Open: only the surface",band(arc,"under")+path(arc,REGION_L,3)+norm(True)),
             ("surf.vtk x,y,z,r","Disc: the part near the given point",path(arc,"#b9c2cb",3)+band(top,"under")+path(top,REGION_L,4)+path("M131,57 L163,82",INK,1.5)+dot(131,57,INK,4.5)+text(140,82,"r",15,INK,extra='font-style="italic"')+text(131,44,"x,y,z",13.5,INK)),
             ("surf.vtk label,3","Field: the part with the label",path("M56,132 C57,102 68,82 88,68","#8d99a5",5)+path("M174,70 C194,84 203,106 204,132","#d2b777",5)+band(top,"under")+path(top,REGION_L,5)+text(56,84,"1",15,SOFT)+text(131,44,"3",16,REGION_L,weight="bold")+text(205,84,"2",15,SOFT)),
             ("surf.vtk flipNormals","Inside and outside are swapped",band(arc,"over")+path(arc,REGION_L,3)+norm(False))]
    b = f"<defs>{defs}</defs>"
    for n, (cmd, note, s) in enumerate(items):
        b += group(8+264*(n%3), 8+202*(n//3), card(0,0,256,194) + mono(128,26,cmd,14) + group(0,10,s) + text(128,180,note,14,SOFT))
    save("regions", 800, 442, b + legend(150,432,[("box","#a9cdf0","region that is used",195),("line","#b9c2cb","part that is not used",0)]) + arrow(565,427,591,427,REGION_L,2) + text(599,432,"normal",14,SOFT,"start"), "Surface options")

def parameters():
    b = card(8,8,388,256) + text(202,34,"Steps and the probe",16,weight="bold")
    bez = lambda t, P: tuple((1-t)**3*P[0][i]+3*(1-t)**2*t*P[1][i]+3*(1-t)*t*t*P[2][i]+t**3*P[3][i] for i in (0,1))
    P = ((26,206),(90,200),(140,182),(214,142))
    b += tube(f"M{P[0][0]},{P[0][1]} C90,200 140,182 214,142",KEEP,8)
    q = [bez(t/12,P) for t in range(13)]
    b += "".join(f'<circle cx="{x:.1f}" cy="{y:.1f}" r="2.6" fill="#fff"/>' for x, y in q) + "".join(dot(round(x,1),round(y,1),INK,6.5) for x, y in q[::4])
    for k, e in enumerate(((290,58),(316,76),(334,100),(338,126),(330,154))): b += path(f"M214,142 Q254,122 {e[0]},{e[1]}", REGION_L if k==2 else "#a9c7e4", 4.5 if k==2 else 3)
    b += dot(214,142,INK,6.5) + arrow(222,164,340,116,INK,1.6,True) + mono(306,166,"probeLength",13.5) + text(352,70,"candidates",13.5,REGION_L)
    a, c = q[4], q[8];  b += arrow(a[0]-6,a[1]-17,c[0]-7,c[1]-17,INK,1.6,True) + mono(22,152,"writeStepSize",13.5,anchor="start")
    a, c = q[5], q[6];  b += path(f"M{a[0]:.1f},{a[1]+9:.1f} v12 M{c[0]:.1f},{c[1]+9:.1f} V{a[1]+21:.1f} M{a[0]:.1f},{a[1]+15:.1f} H{c[0]:.1f}",INK,1.6) + mono(122,a[1]+40,"stepSize",13.5)
    b += card(404,8,388,256) + text(598,34,"Model of the probe",16,weight="bold")
    Q, R = ((440,168),(510,162),(590,142),(680,98)), (-32,-11,11,32)
    b += f'<path d="M440,136 C510,130 590,110 680,66 L680,130 C590,174 510,194 440,200 Z" fill="#e3eefa"/>' + ellipse(440,168,11,32,"#cfe2f6",REGION_L,1.5) + ellipse(680,98,11,32,"#cfe2f6",REGION_L,1.5)
    for o in R: b += path(f"M440,{168+o} C510,{162+o} 590,{142+o} 680,{98+o}",REGION_L,3) + "".join(dot(round(bez(t/4,Q)[0],1),round(bez(t/4,Q)[1]+o,1),INK,4.2) for t in range(5))
    b += arrow(704,98,704,66,INK,1.6,True) + path("M697,98 h14 M697,66 h14",INK,1.3) + mono(696,54,"probeRadius",13.5)
    b += text(598,222,'<tspan class="m" font-weight="bold">probeCount</tspan>: number of lines (4 here)',14) + text(598,246,'<tspan class="m" font-weight="bold">probeQuality</tspan>: segments along each line (4 here)',14)
    b += card(8,272,784,186) + text(400,298,"Sharpest turn that is allowed",16,weight="bold")
    for x, r, t in ((190,24,"small"),(560,50,"large")):
        cy = 380
        b += f'<circle cx="{x}" cy="{cy}" r="{r}" fill="none" stroke="{SOFT}" stroke-width="1.5" stroke-dasharray="4 5"/>' + tube(f"M{x-130},{cy-r} H{x} A{r},{r} 0 0 1 {x},{cy+r} H{x-130}",KEEP,8) + path(f"M{x},{cy} L{x+r*0.82:.1f},{cy-r*0.57:.1f}",INK,1.8) + dot(x,cy,INK,3.8)
        b += text(x+r+18,cy+5,t+(' <tspan class="m" font-weight="bold">minRadiusOfCurvature</tspan>' if r < 40 else ""),14,anchor="start")
    save("parameters", 800, 466, b, "Tracking parameters")

HARP = {"BG":"#e9edf1","GM":"#b9b2ab","WM":"#fbf3e2","SUB":"#cdb4e6","CSF":"#9fd3ee","BS":"#f3c1a0"}
def constraints():
    BG, GM, WM = (HARP[k] for k in ("BG","GM","WM"))
    def tissue():
        s  = f'<rect x="1" y="1" width="386" height="238" rx="11" fill="{BG}"/>'
        s += path("M46,196 C30,190 32,150 34,110 C36,62 78,38 122,46 C140,50 146,78 158,78 S176,48 204,42 C262,34 350,50 354,110 C356,150 358,190 342,196 Z","none",0,fill=GM)
        s += path("M150,196 V236 H206 V196 Z","none",0,fill=HARP["BS"]) + path("M70,174 C58,160 58,130 60,114 C62,84 88,64 114,72 C136,80 142,106 158,106 S184,72 208,66 C254,58 326,72 328,116 C330,140 330,160 318,174 C280,184 230,178 206,198 H150 C130,178 100,184 70,174 Z","none",0,fill=WM)
        s += ellipse(222,144,42,24,HARP["SUB"],"#8e67b5",1.5) + ellipse(300,154,20,17,HARP["CSF"],"#4c9cc4",1.5)
        return s + text(22,26,"BG",13.5,SOFT) + text(46,120,"GM",13,"#5f574f") + text(84,164,"WM",13.5,"#94814d") + text(228,166-2,"SUB",12.5,"#6f479b") + text(300,159,"CSF",12.5,"#2f7ba3") + text(191,230,"BS",13,"#a4562a")
    def panel(title, note, n):
        ic, cr, dead = n == 1, n == 2, n == 3
        e1, e2 = ((92,46) if ic else (94,65)), ((316,60) if ic else (308,78))
        s = tissue() + tube(f"M112,134 C108,112 96,92 {e1[0]},{e1[1]}",KEEP,5.5) + tube("M112,134 C126,158 160,150 182,142",KEEP,5.5)
        if dead: s += tube("M181,142.4 C206,134 236,132 260,140",KEEP,5.5) + dot(260,140,INK,6)
        else:    s += tube(f"M181,142.4 C226,126 282,118 {e2[0]},{e2[1]}",KEEP,5.5) + dot(*e2,INK,6)
        s  = brainStem(s,cr)
        s += dot(112,134,SEED,7) + dot(*e1,INK,6)
        s += path("M262,88 C278,104 290,122 296,140",DROP,3.5,"6 6") + path("M291,137 l11,11 m0,-11 l-11,11",DROP,3) + dot(262,88,SEED,7)
        return f'<text x="194" y="22" font-size="15" text-anchor="middle" font-weight="bold" fill="{INK}"' + (' class="m"' if n else "") + f'>{title}</text>' + group(0,32,s) + text(194,292,note,14,SOFT)
    def brainStem(s, cr):
        s += tube("M176,212 C174,190 200,176 206,166",KEEP,5.5)
        s += tube("M176,212 C166,216 156,216 " + ("146,217 C116,220 92,204 62,220" if cr else "143,217"),KEEP,5.5)
        return s + dot(206,163,INK,6) + dot(*((62,220) if cr else (143,217)),INK,6) + dot(176,212,SEED,7)
    P = [("Default","Streamlines stop just after they enter GM or BG."),("--intracortical","In GM, they stop before they exit it."),
         ("--cranial","In BG, they stop before they exit it."),("--subcortical_deadend","In SUB, they stop before they exit it.")]
    b = "".join(group(6+400*(n%2), 6+306*(n//2), panel(*p,n)) for n, p in enumerate(P))
    save("constraints", 800, 648, b + legend(90,637,[("dot",SEED,"seed point",115),("dot",INK,"end point",112),("line",KEEP,"kept",85),("dashed",DROP,"discarded, because it enters CSF",0)]), "Anatomical constraints")

def harpTree():
    C = {"BG":"#8a96a3","GM":"#7f8790","SUB":"#8e67b5","BS":"#d9793b","WM":"#c4a24a","CSF":"#3a9cc9","LN_GM":"#e0564f","RN_GM":"#3f7fd0","CER_GM":"#38a169","L_SUB":"#b14fa0","R_SUB":"#6d5bd0","LN_WM":"#f0a59f","RN_WM":"#9cc3f0","CER_WM":"#a3dcb8","ABN":"#444c55"}
    L1 = [("GM",2,("LN_GM","RN_GM","CER_GM")),("WM",5,("LN_WM","RN_WM","CER_WM")),("SUB",3,("L_SUB","R_SUB")),("BS",4,()),("CSF",6,()),("BG",1,()),("ABN",7,())]
    N = {"GM":"gray matter","WM":"white matter","SUB":"subcortical gray matter","BS":"brain stem","CSF":"cerebrospinal fluid","BG":"background","ABN":"abnormality (optional)",
         "LN_GM":"left neocortex","RN_GM":"right neocortex","CER_GM":"cerebellum","LN_WM":"left neocortex","RN_WM":"right neocortex","CER_WM":"cerebellum","L_SUB":"left","R_SUB":"right"}
    def node(x, y, k, no, w=300): return f'<rect x="{x}" y="{y}" width="{w}" height="30" rx="8" fill="#fff" stroke="{C[k]}" stroke-width="2"/><rect x="{x}" y="{y}" width="46" height="30" rx="8" fill="{C[k]}"/>' + text(x+23,y+20,no,14,INK if k in ("LN_WM","RN_WM","CER_WM") else "#fff",weight="bold") + mono(x+56,y+20,k,14,anchor="start") + text(x+w-10,y+20,N[k],13,SOFT,"end")
    b = text(170,26,"Level 1",16,weight="bold") + text(620,26,"Level 2",16,weight="bold");  y = 42
    for k, no, parts in L1:
        n = max(1,len(parts));  ym = y + 19*(n-1)
        b += node(20,ym,k,no)
        for i, p in enumerate(parts):
            yy = y + 38*i;  b += path(f"M320,{ym+15} C390,{ym+15} 400,{yy+15} 470,{yy+15}","#b8c1ca",2) + node(470,yy,p,100*no+i+1)
        if not parts: b += path(f"M320,{ym+15} H470","#b8c1ca",2,"2 6") + node(470,ym,k,no)
        y += 38*n + 10
    save("harp_regions", 790, y, b, "Regions of HARP")

for f in (pathwayRules, stopRules, sides, sheet, regions, parameters, constraints, harpTree): f()
