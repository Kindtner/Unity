"""Alle Gebäude. Jede Funktion bekommt ein Netz und gibt bei Bedarf bewegliche Teile zurück: {name: (Netz, Drehpunkt)}."""
import math, random
from teile import Netz

BAU = {}
def bau(f): BAU[f.__name__] = f; return f
def polar(w, r, z=0): a = math.radians(w); return (math.cos(a) * r, math.sin(a) * r, z)


@bau
def zelt(n):
    L, B, H = 4.2, 3.4, 2.5
    for y in (-L / 2, 0, L / 2):
        for s in (-1, 1): n.stamm((s * (B / 2 + .1), y, -.3), (-s * .18, y, H + .3), .05, .035)
    n.stamm((0, -L / 2 - .3, H), (0, L / 2 + .4, H), .05, .04)
    for s in (-1, 1): n.tuch((0, -L / 2 - .1, H + .07), (0, L / 2 + .25, H + .07), (s * B / 2, L / 2 + .15, .12), (s * B / 2, -L / 2 - .1, .12), .09, 'leder' if s < 0 else 'stoff', 22)
    n.tuch((0, -L / 2, H), (0, -L / 2 + .02, H), (B / 2, -L / 2, .05), (-B / 2, -L / 2, .05), .02, 'stoff'); n.tuch((0, L / 2, H), (-.1, L / 2, H), (-B / 2, L / 2 + .1, .05), (-.75, L / 2 + .4, .05), .05, 'stoff')
    for s in (-1, 1):
        for y in (-1.8, 0, 1.8): n.stamm((s * (B / 2 - .1), y, .4), (s * (B / 2 + .7), y * 1.1, 0), .012, mat='stoff', n=5, krumm=0); n.stamm((s * (B / 2 + .68), y * 1.1, -.2), (s * (B / 2 + .8), y * 1.1, .2), .03, mat='holz', n=6)
    n.truhe((1.3, 2.7, 0), .55, 20); n.sack((-1.4, 2.5, 0), .5); n.amphore((1.9, 2.1, 0), .9); n.holzstoss((-2.2, 1.2, 0), 3, .8, 10)


def _haus(n, mat, dach, ziegel='ziegel'):
    n.haus(-3.2, -2.3, 3.2, 1.9, 2.9, mat, vorn=[(2.0, .9, .8, .95, 'fenster'), (3.7, 0, 1.05, 2.05, 'tuer'), (5.4, .9, .7, .95, 'fenster')], hinten=[(1.6, 1.1, .7, .8, 'fenster'), (4.6, 1.1, .7, .8, 'fenster')], links=[(2.1, 1.1, .7, .9, 'fenster')], rechts=[(2.1, 1.1, .7, .9, 'fenster')])
    n.dach(-3.2, -2.3, 3.2, 1.9, 2.9, 1.45, dach, .5, mat)
    for i in range(7): n.balken((-2.9 + i * .96, 1.6, 2.72), (-2.9 + i * .96, 2.35, 2.72), .14)
    # Vordach mit Weinranken
    for x in (-1.6, 1.0): n.stamm((x, 3.5, -.3), (x, 3.5, 2.35), .07, .06)
    n.stamm((-1.9, 3.5, 2.38), (1.3, 3.5, 2.38), .06)
    for i in range(8): n.stamm((-1.8 + i * .42, 1.9, 2.52), (-1.8 + i * .42, 3.85, 2.46), .032, n=7)
    for i in range(130): n.blatt((n.r.uniform(-1.9, 1.3), n.r.uniform(2.0, 3.8), n.r.uniform(2.4, 2.72)), n.r.uniform(.12, .22), (n.r.uniform(-50, 50), n.r.uniform(-50, 50), n.r.uniform(0, 360)))
    n.kiste(1.6, .38, .07, (-2.2, 2.35, .42), mat='holz'); [n.kiste(.09, .34, .42, (-2.2 + s * .62, 2.35, 0), mat='holz') for s in (-1, 1)]
    n.amphore((2.4, 2.35, 0), 1.0); n.amphore((2.75, 2.15, 0), .8); n.holzstoss((-3.75, -.6, 0), 5, 1.2, 0); n.fass((3.75, .6, 0), .9); n.busch((3.6, -1.6, 0), .55, 260, 'stoff')
    for i in range(3): n.stamm((-2.9 + i * .25, 2.3, 2.5), (-2.9 + i * .25, 2.32, 1.95), .03, .05, 'korn', 6)

@bau
def haus(n): _haus(n, 'putz', 'ziegel')

@bau
def haus_a(n): _haus(n, 'ocker', 'stroh')


def _villa(n, mat, rot_=False):
    n.haus(-4.2, -3.2, 4.2, 1.2, 3.2, mat, vorn=[(1.3, .9, .9, 1.1, 'fenster'), (4.2, 0, 1.3, 2.3, 'tuer'), (7.1, .9, .9, 1.1, 'fenster')], hinten=[(2, 1, .8, 1, 'fenster'), (6.2, 1, .8, 1, 'fenster')], links=[(2.2, 1, .8, 1, 'fenster')], rechts=[(2.2, 1, .8, 1, 'fenster')])
    n.kiste(8.7, 4.7, .22, (0, -1, 3.2), mat='quader'); n.haus(-4.0, -3.0, 1.2, 1.0, 2.6, mat, .32, vorn=[(1.3, .8, .8, 1.0, 'fenster'), (3.8, .8, .8, 1.0, 'fenster')], links=[(2, .8, .8, 1, 'fenster')], hinten=[(2.6, .8, .8, 1, 'fenster')], z0=3.42, sockel=None, fundament=False)
    n.dach(-4.0, -3.0, 1.2, 1.0, 6.02, 1.3, 'ziegel', .5, mat)
    # Dachterrasse
    for x in (1.5, 2.4, 3.3, 4.15): n.saeule((x, 1.1, 3.42), 2.1, .11)
    n.stamm((1.3, 1.1, 5.55), (4.35, 1.1, 5.55), .07); n.stamm((1.3, -2.9, 5.55), (4.35, -2.9, 5.55), .07); n.saeule((4.15, -2.9, 3.42), 2.1, .11); n.tuch((1.3, -2.9, 5.6), (4.3, -2.9, 5.6), (4.3, 1.2, 5.6), (1.3, 1.2, 5.6), .25, 'fahne')
    for x in (1.9, 2.8, 3.7): n.kiste(.8, .09, .7, (x, 1.05, 3.42), mat=mat)
    # Säulengang
    for x in (-3.9, -1.3, 1.3, 3.9): n.saeule((x, 3.3, .2), 2.75, .2)
    n.fundament(8.6, 2.6, (0, 2.3), 1.6, 'quader'); n.kiste(8.5, 2.5, .2, (0, 2.3, 0), mat='pflaster'); n.kiste(8.6, .42, .32, (0, 3.3, 2.95), mat='marmor')
    n.rein((0, 1.2, 3.72), (-11, 0, 0)); [n.kiste(.11, 2.6, .14, (-4.2 + i * .84, 1.25, -.02), mat='holz', fase=.012) for i in range(11)]; n.ziegel(8.9, 2.7, 1); n.raus()
    n.treppe(2.2, 2, (0, 3.6, 0), .32, .1); n.amphore((-2.6, 2.0, .2), 1.1); n.amphore((2.6, 2.0, .2), 1.1); n.busch((-4.6, 2.6, 0), .6, 300, 'stoff'); n.busch((4.6, 2.6, 0), .6, 300, 'stoff'); n.fass((4.8, -1, 0)); n.truhe((4.9, -2, 0), .7, 12)

@bau
def villa(n): _villa(n, 'putz')

@bau
def villa_a(n): _villa(n, 'ocker')

@bau
def insula(n):
    for s in range(3):
        b = 4.3 - s * .12; l = 5.2 - s * .1; z = s * 2.9; fe = lambda k, L: [(L * (i + .5) / k, .95, .75, 1.05, 'fenster') for i in range(k)]
        n.haus(-l, -b, l, b, 2.78, 'bruchstein' if s == 0 else 'putz' if s == 1 else 'ocker', .36, vorn=[(1.4, 0, 1.3, 2.2, 'bogen' if 0 else 'tuer'), (4.0, .8, 1.5, 1.3, 'fenster'), (6.6, 0, 1.3, 2.2, 'tuer'), (9.1, .8, 1.3, 1.3, 'fenster')] if s == 0 else fe(5, 2 * l), hinten=fe(4, 2 * l), links=fe(3, 2 * b), rechts=fe(3, 2 * b), z0=z, sockel=.5 if s == 0 else None, fundament=s == 0)
        n.kiste(2 * l + .3, 2 * b + .3, .14, (0, 0, z + 2.77), mat='holz')
        if s: # Balkone
            for x in (-2.9, 2.6):
                n.kiste(2.2, 1.0, .09, (x, b + .5, z), mat='holz'); [n.balken((x + e, b, z - .55), (x + e, b + .85, z - .04), .1) for e in (-.9, .9)]
                for i in range(9): n.stamm((x - 1.05 + i * .26, b + .95, z + .05), (x - 1.05 + i * .26, b + .95, z + .95), .025, mat='holz', n=6, krumm=0)
                n.kiste(2.25, .09, .08, (x, b + .95, z + .93), mat='holz'); n.busch((x - .7, b + .7, z + .05), .28, 400, 'stoff')
    n.dach(-5.0, -4.05, 5.0, 4.05, 8.75, 1.7, 'ziegel', .5, 'ocker'); n.tuch((-3.9, 4.35, 2.6), (-1.0, 4.35, 2.6), (-1.0, 5.9, 2.1), (-3.9, 5.9, 2.1), .12, 'fahne'); [n.stamm((x, 5.85, -.2), (x, 5.85, 2.1), .04) for x in (-3.8, -1.1)]
    n.stamm((-5.0, 4.4, 5.3), (5.2, 4.5, 5.2), .01, mat='stoff', n=5); [n.tuch((x, 4.45, 5.2), (x + .6, 4.45, 5.2), (x + .6, 4.5, 4.4), (x, 4.5, 4.4), .02, 'stoff', 6) for x in (-1.2, .2, 4.0)]
    n.truhe((-2.9, 5.2, 0), .6, 10); n.sack((-2.1, 5.3, 0)); n.amphore((-1.5, 5.1, 0)); n.karren((4.0, 5.6, 0), 75); n.fass((5.8, 2.5, 0))

@bau
def brunnen(n):
    n.fundament(3.6, 3.6, mat='pflaster'); R = n.r
    for j in range(4):
        k = 14
        for i in range(k): w = 360 * (i + j * .5) / k; n.kiste(.5, .3, .235, polar(w, 1.05, .04 + j * .24), (0, 0, w + 90), 'quader', .035, krumm=.012)
    for i in range(12): w = 30 * i; n.kiste(.62, .42, .12, polar(w, 1.07, 1.0), (0, 0, w + 90), 'quader', .03)
    n.dreh([(0, .55), (.95, .551)], 24, mat='wasser')
    for s in (-1, 1): n.balken((s * 1.35, 0, 0), (s * 1.35, 0, 2.6), .18); n.balken((s * 1.35, 0, 1.9), (s * .75, 0, 2.5), .1)
    n.stamm((-1.5, 0, 1.95), (1.75, 0, 1.95), .09, mat='holz'); n.dreh([(.14, -.25), (.14, .25)], 14, (0, 0, 1.95), (0, 90, 0), 'stoff'); n.stamm((0, .12, 1.9), (0, .12, .9), .018, mat='stoff', n=6, krumm=0); n.dreh([(.14, 0), (.18, .3)], 12, (0, .12, .62), mat='holz')
    n.dach(-1.5, -.9, 1.5, .9, 2.6, .8, 'schindel', .3, None); n.amphore((1.6, 1.2, 0)); n.amphore((1.9, .8, 0), .8); n.dreh([(.16, 0), (.2, .32)], 12, (-1.5, 1.1, 0), mat='holz')

@bau
def taverne(n):
    n.haus(-4.6, -3.6, 2.0, 2.0, 3.0, 'bruchstein', vorn=[(1.4, .9, .9, 1.1, 'fenster'), (3.4, 0, 1.4, 2.3, 'tuer'), (5.3, .9, .9, 1.1, 'fenster')], hinten=[(2, 1, .8, .9, 'fenster'), (4.7, 1, .8, .9, 'fenster')], links=[(2.8, 1, .9, 1, 'fenster')])
    n.haus(-4.75, -3.75, 2.15, 2.15, 2.4, 'putz', .3, vorn=[(1.5, .7, .8, 1.0, 'fenster'), (3.4, .7, .8, 1.0, 'fenster'), (5.4, .7, .8, 1.0, 'fenster')], hinten=[(2, .7, .8, 1, 'fenster'), (4.7, .7, .8, 1, 'fenster')], links=[(2.8, .7, .8, 1, 'fenster')], rechts=[(2.8, .7, .8, 1, 'fenster')], z0=3.0, sockel=None, fundament=False)
    for x in (-4.7, -2.4, -.2, 2.1):
        for y in (-3.78, 2.18): n.balken((x, y, 3.0), (x, y, 5.4), .17)
    for y in (-3.79, 2.19): n.balken((-4.8, y, 3.02), (2.2, y, 3.02), .2); n.balken((-4.8, y, 5.35), (2.2, y, 5.35), .17); n.balken((-4.7, y, 3.1), (-2.5, y, 5.3), .13); n.balken((2.1, y, 3.1), (-.1, y, 5.3), .13)
    n.dach(-4.75, -3.75, 2.15, 2.15, 5.4, 2.1, 'ziegel', .55, 'putz'); n.kiste(1.0, 1.0, 9, (-3.6, -3.9, 0), mat='bruchstein'); n.kiste(1.2, 1.2, .18, (-3.6, -3.9, 8.9), mat='quader')
    n.fundament(3.9, 5.2, (4.0, -.3), 1.6, 'pflaster'); [n.stamm((x, y, 0), (x, y, 2.7), .08) for x in (2.6, 5.7) for y in (-2.7, 2.1)]; n.stamm((2.5, 2.1, 2.7), (5.9, 2.1, 2.7), .07); n.stamm((2.5, -2.7, 2.7), (5.9, -2.7, 2.7), .07); n.tuch((2.3, -2.8, 2.78), (5.9, -2.8, 2.78), (5.9, 2.2, 2.78), (2.3, 2.2, 2.78), .3, 'fahne')
    for y in (-1.4, .9):
        n.kiste(1.7, .8, .07, (4.1, y, .74), mat='holz'); [n.kiste(.09, .7, .74, (4.1 + s * .65, y, 0), mat='holz') for s in (-1, 1)]; [n.kiste(1.6, .28, .06, (4.1, y + s * .7, .42), mat='holz') for s in (-1, 1)]; [n.kiste(.08, .24, .42, (4.1 + e * .6, y + s * .7, 0), mat='holz') for s in (-1, 1) for e in (-1, 1)]; [n.dreh([(.04, 0), (.05, .13)], 10, (4.1 + n.r.uniform(-.7, .7), y + n.r.uniform(-.25, .25), .81), mat='terrakotta') for _ in range(5)]
    n.balken((-1.2, 2.2, 3.3), (-1.2, 3.3, 3.3), .09); n.kiste(.06, .8, .6, (-1.2, 2.85, 2.5), mat='holz'); n.dreh([(.17, 0), (.17, .03)], 14, (-1.16, 2.85, 2.8), (0, 90, 0), 'gold')
    n.fass((-4.2, 2.9, 0)); n.fass((-3.4, 2.9, 0)); n.fass((-3.8, 3.5, 0), .9); n.holzstoss((-5.3, -1, 0), 5, 1.3); n.sack((1.6, 2.7, 0))

@bau
def lager(n):
    n.fundament(8.4, 6.0, (0, -.3), 1.6, 'bruchstein'); [n.balken((x, y, 0), (x, y, 3.0), .24) for x in (-3.9, -1.3, 1.3, 3.9) for y in (-2.9, 2.4)]
    for y in (-2.9, 2.4): n.balken((-4.1, y, 3.05), (4.1, y, 3.05), .22)
    n.haus(-3.9, -2.9, 3.9, 2.4, .01, 'holz', .1, sockel=None, fundament=False)
    for i in range(38): n.kiste(.19, .05, 2.95, (-3.8 + i * .205, -2.95, .02), mat='holz', fase=.008, krumm=.006)
    for s in (-1, 1):
        for i in range(25): n.kiste(.05, .2, 2.95, (s * 3.95, -2.8 + i * .212, .02), mat='holz', fase=.008, krumm=.006)
    n.dach(-3.9, -2.9, 3.9, 2.4, 3.1, 1.8, 'schindel', .6, 'holz', dicke=.08)
    for i, (x, y) in enumerate([(-3.2, 1.4), (-2.3, 1.5), (-3.1, .5), (2.9, 1.3), (2.0, 1.5)]): n.truhe((x, y, 0), .78, n.r.uniform(-9, 9))
    n.truhe((-2.9, 1.1, .68), .7, 25); n.truhe((2.5, 1.35, .68), .7, 14); [n.fass((x, y, 0)) for x, y in ((-.9, 1.9), (-.1, 1.7), (.7, 1.9), (-.5, 1.1))]; [n.sack((x, y, 0), .55) for x, y in ((3.3, 2.9), (2.7, 3.0), (3.0, 3.3), (-1.7, 2.7))]
    n.holzstoss((-5.0, 0, 0), 6, 2.2); n.holzstoss((-4.2, 3.4, 0), 4, 1.5, 90); n.karren((1.0, 4.0, 0), 200); [n.brocken(.5, .45, .35, (4.9 + n.r.uniform(-.4, .4), n.r.uniform(-1.5, .5), n.r.uniform(.1, .5)), n=1) for _ in range(16)]; [n.amphore((4.4, 1.2 + i * .4, 0), n.r.uniform(.8, 1)) for i in range(4)]

@bau
def farm(n):
    R = n.r
    def boden(u, v): x, y = (u - .5) * 11.6, (v - .5) * 10.4; rand = min(1, 8 * min(u, 1 - u, v, 1 - v)); return (x, y, -.5 + rand * (.55 + .1 * math.cos(x * 2 * math.pi / .72)) + R.uniform(-.015, .015))
    n.flaeche(boden, 120, 40, 'erde', .5, uvm=(11.6, 10.4))
    n.zaun((-5.9, -5.3, 0), (5.9, -5.3, 0)); n.zaun((-5.9, -5.3, 0), (-5.9, 5.3, 0)); n.zaun((5.9, -5.3, 0), (5.9, 5.3, 0)); n.zaun((-5.9, 5.3, 0), (-1.2, 5.3, 0)); n.zaun((1.2, 5.3, 0), (5.9, 5.3, 0))
    n.stamm((3.6, 3.4, 0), (3.6, 3.4, 2.1), .05); n.stamm((2.8, 3.4, 1.55), (4.4, 3.4, 1.6), .035); n.dreh([(.02, 0), (.13, .06), (.16, .18), (.1, .3)], 10, (3.6, 3.4, 1.85), mat='stroh'); n.dreh([(.32, 0), (.12, .06), (.1, .22), (0, .24)], 12, (3.6, 3.4, 2.1), mat='stroh'); n.tuch((2.95, 3.38, 1.62), (4.25, 3.38, 1.62), (4.0, 3.45, .75), (3.2, 3.45, .75), .02, 'stoff', 8)
    for x, y in ((-5.0, 4.5), (-4.2, 4.6), (-4.6, 3.8)): n.dreh([(.12, 0), (.16, .35), (.09, .55), (.3, 1.0), (.2, 1.12)], 12, (x, y, 0), mat='stroh', beule=.1)
    n.karren((1.9, 6.4, 0), 100); n.sack((3.1, 5.9, 0)); n.sack((3.6, 6.0, 0), .45)
    k = Netz(5)  # das Korn ist ein eigenes Teil, damit es wachsen kann
    for i in range(16):
        for j in range(50):
            for _ in range(3):
                x, y = -5.4 + i * .72 + R.uniform(-.13, .13), -4.9 + j * .196 + R.uniform(-.08, .08); h = R.uniform(.75, 1.05); a, b = R.uniform(-.13, .13), R.uniform(-.13, .13); w = R.uniform(0, 6.28); c, s = math.cos(w) * .012, math.sin(w) * .012
                k.roh([(x - c, y - s, 0), (x + c, y + s, 0), (x + a + c * .6, y + b + s * .6, h), (x + a - c * .6, y + b - s * .6, h)], [(0, 0, 1)] * 4, [(0, 0), (.02, 0), (.02, h), (0, h)], [(0, 1, 2, 3)], 'korn')
                k.dreh([(.008, 0), (.026, .05), (.022, .13), (.004, .2)], 5, (x + a, y + b, h - .03), (-b * 90, a * 90, 0), 'korn')
                q = h * R.uniform(.3, .6); k.blatt((x + a * .4, y + b * .4, q), .32, (R.uniform(10, 50), 0, R.uniform(0, 360)), 'korn')
    return {'korn': (k, (0, 0, .05))}

@bau
def weinberg(n):
    R = n.r
    def boden(u, v): x, y = (u - .5) * 10.6, (v - .5) * 9.2; rand = min(1, 8 * min(u, 1 - u, v, 1 - v)); return (x, y, -.5 + rand * .55 + R.uniform(-.02, .02))
    n.flaeche(boden, 50, 44, 'erde', .6, uvm=(10.6, 9.2))
    for j in range(5):
        y = -3.7 + j * 1.85
        for i in range(6): n.stamm((-4.6 + i * 1.84, y, -.2), (-4.6 + i * 1.84, y, 1.6), .05, .04)
        for z in (.8, 1.4): n.stamm((-4.7, y, z), (4.7, y, z), .012, mat='stoff', n=5)
        for i in range(10):
            x = -4.3 + i * .95; n.stamm((x, y, 0), (x + R.uniform(-.2, .2), y, .95), .05, .03, krumm=.07); n.stamm((x, y, .9), (x + .8, y, 1.3), .022, .012, krumm=.05)
            for _ in range(46): n.blatt((x + R.uniform(-.5, .5), y + R.gauss(0, .17), R.uniform(.65, 1.65)), R.uniform(.12, .2), (R.uniform(-70, 70), R.uniform(-70, 70), R.uniform(0, 360)))
            for _ in range(2): n.dreh([(.01, -.2), (.05, -.1), (.07, 0), (.03, .05)], 7, (x + R.uniform(-.4, .4), y + R.choice((-.17, .17)), R.uniform(.7, 1.1)), mat='fahne', ton=.1, beule=.25)
    n.dreh([(.75, 0), (.85, .6), (.8, .62), (.72, .1), (0, .1)], 20, (4.4, 4.6, 0), mat='holz'); n.fass((3.2, 4.9, 0)); [n.amphore((1.9 + i * .4, 4.9, 0)) for i in range(3)]

@bau
def speicher(n):
    [n.stamm((x, y, -.4), (x, y, 1.0), .16, .14) for x in (-2.8, 0, 2.8) for y in (-1.9, 1.9)]; [n.dreh([(.34, 0), (.36, .06), (.2, .1)], 14, (x, y, 1.0), mat='quader') for x in (-2.8, 0, 2.8) for y in (-1.9, 1.9)]
    n.kiste(6.6, 4.8, .2, (0, 0, 1.1), mat='holz')
    for a in range(4):
        L = 6.2 if a % 2 == 0 else 4.4; T = 2.2 if a % 2 == 0 else 3.1; n.rein((0, 0, 1.3), (0, 0, a * 90)); k = int(2.7 / .24)
        for i in range(k):
            if a == 0 and i < 8: [n.stamm((s * L / 2, T, .12 + i * .24), (s * .6, T, .12 + i * .24), .12, .12, 'holz', 8, .01) for s in (-1, 1)]
            else: n.stamm((-L / 2 - .15, T, .12 + i * .24 + (.0 if a % 2 == 0 else .12)), (L / 2 + .15, T, .12 + i * .24 + (.0 if a % 2 == 0 else .12)), .12, .12, 'holz', 8, .01)
        if a == 0: n.oeffnung(0, 0, 1.15, 2.0, 'tuer', .24) if 0 else [n.kiste(.2, .06, 1.95, (-.48 + i * .24, T - .03, 0), mat='holz') for i in range(5)]
        n.raus()
    n.dach(-3.1, -2.2, 3.1, 2.2, 4.0, 2.0, 'stroh', .6, 'holz', dicke=.2); n.leiter((0, 3.5, 0), (0, 2.4, 1.35), .9); [n.sack((x, y, 0), .6) for x, y in ((-1.6, 3.0), (-2.2, 3.1), (-1.9, 3.5), (1.9, 2.9))]; n.sack((-1.9, 3.1, .6), .55); n.karren((2.9, 3.5, 0), 230); [n.truhe((3.9, y, 0), .6) for y in (-1, .1)]

@bau
def baeckerei(n):
    n.haus(-3.6, -2.6, 1.2, 1.6, 2.8, 'ocker', vorn=[(1.2, .9, .8, 1, 'fenster'), (3.1, 0, 1.1, 2.1, 'tuer')], hinten=[(2.4, 1, .8, .9, 'fenster')], links=[(2.1, 1, .8, .9, 'fenster')]); n.dach(-3.6, -2.6, 1.2, 1.6, 2.8, 1.4, 'ziegel', .45, 'ocker')
    n.fundament(3.2, 3.6, (2.9, -.4), 1.6, 'pflaster'); n.kiste(2.5, 2.3, .8, (2.9, -.8, 0), mat='bruchstein'); n.dreh([(1.15 * math.cos(a), 1.05 * math.sin(a)) for a in [i * math.pi / 2 / 8 for i in range(9)]], 24, (2.9, -.8, .8), mat='ocker')
    n.kiste(.95, .5, .75, (2.9, .25, .8), mat='quader', fase=.06); n.kiste(.6, .1, .48, (2.9, .47, .84), mat='dunkel'); n.dreh([(.2, 0), (.24, .05), (0, .06)], 10, (2.9, .4, .85), mat='glut'); n.kiste(.55, .55, 2.4, (2.9, -1.75, .8), mat='bruchstein'); n.kiste(.7, .7, .12, (2.9, -1.75, 3.2), mat='quader')
    n.kiste(2.0, .7, .07, (.6, 2.9, .85), mat='holz'); [n.kiste(.08, .6, .85, (.6 + s * .8, 2.9, 0), mat='holz') for s in (-1, 1)]; [n.dreh([(.02, 0), (.13, .02), (.14, .07), (.07, .12), (0, .13)], 12, (.6 + n.r.uniform(-.8, .8), 2.9 + n.r.uniform(-.22, .22), .92), mat='korn') for _ in range(11)]; n.tuch((-.6, 1.7, 2.5), (1.8, 1.7, 2.5), (1.8, 3.4, 2.1), (-.6, 3.4, 2.1), .1, 'fahne'); [n.stamm((x, 3.35, -.2), (x, 3.35, 2.1), .04) for x in (-.55, 1.75)]
    n.holzstoss((4.4, .9, 0), 5, 1.1, 90); [n.sack((-2.9 + i * .5, 2.3, 0), .5) for i in range(3)]

@bau
def heilhaus(n):
    n.fundament(7.8, 7.4, (0, .2), 1.6, 'quader'); n.kiste(7.6, 7.2, .22, (0, .2, 0), mat='pflaster'); n.haus(-3.0, -3.0, 3.0, 1.0, 3.2, 'marmor', vorn=[(3.0, 0, 1.3, 2.3, 'tuer')], links=[(2, 1.2, .8, 1, 'fenster')], rechts=[(2, 1.2, .8, 1, 'fenster')], z0=.2, sockel=None, fundament=False)
    for x in (-3.1, -1.1, 1.1, 3.1): n.saeule((x, 2.9, .22), 3.2, .24)
    n.kiste(7.0, .55, .4, (0, 2.9, 3.4), mat='marmor'); n.dach(-3.2, -3.2, 3.2, 3.1, 3.8, 1.5, 'ziegel', .35, 'marmor', first='y'); n.treppe(3, 2, (0, 3.75, 0), .3, .11)
    n.stamm((0, 3.0, 4.15), (0, 3.02, 5.0), .04, mat='gold'); [n.stamm((math.sin(i * 1.3) * .14, 3.45, 4.0 + i * .13), (math.sin((i + 1) * 1.3) * .14, 3.45, 4.13 + i * .13), .035, mat='gold', n=6, krumm=0) for i in range(7)]
    for s in (-1, 1):
        n.kiste(1.5, .7, .4, (s * 3.0, 1.9, .22), mat='quader')
        for i in range(3): n.busch((s * 3.9, -2.4 + i * 1.3, .1), .42, 340, 'stoff' if i % 2 else 'fahne')
    [n.amphore((-2.2 + i * .35, 1.5, .22), .8) for i in range(3)]

@bau
def muehle(n):
    n.fundament(5.6, 5.6); n.dreh([(2.5, 0), (2.42, .8), (2.15, 3.2), (1.9, 6.0), (1.85, 6.4)], 36, mat='putz', ton=.5); [n.brocken(.6, .4, .42, polar(w, 2.52, .15), 'bruchstein', (0, 0, w + 90), 1, .1) for w in range(0, 360, 14)]; n.dreh([(1.98, 6.3), (2.05, 6.42), (1.98, 6.55)], 30, mat='holz')
    n.rein((0, 2.25, 0), (-4, 0, 0)); n.oeffnung(0, 0, 1.05, 2.05, 'tuer', .5) if 0 else None; n.raus(); n.rein((.55, 2.55, .0), (0, 0, 180)); n.oeffnung(.55, 0, 1.05, 2.0, 'tuer', .35); n.raus()
    for w, z in ((0, 3.3), (180, 3.3), (270, 4.6)): x, y, _ = polar(w, 2.12 - (z - 3.3) * .1); n.rein((x, y, 0), (0, 0, w + 90)); n.oeffnung(0, z, .6, .8, 'fenster', .3); n.raus()
    for i in range(16):
        a, b = math.radians(i * 22.5), math.radians((i + 1) * 22.5)
        for j in range(5): r0, r1 = 2.25 - j * .42, 2.25 - (j + 1) * .42 - .12; z0, z1 = 6.5 + j * .42, 6.5 + (j + 1) * .42 + .1; A = lambda r, t, z: (math.cos(t) * r, math.sin(t) * r, z); n.flaeche(lambda u, v, a=a, b=b, r0=r0, r1=r1, z0=z0, z1=z1: A(r0 + (max(0, r1) - r0) * v, a + (b - a) * (.02 + .96 * u), z0 + (z1 - z0) * v + .03 * (1 - v)), 2, 2, 'holz', None, True, (.8, .5), .03)
    n.stamm((0, 1.2, 6.9), (0, 3.0, 6.9), .14, .12, 'holz'); n.sack((2.6, 1.9, 0)); n.sack((3.0, 1.5, 0)); n.sack((2.8, 1.8, .55), .48); n.karren((-3.0, 2.4, 0), 40); n.dreh([(.6, 0), (.6, .22)], 24, (-3.3, -.6, 0), (72, 0, 60), 'quader')
    f = Netz(3); f.dreh([(.22, -.2), (.26, 0), (.2, .25), (0, .35)], 12, dreh=(-90, 0, 0), mat='holz')
    for k in range(4):
        f.rein((0, 0, 0), (0, k * 90, 0)); f.balken((0, 0, .1), (0, 0, 4.6), .12); [f.stamm((-.1, .03, 1 + i * .45), (.85, .03, 1 + i * .45), .02, mat='holz', n=6, krumm=0) for i in range(9)]; f.stamm((.85, .03, .95), (.85, .03, 4.65), .022, mat='holz', n=6); f.tuch((.05, .08, 1), (.84, .08, 1), (.84, .1, 4.6), (.05, .1, 4.6), -.02, 'stoff', 12); f.raus()
    return {'fluegel': (f, (0, 3.0, 6.9))}

@bau
def wassermuehle(n):
    n.haus(-3.4, -2.8, 2.2, 2.0, 3.0, 'bruchstein', vorn=[(1.5, .9, .8, 1, 'fenster'), (3.5, 0, 1.2, 2.2, 'tuer')], hinten=[(2.8, 1, .8, .9, 'fenster')], links=[(2.4, 1, .8, .9, 'fenster')]); n.dach(-3.4, -2.8, 2.2, 2.0, 3.0, 1.8, 'schindel', .5, 'holz')
    for s in (-1.9, 1.5): n.balken((3.9, s, -.6), (3.9, s, 1.75), .24)
    n.balken((3.9, -2.1, 1.7), (3.9, 1.7, 1.7), .2); n.fundament(2.0, 6.0, (3.1, -.4), 1.6, 'quader'); n.kiste(.9, 4.4, .05, (3.1, -.4, .1), mat='wasser'); [n.kiste(.2, 5.6, .5, (x, -.4, 0), mat='quader') for x in (2.45, 3.75)]
    n.kiste(1.0, .7, .1, (3.1, -3.0, 3.35), mat='holz'); [n.kiste(.08, 2.6, .4, (3.1 + s * .45, -3.6, 3.35), mat='holz') for s in (-1, 1)]; n.kiste(.85, 2.6, .06, (3.1, -3.6, 3.35), mat='holz'); n.kiste(.8, 2.5, .03, (3.1, -3.6, 3.52), mat='wasser'); [n.balken((3.1 + s * .45, -4.3, -.4), (3.1 + s * .45, -4.3, 3.35), .14) for s in (-1, 1)]
    n.sack((-1.0, 2.7, 0)); n.sack((-.5, 2.6, 0), .55); n.fass((-3.0, 2.6, 0)); n.karren((.9, 3.6, 0), 150)
    r = Netz(4); R = 1.75; r.dreh([(.12, -.75), (.12, .75)], 12, dreh=(0, 90, 0), mat='holz')
    for s in (-.4, .4):
        for i in range(16): w = 22.5 * (i + .5); a = math.radians(w); r.kiste(.08, 2 * math.pi * R / 16, .2, (s, math.cos(a) * R, math.sin(a) * R), (w + 90, 0, 0), 'holz', .01, True)
        for i in range(8): a = math.pi * i / 4; r.stamm((s, 0, 0), (s, math.cos(a) * R, math.sin(a) * R), .05, mat='holz', n=7, krumm=.01)
    for i in range(16): w = 22.5 * i; a = math.radians(w); r.kiste(.78, .42, .05, (0, math.cos(a) * (R - .02), math.sin(a) * (R - .02)), (w + 20, 0, 0), 'holz', .008, True)
    return {'rad': (r, (3.1, -.3, 1.65))}

@bau
def saegewerk(n):
    n.fundament(8.0, 5.4, (-.4, -1.3), 1.6, 'bruchstein'); [n.balken((x, y, 0), (x, y, 3.2), .24) for x in (-4.0, -1.4, 1.2, 3.2) for y in (-3.6, 1.0)]; [n.balken((-4.2, y, 3.25), (3.4, y, 3.25), .22) for y in (-3.6, 1.0)]; n.dach(-4.0, -3.6, 3.2, 1.0, 3.3, 1.7, 'schindel', .6, None)
    for s in (-4.0, 3.2): n.balken((s, -3.6, 3.3), (s, -1.3, 4.9), .16); n.balken((s, 1.0, 3.3), (s, -1.3, 4.9), .16)
    for i in range(36): n.kiste(.19, .05, 3.1, (-3.9 + i * .2, -3.7, .02), mat='holz', fase=.008, krumm=.006)
    [n.kiste(.3, .3, .8, (x, -1.2, 0), mat='holz') for x in (-3.2, -1.0, 1.0, 2.8)]; n.stamm((-3.6, -1.2, 1.1), (3.4, -1.2, 1.1), .3, .26, 'rinde', 14, .02); n.kiste(1.6, .02, .3, (.2, -1.2, 1.3), (0, 0, 90), 'bronze'); [n.balken((.2 + e, -1.2 + s * 1.1, 0), (.2 + e, -1.2 + s * 1.1, 2.4), .12) for s in (-1, 1) for e in (-.25, .25)]
    for j in range(4):
        for i in range(5 - j): n.stamm((4.6 + (i - (4 - j) / 2) * .52, -3.8, .27 + j * .45), (4.6 + (i - (4 - j) / 2) * .52, .6, .27 + j * .45), .27, .24, 'rinde', 12, .02)
    for j in range(7):
        for i in range(5): n.kiste(.26, 3.0, .055, (-3.9 + i * .28, 3.1, .1 + j * .085), (0, 0, n.r.uniform(-.8, .8)), 'holz', .006)
    [n.kiste(1.6, .1, .1, (-3.35, 3.1 + e, 0), mat='holz') for e in (-1, 0, 1)]; n.stamm((1.2, 3.0, 0), (1.2, 3.0, .55), .34, .32, 'rinde', 14); n.rein((1.2, 3.0, .55), (0, 35, 40)); n.stamm((0, 0, 0), (0, 0, .9), .022, mat='holz', n=7, krumm=0); n.vieleck([(-.02, 0), (.18, -.07), (.2, .16), (-.02, .12)], .03, 'bronze'); n.raus(); n.holzstoss((2.8, 3.1, 0), 5, 1.0, 90)
    for _ in range(260): n.blatt((n.r.uniform(-3, 3), n.r.uniform(-2.6, .6), .07), .06, (0, 0, n.r.uniform(0, 360)), 'korn')

@bau
def mine(n):
    R = n.r
    for i in range(46):
        w = R.uniform(-15, 195); q = R.uniform(2.6, 5.6); s = R.uniform(1.4, 3.2) * (1.15 - q / 11); n.brocken(s, s * .9, s * .85, polar(-w, q, max(.1, (5.8 - q) * .62 * R.uniform(.4, 1))), 'fels')
    for i in range(14): n.brocken(2.4, 2.2, 2.0, (R.uniform(-2.8, 2.8), R.uniform(-3.4, -.6), R.uniform(2.4, 3.9)), 'fels')
    n.kiste(2.2, .2, 2.5, (0, .7, 0), mat='dunkel')
    for y in (1.0, 2.0, 3.0): [n.balken((s * 1.2, y, -.2), (s * 1.1, y, 2.45), .26) for s in (-1, 1)]; n.balken((-1.55, y, 2.55), (1.55, y, 2.55), .28)
    for i in range(9): n.kiste(.3, 2.5, .07, (-1.25 + i * .31, 2.0, 2.68), mat='holz', krumm=.01)
    for s in (-1, 1): n.brocken(2.6, 2.6, 3.0, (s * 2.6, 1.3, .9), 'fels'); n.brocken(1.6, 1.8, 1.5, (s * 2.2, 2.7, .4), 'fels')
    for i in range(11): n.kiste(1.5, .18, .1, (0, 1.2 + i * .55, 0), (0, 0, R.uniform(-3, 3)), 'holz', .015)
    [n.kiste(.07, 6.2, .09, (s * .45, 4.1, .1), mat='holz') for s in (-1, 1)]
    n.rein((0, 5.0, .18)); [n.rad((s * .5, y, .2), .2, (0, 0, 90), 6) for s in (-1, 1) for y in (-.45, .45)]; n.kiste(.85, 1.3, .06, (0, 0, .35), mat='holz'); [n.kiste(.05, 1.3, .6, (s * .42, 0, .38), (0, s * 7, 0), 'holz') for s in (-1, 1)]; [n.kiste(.85, .05, .6, (0, s * .63, .38), mat='holz') for s in (-1, 1)]; [n.brocken(.4, .35, .3, (R.uniform(-.25, .25), R.uniform(-.45, .45), R.uniform(.75, 1.0)), 'bronze' if i % 3 == 0 else 'fels', n=1) for i in range(14)]; n.raus()
    [n.brocken(.5, .5, .4, (3.4 + R.gauss(0, .6), 4.4 + R.gauss(0, .6), R.uniform(.1, .5)), 'bronze' if i % 4 == 0 else 'fels', n=1) for i in range(30)]; [n.balken((-3.4 + s, 4.6, 0), (-3.4 + s * .3, 4.6, 1.4), .1) for s in (-.6, .6)]; n.fass((-4.6, 4.0, 0)); n.truhe((-4.2, 5.0, 0), .7, 30); [n.stamm((s * 1.2, 3.15, 1.8), (s * 1.2, 3.35, 2.1), .03, .05, 'holz', 7) for s in (-1, 1)]; [n.dreh([(.05, 0), (.09, .08), (.05, .2), (0, .32)], 8, (s * 1.2, 3.36, 2.1), mat='glut') for s in (-1, 1)]

@bau
def schmiede(n):
    n.haus(-4.4, -3.4, .4, 1.6, 2.9, 'bruchstein', vorn=[(1.4, .9, .8, 1, 'fenster'), (3.4, 0, 1.15, 2.1, 'tuer')], hinten=[(2.4, 1, .8, .9, 'fenster')], links=[(2.5, 1, .8, .9, 'fenster')]); n.dach(-4.4, -3.4, .4, 1.6, 2.9, 1.7, 'ziegel', .45, 'bruchstein', first='y')
    n.fundament(4.4, 5.4, (2.6, -.9), 1.6, 'pflaster'); [n.balken((x, y, 0), (x, y, z), .22) for x, z in ((4.5, 2.4),) for y in (-3.3, -.9, 1.5)]; n.balken((4.5, -3.6, 2.45), (4.5, 1.8, 2.45), .2); n.rein((.3, -.9, 3.1), (0, 9.5, 0))
    for i in range(7): n.kiste(4.7, .12, .14, (2.35, -2.6 + i * .87, 0), mat='holz')
    for i in range(20): n.kiste(.26, 5.9, .03, (.15 + i * .24, 0, .15 + (i % 2) * .02), (0, 2, 0), 'holz', .006, krumm=.004)
    n.raus(); n.kiste(1.6, 1.5, .85, (1.5, -2.3, 0), mat='bruchstein'); n.dreh([(.5, 0), (.55, .08), (0, .14)], 16, (1.5, -2.2, .84), mat='glut'); [n.brocken(.14, .12, .1, (1.5 + n.r.gauss(0, .25), -2.2 + n.r.gauss(0, .25), .95), 'dunkel', n=1) for _ in range(30)]; n.kiste(1.5, .9, 1.1, (1.5, -2.75, 1.9), mat='bruchstein', fase=.1); n.kiste(.8, .8, 3.4, (1.5, -2.9, 2.8), mat='bruchstein'); [n.kiste(.2, .2, 1.1, (1.5 + s * .65, -2.95, .85), mat='bruchstein') for s in (-1, 1)]
    n.stamm((2.6, -.6, 0), (2.6, -.6, .55), .3, .28, 'rinde', 14); n.kiste(.5, .2, .16, (2.6, -.6, .55), mat='bronze'); n.kiste(.28, .14, .12, (2.6, -.6, .7), mat='bronze'); n.kiste(.66, .22, .12, (2.6, -.6, .8), mat='bronze'); n.dreh([(.1, 0), (.02, .34)], 10, (2.92, -.6, .86), (0, 90, 0), 'bronze')
    n.fass((3.8, -2.8, 0)); n.dreh([(.33, 0), (.38, .5), (.34, .5), (.3, .1), (0, .1)], 16, (3.6, .6, 0), mat='holz'); n.dreh([(0, .4), (.33, .401)], 16, (3.6, .6, 0), mat='wasser')
    n.balken((-3.9, 2.0, .9), (-1.9, 2.0, .9), .08); [n.stamm((-3.8 + i * .28, 2.1, .02), (-3.8 + i * .28, 1.9, 1.7), .02, mat='holz', n=6, krumm=0) for i in range(7)]; [n.dreh([(.035, 0), (.045, .08), (0, .3)], 6, (-3.8 + i * .28, 1.9, 1.7), mat='bronze') for i in range(7)]; [n.dreh([(.42, 0), (.38, .05), (.1, .12), (0, .13)], 20, (-.9 + i * .1, 2.0 + i * .2, .42), (-75, 0, 0), 'bronze') for i in range(2)]; n.holzstoss((4.9, 2.6, 0), 4, 1.0, 90)

@bau
def markt(n):
    n.fundament(11, 9, mat='pflaster'); R = n.r
    def stand(x, y, w, f):
        n.rein((x, y, .05), (0, 0, w)); [n.stamm((a * 1.25, b * .85, 0), (a * 1.25, b * .85, 2.3 + (b < 0) * .35), .045) for a in (-1, 1) for b in (-1, 1)]; n.tuch((-1.4, -1.0, 2.72), (1.4, -1.0, 2.72), (1.4, 1.2, 2.25), (-1.4, 1.2, 2.25), .12, f); n.kiste(2.5, .9, .06, (0, .4, .85), mat='holz'); [n.kiste(.08, .8, .85, (a * 1.1, .4, 0), mat='holz') for a in (-1, 1)]
        for i in range(3):
            m = R.choice(['korn', 'terrakotta', 'laub', 'gold']); n.truhe((-.8 + i * .8, .4, .91), .5); [n.brocken(.13, .13, .12, (-.8 + i * .8 + R.uniform(-.18, .18), .4 + R.uniform(-.18, .18), 1.36 + R.uniform(0, .05)), m, n=1, rau=.05) for _ in range(12)]
        n.raus()
    stand(-3.2, -2.4, 180, 'fahne'); stand(.6, -2.8, 180, 'stoff'); stand(-3.6, 1.8, 90, 'stoff'); stand(3.9, -.4, -90, 'fahne'); stand(1.6, 2.6, 0, 'fahne')
    n.saeule((0, 0, .05), 2.6, .22); n.dreh([(.1, 0), (.18, .1), (.3, .3), (.14, .5), (.2, .8), (.1, 1.0), (.13, 1.1), (0, 1.25)], 16, (0, 0, 2.7), mat='gold'); [n.kiste(1.2 - i * .3, 1.2 - i * .3, .16, (0, 0, .03 + i * .16), mat='quader') for i in range(2)]; n.karren((-.9, 3.6, 0), 60); [n.sack((4.4 + R.uniform(-.3, .3), 2.4 + i * .45, 0)) for i in range(3)]; [n.fass((-4.6, -1 + i * .75, 0)) for i in range(2)]; [n.amphore((3.0 + i * .38, -3.6, .05), R.uniform(.7, 1)) for i in range(6)]

def _zinnen(n, L, B, z, mat='quader', d=.35):
    for l, t, w in ((L, B / 2, 0), (L, -B / 2, 0), (B - 2 * d - .01, L / 2, 90), (B - 2 * d - .01, -L / 2, 90)):
        k = max(2, round(l / .95)); n.rein((0, 0, z), (0, 0, w)); tt = t if w == 0 else -t; n.kiste(l, d, .45, (0, tt - math.copysign(d / 2, tt), 0), mat=mat); [n.kiste(l / k * .55, d, .6, (-l / 2 + l / k * (i + .5), tt - math.copysign(d / 2, tt), .45), mat=mat, fase=.03, krumm=.01) for i in range(k)]; n.raus()

def _turm(n, s, h, mat='bruchstein', tuer=True, kopf='quader', fund=True):
    if fund: n.fundament(s + .5, s + .5)
    n.haus(-s / 2, -s / 2, s / 2, s / 2, h, mat, .45, vorn=[(s / 2, 0, 1.0, 2.0, 'tuer'), ] if tuer else [], hinten=[(s / 2, h * .6, .28, .9, 'leer')], links=[(s / 2, h * .45, .28, .9, 'leer')], rechts=[(s / 2, h * .45, .28, .9, 'leer')], fundament=False, sockel=.6)
    for a in (-1, 1):
        for b in (-1, 1): [n.kiste(.62 if i % 2 else .44, .44 if i % 2 else .62, .36, (a * (s / 2 - .18), b * (s / 2 - .18), i * .37), mat='quader', fase=.03, krumm=.008) for i in range(int(h / .37))]
    n.kiste(s - .6, s - .6, .1, (0, 0, h * .5), mat='dunkel')
    for a in range(4): n.rein((0, 0, h - .5), (0, 0, a * 90)); [n.kiste(.24, .5, .4, (-s / 2 + .2 + i * (s - .4) / 5, s / 2 + .12, 0), mat=kopf) for i in range(6)]; n.raus()
    n.kiste(s + .75, s + .75, .22, (0, 0, h - .1), mat='quader')

@bau
def turm(n):
    _turm(n, 3.2, 6.4); _zinnen(n, 3.95, 3.95, 6.5); [n.balken((a * 1.5, b * 1.5, 6.5), (a * 1.5, b * 1.5, 8.7), .15) for a in (-1, 1) for b in (-1, 1)]; n.dach(-1.6, -1.6, 1.6, 1.6, 8.7, 1.1, 'ziegel', .4, 'holz', dicke=.1); n.fahne((0, 0, 9.6), 1.9, .7, .1) if 0 else n.fahne((1.7, 1.9, 6.5), 3.4, .7, 1.4); n.holzstoss((-2.6, 0, 0), 4, 1); n.fass((2.3, 1.2, 0))

@bau
def turm_a(n):
    _turm(n, 3.2, 6.0, 'quader'); _zinnen(n, 3.95, 3.95, 6.1); [n.stamm((a * 1.4, b * 1.4, 6.0), (a * 1.3, b * 1.3, 8.2), .09) for a in (-1, 1) for b in (-1, 1)]; n.dach(-1.5, -1.5, 1.5, 1.5, 8.2, 1.5, 'stroh', .4, None); n.fahne((1.7, 1.9, 6.1), 3.2, .7, 1.4)
    for s in (-1, 1): n.dreh([(.3, 0), (.34, .2), (.24, .32)], 14, (s * 1.3, 2.3, 0), mat='terrakotta'); n.dreh([(.2, 0), (.22, .1), (.1, .3), (0, .5)], 10, (s * 1.3, 2.3, .28), mat='glut')

@bau
def grossturm(n):
    n.fundament(6, 6); n.dreh([(2.7, 0), (2.6, .5), (2.3, 2.2), (2.15, 7.6), (2.15, 8.0)], 40, mat='bruchstein', ton=.5)
    for j in range(2): [n.kiste(.66, .3, .4, polar(w + j * 7, 2.64 - j * .05, j * .42), (0, 0, w + j * 7 + 90), 'quader', .04, krumm=.01) for w in range(0, 360, 15)]
    for z in (3.4, 5.8): n.dreh([(2.24, z), (2.34, z + .08), (2.34, z + .2), (2.2, z + .28)], 36, mat='quader')
    [n.kiste(.24, .8, .5, polar(w, 2.35, 7.5), (0, 0, w - 90), 'quader') for w in range(0, 360, 18)]; n.dreh([(2.75, 8.0), (2.8, 8.05), (2.8, 8.3), (2.45, 8.3), (2.45, 8.25), (0, 8.25)], 36, mat='quader'); [n.kiste(.66, .35, 1.0, polar(w, 2.62, 8.3), (0, 0, w + 90), 'quader', .03) for w in range(0, 360, 24)]
    n.rein((.6, 2.95, 0), (0, 0, 180)); n.oeffnung(.6, 0, 1.15, 2.2, 'tuer', .7); n.raus(); [n.kiste(.22, .3, 1.1, polar(w, 2.2, z), (0, 0, w - 90), 'dunkel') for w, z in ((0, 4.2), (120, 5.0), (180, 4.2), (240, 5.0), (60, 6.5), (300, 6.5))]
    [n.balken(polar(w, 1.7, 8.25), polar(w, 1.7, 10.4), .16) for w in range(45, 360, 90)]
    for i in range(18):
        for j in range(5):
            a, b = math.radians(i * 20), math.radians(i * 20 + 20); r0, r1 = 2.5 - j * .5, max(0, 2.5 - (j + 1) * .5 - .12); z0 = 10.3 + j * .44; n.flaeche(lambda u, v, a=a, b=b, r0=r0, r1=r1, z0=z0: (math.cos(a + (b - a) * (.03 + .94 * u)) * (r0 + (r1 - r0) * v), math.sin(a + (b - a) * (.03 + .94 * u)) * (r0 + (r1 - r0) * v), z0 + .54 * v + .04 * (1 - v)), 2, 2, 'terrakotta', None, True, (.8, .5), .03)
    n.fahne((0, 0, 12.2), 2.0, .8, 1.3); n.truhe((2.8, 1.9, 0), .7, 20); n.fass((-2.7, 1.9, 0))

def _plattform(n, s, h):
    _turm(n, s, h); n.kiste(s + .8, s + .8, .14, (0, 0, h + .12), mat='holz'); _zinnen(n, s + .9, s + .9, h + .1)

@bau
def katapult(n):
    _plattform(n, 3.6, 4.6); [n.brocken(.5, .48, .46, (-1.3 + n.r.uniform(-.25, .25), -1.1 + i * .3, 5.0 + (i % 2) * .35), n=1) for i in range(6)]; n.leiter((2.6, -.6, 0), (2.05, -.6, 4.9)); [n.brocken(.5, .5, .45, (2.5 + n.r.gauss(0, .2), 1.4 + n.r.gauss(0, .3), .2 + i * .09), n=1) for i in range(8)]
    k = Netz(6); [k.balken((s * .55, -1.3, .15), (s * .55, 1.3, .15), .2) for s in (-1, 1)]; [k.balken((-.7, y, .15), (.7, y, .15), .18) for y in (-1.1, 0, 1.1)]
    for s in (-1, 1): k.balken((s * .55, .2, .2), (s * .55, .2, 1.5), .2); k.balken((s * .55, 1.1, .2), (s * .55, .25, 1.35), .13)
    k.balken((-.7, .25, 1.45), (.7, .25, 1.45), .2); k.stamm((-.6, -.2, .5), (.6, -.2, .5), .14, mat='stoff'); k.rad((.85, -.9, .35), .32, (0, 0, 90), 6)
    a = Netz(7); a.stamm((0, 0, 0), (0, -1.9, .1), .09, .07, 'holz'); a.dreh([(.0, 0), (.2, .03), (.27, .16), (.25, .16), (.17, .07), (0, .05)], 14, (0, -2.0, .08), mat='holz'); a.brocken(.36, .36, .34, (0, -2.0, .28), n=1)
    return {'drehkranz': (k, (0, 0, 4.85)), 'arm': (a, (0, -.2, 5.35))}

@bau
def balliste(n):
    _plattform(n, 3.4, 4.2); n.leiter((2.5, -.6, 0), (1.95, -.6, 4.5)); [n.stamm((-1.5 + i * .12, -1.5, 4.5), (-1.5 + i * .12, -1.3, 6.1), .03, mat='holz', n=6, krumm=0) for i in range(6)]
    k = Netz(8); k.balken((0, 0, 0), (0, 0, .95), .26); [k.balken(tuple(c * .8 for c in polar(w, 1)), (0, 0, .7), .12) for w in (45, 135, 225, 315)]; k.balken((0, -1.4, 1.05), (0, 1.3, 1.15), .22); k.kiste(1.1, .22, .5, (0, .9, .9), mat='holz')
    for s in (-1, 1): k.stamm((s * .45, .95, 1.15), (s * 1.0, .75, 1.17), .07, .06, 'holz'); k.stamm((s * 1.0, .75, 1.17), (s * 1.55, .25, 1.17), .06, .03, 'holz'); k.stamm((s * 1.55, .25, 1.17), (0, -.7, 1.24), .012, mat='stoff', n=5, krumm=0); k.dreh([(.13, 0), (.13, .6)], 12, (s * .45, .95, .86), mat='stoff')
    k.stamm((0, -.7, 1.3), (0, 1.5, 1.3), .035, mat='holz', n=8, krumm=0); k.dreh([(.05, 0), (.07, .1), (0, .36)], 8, (0, 1.45, 1.3), (-90, 0, 0), 'bronze'); k.rad((.2, -1.25, 1.05), .28, (0, 0, 90), 6)
    return {'drehkranz': (k, (0, 0, 4.45))}

@bau
def ausguck(n):
    H = 5.2
    for a in (-1, 1):
        for b in (-1, 1): n.stamm((a * 1.45, b * 1.45, -.5), (a * .95, b * .95, H + 2.3), .12, .08)
    for s in range(4):
        for z0, z1 in ((.3, 2.6), (2.6, 4.9)): n.rein((0, 0, 0), (0, 0, s * 90)); f = lambda z: 1.45 - .5 * z / 7.5; n.stamm((-f(z0), f(z0), z0), (f(z1), f(z1), z1), .05, n=7); n.stamm((f(z0), f(z0), z0), (-f(z1), f(z1), z1), .05, n=7); n.stamm((-f(z1), f(z1), z1), (f(z1), f(z1), z1), .06, n=7); n.raus()
    [n.kiste(.28, 2.9, .07, (-1.3 + i * .29, 0, H), mat='holz', krumm=.01) for i in range(10)]
    for s in range(4): n.rein((0, 0, H), (0, 0, s * 90)); [n.kiste(.24, .05, .95, (-1.2 + i * .27, 1.38, .05), mat='holz', krumm=.012) for i in range(10) if not (s == 0 and i in (4, 5))]; n.raus()
    n.dach(-1.2, -1.2, 1.2, 1.2, H + 2.3, .9, 'stroh', .4, None); n.leiter((0, 2.5, 0), (0, 1.5, H + .3)); n.fahne((-1.2, 1.3, H), 3.4, .6, 1.2); n.holzstoss((2.0, 0, 0), 3, .9)

@bau
def kaserne(n):
    n.haus(-6.6, -5.0, 6.6, -.6, 3.3, 'bruchstein', vorn=[(1.5, 1, .9, 1, 'fenster'), (4.0, 0, 1.3, 2.3, 'tuer'), (6.6, 1, .9, 1, 'fenster'), (9.2, 0, 1.3, 2.3, 'tuer'), (11.7, 1, .9, 1, 'fenster')], hinten=[(x, 1.6, .35, .9, 'leer') for x in (2, 5, 8, 11)], links=[(2.2, 1.2, .8, .9, 'fenster')], rechts=[(2.2, 1.2, .8, .9, 'fenster')]); n.dach(-6.6, -5.0, 6.6, -.6, 3.3, 1.7, 'ziegel', .5, 'putz')
    for s in (-1, 1): n.rein((s * 6.0, 4.6, 0)); _turm(n, 2.2, 4.2, 'quader', False); _zinnen(n, 2.9, 2.9, 4.3); n.raus(); n.wand((s * 6.75, -.6), (s * 6.75, 3.6), 2.2, .4, 'bruchstein') if s > 0 else n.wand((-6.75, 3.6), (-6.75, -.6), 2.2, .4, 'bruchstein')
    for s in (-1, 1): n.wand((4.9, 5.0) if s > 0 else (-1.5, 5.0), (1.5, 5.0) if s > 0 else (-4.9, 5.0), 2.4, .45, 'bruchstein'); n.fahne((s * 1.7, 5.2, 0), 4.2, .8, 1.7)
    n.fundament(13.6, 6.0, (0, 2.1), 1.5, 'pflaster')
    for x in (-3.6, -2.2): n.stamm((x, 1.4, 0), (x, 1.4, 1.9), .07); n.stamm((x - .5, 1.4, 1.4), (x + .5, 1.4, 1.45), .045); n.dreh([(.16, 0), (.2, .3), (.14, .5)], 10, (x, 1.4, .95), mat='stroh'); n.dreh([(.02, 0), (.13, .06), (.15, .18), (.08, .28)], 10, (x, 1.4, 1.6), mat='stroh')
    n.balken((2.0, .6, 1.0), (5.0, .6, 1.0), .09); [n.balken((x, .6, 0), (x, .6, 1.05), .1) for x in (2.1, 4.9)]; [n.stamm((2.3 + i * .26, .85, .02), (2.3 + i * .26, .5, 2.2), .022, mat='holz', n=6, krumm=0) for i in range(10)]; [n.dreh([(.035, 0), (.05, .08), (0, .32)], 6, (2.3 + i * .26, .5, 2.2), mat='bronze') for i in range(10)]; [n.dreh([(.46, 0), (.42, .06), (.12, .14), (0, .15)], 22, (-.6 + i * 1.0, -.05, .48), (-78, 0, 0), 'bronze') for i in range(3)]

@bau
def schiessplatz(n):
    n.haus(-6.0, -6.0, -.8, -1.8, 2.9, 'putz', vorn=[(1.5, .9, .8, 1, 'fenster'), (3.6, 0, 1.15, 2.1, 'tuer')], rechts=[(2.1, 1, .8, .9, 'fenster')], links=[(2.1, 1, .8, .9, 'fenster')]); n.dach(-6.0, -6.0, -.8, -1.8, 2.9, 1.5, 'stroh', .5, 'putz')
    for i, x in enumerate((1.2, 3.4, 5.6)):
        n.rein((x, -5.2, 0)); [n.balken((s * .6, 0, 0), (s * .2, -.15, 1.9), .08) for s in (-1, 1)]; n.balken((0, -.9, 0), (0, -.15, 1.7), .08); n.dreh([(.72, 0), (.75, .1), (.72, .2)], 26, (0, .08, 1.25), (-82, 0, 0), 'stroh')
        for r, m, d in ((.6, 'stoff', .208), (.42, 'fahne', .212), (.22, 'gold', .216)): n.dreh([(0, 0), (r, 0), (r, .004), (0, .004)], 24, (0, .08 + d, 1.25 + .03), (-82, 0, 0), m)
        [n.stamm((n.r.uniform(-.4, .4), .25, 1.25 + n.r.uniform(-.4, .4)), (n.r.uniform(-.4, .4), .9, 1.35 + n.r.uniform(-.3, .3)), .01, mat='holz', n=5, krumm=0) for _ in range(3)]; n.raus()
        [n.brocken(.24, .2, .14, (x + s, 4.6, .03), 'bruchstein', n=1) for s in (-.7, -.35, 0, .35, .7)]
    n.zaun((.2, -6.4, 0), (7.0, -6.4, 0)); n.zaun((7.0, -6.4, 0), (7.0, 5.6, 0)); n.zaun((.2, 5.6, 0), (7, 5.6, 0)); n.balken((-4.9, -.9, .9), (-2.4, -.9, .9), .08)
    for i in range(6): x = -4.7 + i * .42; pts = [(x, -.8, .25 + 1.5 * t / 8) for t in range(9)]; [n.stamm((x, -.8 + .22 * math.sin(math.pi * t / 8), .25 + 1.5 * t / 8), (x, -.8 + .22 * math.sin(math.pi * (t + 1) / 8), .25 + 1.5 * (t + 1) / 8), .018, mat='holz', n=5, krumm=0) for t in range(8)]; n.stamm((x, -.8, .25), (x, -.8, 1.75), .005, mat='stoff', n=4, krumm=0)
    n.fahne((-.2, -1.2, 0), 4.2, .8, 1.7); n.fass((-6.4, -1.0, 0), .9); n.sack((-5.9, -1.1, 0)); [n.dreh([(.1, 0), (.12, .5)], 10, (-1.6 + i * .3, -1.3, 0), mat='leder') for i in range(2)]

@bau
def stall(n):
    n.fundament(11, 5, (0, -2.6), 1.6, 'bruchstein')
    for i in range(54): n.kiste(.19, .05, 2.9, (-5.4 + i * .203, -4.95, .02), mat='holz', fase=.008, krumm=.006)
    for s in (-1, 1): [n.kiste(.05, .19, 2.9, (s * 5.45, -4.9 + i * .203, .02), mat='holz', fase=.008, krumm=.006) for i in range(23)]
    for i in range(6): n.balken((-5.3 + i * 2.12, -.4, 0), (-5.3 + i * 2.12, -.4, 2.9), .22)
    n.balken((-5.6, -.4, 2.95), (5.6, -.4, 2.95), .22); n.dach(-5.4, -5.0, 5.4, -.3, 3.0, 2.2, 'stroh', .6, 'holz', dicke=.08)
    for i in range(5): x = -4.24 + i * 2.12; [n.kiste(1.9, .05, .24, (x, -.42, .1 + k * .27), mat='holz') for k in range(5)]; n.kiste(1.9, .04, 2.8, (x, -2.2, 0), mat='dunkel')
    n.zaun((-6.4, .2, 0), (-6.4, 6.2, 0), 1.3); n.zaun((6.4, .2, 0), (6.4, 6.2, 0), 1.3); n.zaun((-6.4, 6.2, 0), (-1.5, 6.2, 0), 1.3); n.zaun((1.5, 6.2, 0), (6.4, 6.2, 0), 1.3); n.kiste(2.4, .6, .45, (3.8, 2.4, 0), mat='holz'); n.kiste(2.2, .42, .02, (3.8, 2.4, .42), mat='wasser'); [n.dreh([(.6, 0), (.66, .3), (.6, .62), (.3, .66)], 18, (-4.7 + i * 1.35, 1.4 + (i % 2) * .7, .6 if i == 9 else 0), mat='stroh', beule=.04) for i in range(3)]; n.karren((-4.0, 4.4, 0), 70)

@bau
def belagerung(n):
    n.fundament(11.5, 6.0, (0, -2.9), 1.6, 'pflaster'); [n.balken((x, y, 0), (x, y, 4.0), .3) for x in (-5.4, -1.8, 1.8, 5.4) for y in (-5.6, -.2)]; [n.balken((-5.7, y, 4.05), (5.7, y, 4.05), .28) for y in (-5.6, -.2)]; n.dach(-5.4, -5.6, 5.4, -.2, 4.1, 2.0, 'schindel', .6, None); [n.balken((x, -5.6, 4.1), (x, -2.9, 6.0), .2) for x in (-5.4, -1.8, 1.8, 5.4)]; [n.balken((x, -.2, 4.1), (x, -2.9, 6.0), .2) for x in (-5.4, -1.8, 1.8, 5.4)]
    [n.kiste(.2, .05, 3.9, (-5.3 + i * .21, -5.7, .02), mat='holz', fase=.008, krumm=.006) for i in range(52)]
    n.rein((-.2, -2.7, 0)); [n.balken((s * .8, -1.7, .6), (s * .8, 1.7, .6), .24) for s in (-1, 1)]; [n.balken((-.95, y, .6), (.95, y, .6), .2) for y in (-1.5, 0, 1.5)]; [n.rad((s * 1.1, y, .5), .5, (0, 0, 90)) for s in (-1, 1) for y in (-1.1, 1.1)]; [n.balken((s * .8, .3, .7), (s * .8, .3, 2.3), .22) for s in (-1, 1)]; n.balken((-1, .3, 2.25), (1, .3, 2.25), .2); n.stamm((0, -.2, .8), (0, -2.0, 2.6), .11, .08, 'holz'); n.raus()
    [n.rad((3.0 + i * .22, -1.0, .6), .6, (0, 0, 84)) for i in range(4)]; [n.stamm((-5.0 + i * .32, 1.2, .16), (-5.0 + i * .32, 5.0, .16), .16, .14, 'rinde', 10) for i in range(7)]; [n.kiste(.28, 3.4, .07, (-1.0 + (i % 4) * .3, 3.0, .05 + (i // 4) * .09), mat='holz') for i in range(16)]; [n.brocken(.6, .58, .55, (3.6 + n.r.gauss(0, .5), 3.0 + n.r.gauss(0, .5), .25 + (i % 3) * .3), n=1) for i in range(22)]; n.fahne((5.6, .6, 0), 4.2, .8, 1.7); n.truhe((1.8, 1.2, 0), .8, 12)

@bau
def arena(n):
    for j in range(5):
        r = 5.6 + j * .75; h = .5 + j * .55; k = 44
        for i in range(k):
            w = 360 * (i + .5) / k
            if any(abs((w - t + 180) % 360 - 180) < 8 for t in (90, 270)): continue
            n.kiste(2 * math.pi * (r + .4) / k * .985, .82, h + .9, polar(w, r + .38, -.9), (0, 0, w + 90), 'quader', .03, krumm=.006)
    for i in range(44):
        w = 360 * (i + .5) / 44
        if any(abs((w - t + 180) % 360 - 180) < 8 for t in (90, 270)): continue
        n.kiste(.75, .5, 3.1 + 1.6, polar(w, 9.3, -1.6), (0, 0, w + 90), 'bruchstein' if i % 2 else 'quader', .03)
        if i % 2 == 0: n.kiste(.5, .5, .5, polar(w, 9.3, 3.1), (0, 0, w + 90), 'quader')
    n.dreh([(0, .03), (5.3, .0301)], 48, mat='erde'); [n.stamm(polar(w, 5.35, -.2), polar(w, 5.35, 1.2), .07) for w in range(0, 360, 12) if abs((w % 180) - 90) > 8]; [n.stamm(polar(w, 5.35, 1.0), polar(w + 12, 5.35, 1.0), .045) for w in range(0, 360, 12) if abs((w % 180) - 84) > 12]
    for s in (1, -1): n.rein((0, 0, 0), (0, 0, 0 if s > 0 else 180)); [n.kiste(.7, 3.6, 3.4, (e * 1.6, 7.6, -.0), mat='quader') for e in (-1, 1)]; n.kiste(4.0, 1.0, .8, (0, 9.0, 3.2), mat='quader'); [n.fahne((e * 1.6, 9.2, 4.0), 2.8, .8, 1.5) for e in (-1, 1)]; n.raus()
    for w in (30, 150, 210, 330): p = polar(w, 9.3, 3.1); n.fahne(p, 2.8, .8, 1.5)
    n.rein((0, 0, 0), (0, 0, 0)); [n.balken((-8.6, y, 3.2), (-8.6, y, 5.3), .14) for y in (-1.6, 1.6)]; [n.balken((-6.4, y, 2.0), (-6.4, y, 5.1), .14) for y in (-1.6, 1.6)]; n.tuch((-8.8, -1.9, 5.4), (-8.8, 1.9, 5.4), (-6.2, 1.9, 5.15), (-6.2, -1.9, 5.15), .25, 'fahne'); n.raus()

@bau
def burg(n):
    n.fundament(21, 21, tief=2.0); S = 9.0
    for s in (-1, 1):
        for t in (-1, 1): n.rein((s * S, t * S, 0)); _turm(n, 4.0, 8.2, 'bruchstein', False); _zinnen(n, 4.75, 4.75, 8.3); n.dach(-1.9, -1.9, 1.9, 1.9, 9.6, 1.7, 'ziegel', .35, 'holz', dicke=.1); [n.balken((a * 1.8, b * 1.8, 8.3), (a * 1.8, b * 1.8, 9.65), .18) for a in (-1, 1) for b in (-1, 1)]; n.fahne((0, 0, 11.3), 2.6, .9, 1.6); n.raus()
    for a in range(4):
        n.rein((0, 0, 0), (0, 0, a * 90)); L = 14.0
        for e in ((-1, 1) if a == 0 else (0,)):
            l, x = (4.6, e * 4.7) if a == 0 else (L, 0); n.kiste(l, 1.3, 5.4, (x, S, 0), mat='bruchstein', fase=.03, ton=.5); n.rein((x, S + .62, 0)); [n.kiste(n.r.uniform(.5, .9), .2, .42, (-l / 2 + .4 + i * .8, 0, 0), mat='quader', fase=.04, krumm=.02) for i in range(int(l / .8))]; n.raus()
            k = round(l / 1.1); [n.kiste(.6, .4, .8, (x - l / 2 + l / k * (i + .5), S + .45, 5.8), mat='quader', fase=.03, krumm=.01) for i in range(k)]; n.kiste(l, .4, .45, (x, S + .45, 5.38), mat='quader'); [n.kiste(.24, .4, .35, (x - l / 2 + .3 + i * .7, S + .75, 5.0), mat='quader') for i in range(int(l / .7))]
        n.raus()
    for s in (-1, 1): n.rein((s * 2.6, S + .4, 0)); _turm(n, 2.4, 6.6, 'quader', False); _zinnen(n, 3.1, 3.1, 6.7); n.raus()
    n.kiste(3.4, 1.6, 2.4, (0, S + .2, 4.0), mat='quader'); [n.kiste(.3, .18, 3.9, (-1.25 + i * .31, S + .3, .05), mat='holz') for i in range(9)]; [n.kiste(2.9, .08, .2, (0, S + .42, z), mat='bronze') for z in (.8, 2.0, 3.2)]
    n.kiste(16, 16, .12, (0, 0, .02), mat='pflaster'); n.rein((0, -2.2, .1)); n.haus(-4.6, -3.8, 4.6, 3.0, 5.2, 'quader', .6, vorn=[(2.0, 2.6, .8, 1.3, 'fenster'), (4.6, 0, 1.7, 2.8, 'tuer'), (7.2, 2.6, .8, 1.3, 'fenster')], links=[(2, 2.6, .8, 1.3, 'fenster'), (4.8, 2.6, .8, 1.3, 'fenster')], rechts=[(2, 2.6, .8, 1.3, 'fenster'), (4.8, 2.6, .8, 1.3, 'fenster')]); n.haus(-3.6, -3.0, 3.6, 2.2, 4.0, 'bruchstein', .5, vorn=[(1.6, 1.4, .8, 1.3, 'fenster'), (3.6, 1.4, .8, 1.3, 'fenster'), (5.6, 1.4, .8, 1.3, 'fenster')], links=[(2.6, 1.4, .8, 1.3, 'fenster')], rechts=[(2.6, 1.4, .8, 1.3, 'fenster')], z0=5.2, sockel=None, fundament=False); n.kiste(9.9, 7.5, .24, (0, -.4, 5.18), mat='quader'); n.dach(-3.6, -3.0, 3.6, 2.2, 9.2, 2.2, 'ziegel', .5, 'bruchstein'); [n.saeule((x, 4.6, 0), 3.4, .26) for x in (-2.2, 2.2)]; n.kiste(5.4, 2.2, .35, (0, 3.9, 3.4), mat='marmor'); n.raus()
    n.holzstoss((-6.2, 4.6, .1), 5, 1.4); n.karren((5.6, 4.6, .1), 60); [n.fass((6.6, y, .1)) for y in (-1, -.2, .6)]; [n.truhe((-6.6, y, .1), .8, 8) for y in (-2, -1)]

@bau
def mauer(n):
    n.fundament(7.6, 1.7, tief=2.2); n.kiste(7.5, 1.3, 3.2, mat='bruchstein', fase=.04, ton=.5)
    for s in (-1, 1): [n.kiste(n.r.uniform(.45, .8), .18, n.r.uniform(.3, .42), (-3.5 + i * .72 + n.r.uniform(-.05, .05), s * .64, z), mat='quader', fase=.05, krumm=.02) for z in (0,) for i in range(10)]; [n.brocken(.5, .16, .32, (n.r.uniform(-3.4, 3.4), s * .63, n.r.uniform(.5, 2.9)), 'bruchstein', (0, 0, 0), 1, .1) for _ in range(20)]
    n.kiste(7.5, 1.55, .16, (0, 0, 3.2), mat='quader')
    for s in (-1, 1): n.kiste(7.5, .3, .35, (0, s * .62, 3.34), mat='quader'); [n.kiste(.62, .32, .55, (-3.2 + i * 1.07, s * .62, 3.68), mat='quader', fase=.04, krumm=.015) for i in range(7)]

@bau
def tor(n):
    n.fundament(7.6, 2.2, tief=2.2)
    for s in (-1, 1): n.rein((s * 2.6, 0, 0)); n.kiste(2.3, 2.1, 4.6, mat='bruchstein', fase=.04, ton=.5); [n.kiste(.5 if i % 2 else .36, .36 if i % 2 else .5, .38, (a * 1.02, b * .92, i * .39), mat='quader', fase=.03, krumm=.01) for a in (-1, 1) for b in (-1, 1) for i in range(12)]; _zinnen(n, 2.7, 2.5, 4.6); n.kiste(2.7, 2.5, .15, (0, 0, 4.5), mat='quader'); n.fahne((0, .9, 4.7), 2.9, .7, 1.4); n.raus()
    n.kiste(3.2, 1.5, 1.2, (0, 0, 3.2), mat='quader'); _zinnen(n, 3.0, 1.5, 4.4)
    for s in (-1, 1): n.rein((s * 1.42, .3, 0), (0, 0, -s * 62 + (180 if s > 0 else 0))); [n.kiste(.27, .1, 3.0, (.15 + i * .28, 0, .05), mat='holz') for i in range(5)]; [n.kiste(1.35, .05, .14, (.7, .07, z), mat='bronze') for z in (.6, 2.2)]; n.raus()
    n.kiste(3.0, 2.0, .08, (0, 0, 0), mat='pflaster')

@bau
def tempel(n):
    for i in range(4): n.kiste(11.6 - i * .75, 14.2 - i * .75, .3 if i else 1.6, (0, 0, i * .28 if i else -1.3), mat='marmor', fase=.03, ton=.5)
    n.haus(-3.1, -5.0, 3.1, 3.2, 5.2, 'marmor', .45, vorn=[(3.1, 0, 1.9, 3.5, 'tuer')], z0=1.12, sockel=None, fundament=False)
    for i in range(6): n.saeule((-4.25 + i * 1.7, 5.7, 1.1), 5.2, .44); n.saeule((-4.25 + i * 1.7, -5.7, 1.1), 5.2, .44)
    for s in (-1, 1): [n.saeule((s * 4.25, -3.8 + i * 1.9, 1.1), 5.2, .44) for i in range(5)]
    for z, e, h in ((6.3, .0, .55), (6.85, .12, .1), (6.95, .0, .6), (7.55, .35, .22)):
        for s in (-1, 1): n.kiste(9.7 + e * 2, 1.0 + e, h, (0, s * (5.7 + e / 2), z), mat='marmor', fase=.02, ton=.5); n.kiste(1.0 + e, 11.2, h, (s * (4.25 + e / 2), 0, z), mat='marmor', fase=.02, ton=.5)
    for s in (-1, 1): [n.kiste(.42, .06, .55, (-4.3 + i * .78, s * 6.22, 6.97), mat='fahne', fase=.01, ton=.5) for i in range(12)]; [n.kiste(.06, .42, .55, (s * 4.77, -5.1 + i * .79, 6.97), mat='fahne', fase=.01, ton=.5) for i in range(14)]
    n.dach(-4.9, -6.3, 4.9, 6.3, 7.75, 2.1, 'ziegel', .3, 'marmor', first='y', dicke=.5); n.dreh([(.34, 0), (.4, .1), (.2, .3), (.36, .6), (.1, .95), (0, 1.1)], 14, (0, 6.3, 9.9), mat='gold'); [n.dreh([(.2, 0), (.28, .2), (.06, .6), (0, .7)], 10, (s * 5.0, 6.3, 7.8), mat='gold') for s in (-1, 1)]
    for s in (-1, 1):  # Figuren im Giebel, Feuerschalen an der Treppe
        for i, h in enumerate((1.1, .85, .6)): n.dreh([(.16, 0), (.2, h * .3), (.13, h * .55), (.2, h * .75), (.06, h * .82), (.1, h * .9), (.07, h), (0, h * 1.02)], 10, (s * (.55 + i * 1.0), 6.45, 7.85), mat='marmor', beule=.08)
        n.saeule((s * 4.6, 7.9, 0), 1.2, .26, 'quader'); n.dreh([(.12, 0), (.45, .2), (.5, .3), (.42, .3), (0, .16)], 18, (s * 4.6, 7.9, 1.25), mat='bronze'); n.dreh([(.32, 0), (.26, .15), (.12, .4), (0, .65)], 10, (s * 4.6, 7.9, 1.45), mat='glut')
    n.treppe(4.6, 6, (0, 7.0, 0), .36, .18, 'marmor'); n.kiste(1.6, 1.0, 1.0, (0, 9.4, 0), mat='quader'); n.kiste(1.8, 1.2, .14, (0, 9.4, 1.0), mat='marmor')

@bau
def schrein(n):
    [n.kiste(4.0 - i * .7, 4.0 - i * .7, .24 if i else 1.4, (0, 0, i * .22 if i else -1.18), mat='quader') for i in range(3)]; [n.saeule((a * .95, b * .95, .66), 2.1, .13) for a in (-1, 1) for b in (-1, 1)]; n.kiste(2.5, 2.5, .22, (0, 0, 2.76), mat='marmor'); n.dach(-1.2, -1.2, 1.2, 1.2, 2.98, .7, 'ziegel', .18, 'marmor', first='y')
    n.dreh([(.2, 0), (.24, .1), (.15, .4), (.22, .8), (.28, 1.05), (.1, 1.2), (.14, 1.33), (.1, 1.48), (0, 1.52)], 16, (0, -.3, .7), mat='gold'); [n.dreh([(.05, 0), (.14, .08), (.1, .1), (0, .05)], 10, (s * .6, .7, .66), mat='bronze') for s in (-1, 1)]; [n.dreh([(.06, 0), (.07, .06), (0, .22)], 8, (s * .6, .7, .73), mat='glut') for s in (-1, 1)]; [n.busch((s * 1.7, 1.5, 0), .3, 400, 'stoff') for s in (-1, 1)]; n.amphore((.9, 1.3, .44), .6); n.fahne((-1.8, -1.2, 0), 3.0, .6, 1.3); n.fahne((1.8, -1.2, 0), 3.0, .6, 1.3)

@bau
def schrein_a(n):
    [n.kiste(4.4 - i * .8, 4.4 - i * .8, .55 if i else 1.8, (0, 0, i * .5 if i else -1.3), mat='quader', fase=.05, krumm=.02) for i in range(4)]; n.treppe(1.1, 7, (0, 1.5, 0), .26, .29, 'quader'); n.kiste(1.1, .9, 1.4, (0, -.3, 2.0), mat='ocker', fase=.05); n.kiste(.55, .1, .9, (0, .16, 2.0), mat='dunkel'); n.kiste(1.4, 1.2, .25, (0, -.3, 3.4), mat='quader'); [n.kiste(.18, .9, .45, (-.5 + i * .33, -.3, 3.65), mat='fahne') for i in range(4)]
    for s in (-1, 1): n.dreh([(.22, 0), (.3, .2), (.22, .26)], 12, (s * 1.2, 1.2, 1.0), mat='terrakotta'); n.dreh([(.18, 0), (.15, .15), (0, .5)], 9, (s * 1.2, 1.2, 1.2), mat='glut')

@bau
def statue(n):
    [n.kiste(3.0 - i * .6, 3.0 - i * .6, .3 if i else 1.5, (0, 0, i * .28 if i else -1.22), mat='marmor') for i in range(3)]; n.kiste(1.3, 1.3, 1.2, (0, 0, .85), mat='marmor'); n.kiste(1.5, 1.5, .14, (0, 0, 2.05), mat='marmor'); _figur(n, (0, 0, 2.15), 2.9, 'marmor'); [n.busch((s * 1.6, 1.3, 0), .3, 400, 'fahne') for s in (-1, 1)]

def _figur(n, at, h, mat, arm=True):
    """Stehende Gottheit im langen Gewand, eine Hand erhoben."""
    s = h / 2.9; n.rein(at); R = n.r
    def gewand(u, v):
        w = u * 2 * math.pi; r = [(.0, .46), (.25, .40), (.5, .33), (.62, .26), (.78, .36), (.9, .33), (1, .13)]; k = 0
        while r[k + 1][0] < v and k < 5: k += 1
        t = (v - r[k][0]) / (r[k + 1][0] - r[k][0]); q = (r[k][1] * (1 - t) + r[k + 1][1] * t) * (1 + .10 * math.sin(w * 11 + v * 3) * (1 - v) ** .5 + .03 * math.sin(w * 23)); return (math.cos(w) * q * s, math.sin(w) * q * .72 * s, v * 2.25 * s)
    n.flaeche(gewand, 66, 24, mat, .5, uvm=(2, 2)); n.dreh([(.12 * s, -.05 * s), (.085 * s, .03 * s), (.08 * s, .16 * s)], 14, (0, 0, 2.2 * s), mat=mat, ton=.5); n.dreh([(.02 * s, 0), (.1 * s, .03 * s), (.145 * s, .14 * s), (.155 * s, .24 * s), (.13 * s, .34 * s), (.06 * s, .4 * s), (0, .41 * s)], 18, (0, .02, 2.3 * s), mat=mat, ton=.5); n.dreh([(.16 * s, 0), (.175 * s, .03 * s), (.16 * s, .06 * s)], 18, (0, .02, 2.53 * s), mat='gold'); n.kiste(.045 * s, .08 * s, .09 * s, (0, .17 * s, 2.43 * s), mat=mat, ton=.5)
    for w in range(0, 360, 30): n.dreh([(.018 * s, 0), (0, .16 * s)], 6, tuple(a * s for a in polar(w, .16, 2.56)), (0, 25, w), 'gold')
    if arm: n.stamm((.33 * s, 0, 1.92 * s), (.62 * s, .18 * s, 2.3 * s), .1 * s, .075 * s, mat, 12, 0, .5); n.stamm((.62 * s, .18 * s, 2.3 * s), (.6 * s, .3 * s, 2.95 * s), .075 * s, .05 * s, mat, 12, 0, .5); n.dreh([(.02 * s, 0), (.07 * s, .05 * s), (.05 * s, .16 * s), (0, .2 * s)], 10, (.6 * s, .3 * s, 2.93 * s), mat=mat, ton=.5); n.stamm((-.33 * s, 0, 1.92 * s), (-.5 * s, .1 * s, 1.45 * s), .1 * s, .075 * s, mat, 12, 0, .5); n.stamm((-.5 * s, .1 * s, 1.45 * s), (-.42 * s, .42 * s, 1.3 * s), .075 * s, .05 * s, mat, 12, 0, .5); n.stamm((-.42 * s, .46 * s, 0), (-.42 * s, .46 * s, 2.7 * s), .028 * s, mat='gold', n=10, krumm=0); n.dreh([(.04 * s, 0), (.09 * s, .08 * s), (0, .34 * s)], 8, (-.42 * s, .46 * s, 2.7 * s), mat='gold')
    n.raus()

@bau
def garten(n):
    R = n.r; n.fundament(7.4, 7.4, tief=1.2, mat='pflaster'); [n.kiste(l, b, .4, p, mat='quader') for l, b, p in ((7.4, .3, (0, 3.6, 0)), (7.4, .3, (0, -3.6, 0)), (.3, 6.88, (3.6, 0, 0)), (.3, 6.88, (-3.6, 0, 0)))]
    for a in (-1, 1):
        for b in (-1, 1):
            n.kiste(2.3, 2.3, .22, (a * 2.1, b * 2.1, .05), mat='erde'); [n.busch((a * 2.1 + R.uniform(-.9, .9), b * 2.1 + R.uniform(-.9, .9), .2), R.uniform(.25, .42), 380, R.choice(['fahne', 'stoff', 'gold'])) for _ in range(7)]; x, y = a * 2.1, b * 2.1; n.stamm((x, y, .1), (x, y, 1.0), .05)
            for i in range(700): q = R.random(); w = R.uniform(0, 360); rr = .42 * (1 - q) ** .7 * R.uniform(.75, 1); p = polar(w, rr); n.blatt((x + p[0], y + p[1], .9 + q * 3.2), R.uniform(.12, .2), (60 + R.uniform(-15, 15), 0, w - 90 + R.uniform(-30, 30)))
    n.dreh([(1.1, 0), (1.2, .1), (1.2, .5), (1.05, .5), (1.0, .2), (0, .2)], 32, (0, 0, .05), mat='marmor'); n.dreh([(0, .42), (1.04, .421)], 28, (0, 0, .05), mat='wasser'); n.dreh([(.18, .1), (.12, .5), (.1, .9), (.5, 1.1), (.55, 1.18), (.45, 1.16), (0, 1.1)], 20, (0, 0, .05), mat='marmor'); n.dreh([(0, 1.14), (.46, 1.141)], 20, (0, 0, .05), mat='wasser'); [n.kiste(1.3, .42, .44, (0, s * 2.9, .05), mat='marmor') for s in (-1, 1)]

@bau
def theater(n):
    for j in range(8):
        r = 3.0 + j * .62; h = .35 + j * .36; k = 20 + j * 3
        for i in range(k):
            w = 170 + 200 * (i + .5) / k
            if min(abs(w - t) for t in (210, 270, 330)) < 3.2: [n.kiste(.9, .31, h * .5 * (e + 1) + .8, polar(w, r + .15 + e * .31, -.8), (0, 0, w + 90), 'quader', .02) for e in range(2)] if min(abs(w - t) for t in (210, 270, 330)) < 200 / k * .55 else None; continue
            n.kiste(math.radians(200 / k) * (r + .3) * .985, .64, h + .8, polar(w, r + .31, -.8), (0, 0, w + 90), 'marmor' if j % 3 else 'quader', .025, krumm=.005)
    n.dreh([(0, .03), (2.9, .031)], 40, mat='pflaster'); n.fundament(10, 3.0, (0, 4.2), 1.4, 'quader'); n.kiste(9.0, 2.6, .9, (0, 4.2, 0), mat='quader'); n.kiste(9.2, 2.8, .1, (0, 4.2, .9), mat='holz'); n.haus(-4.4, 5.0, 4.4, 6.6, 3.8, 'ocker', .4, hinten=[(1.6, 0, 1.0, 2.1, 'tuer'), (4.4, 0, 1.4, 2.6, 'tuer'), (7.2, 0, 1.0, 2.1, 'tuer')], z0=.95, sockel=None, fundament=False); [n.saeule((x, 4.6, 1.0), 3.5, .2) for x in (-4.0, -2.0, -1.1, 1.1, 2.0, 4.0)]; n.kiste(9.2, .9, .4, (0, 4.6, 4.5), mat='marmor'); n.dach(-4.4, 4.5, 4.4, 6.6, 4.9, .8, 'ziegel', .3, 'marmor'); [n.dreh([(.0, 0), (.3, .05), (.36, .3), (.25, .62), (0, .7)], 14, (s * 1.6, 4.28, 4.3), (90, 0, 0), 'gold') for s in (-1, 1)]; [n.fahne((s * 4.9, 4.0, 0), 4.6, .8, 1.8) for s in (-1, 1)]

@bau
def orakel(n):
    for i in range(3): n.dreh([(4.2 - i * .5, 0 if i else -1.3), (4.2 - i * .5, .26 * (i + 1) - .03), (4.17 - i * .5, .26 * (i + 1))], 48, mat='marmor', ton=.5)
    for w in range(0, 360, 36):
        if w != 90: n.saeule(polar(w + 18, 2.7, .78), 3.6, .25)
    n.dreh([(2.35, 4.38), (3.05, 4.38), (3.05, 4.8), (3.2, 4.85), (3.2, 5.0), (2.95, 5.02)], 48, mat='marmor', ton=.5)
    for j in range(8):
        a0, a1 = j * math.pi / 2 / 8.6, (j + 1) * math.pi / 2 / 8.6; k = 40
        for i in range(k): w0, w1 = 2 * math.pi * (i + .02) / k, 2 * math.pi * (i + .98) / k; n.flaeche(lambda u, v, a0=a0, a1=a1, w0=w0, w1=w1: (math.cos(w0 + (w1 - w0) * u) * (3.0 * math.cos(a0 + (a1 - a0) * v * 1.15) + .04 * (1 - v)), math.sin(w0 + (w1 - w0) * u) * (3.0 * math.cos(a0 + (a1 - a0) * v * 1.15) + .04 * (1 - v)), 5.0 + 2.1 * math.sin(a0 + (a1 - a0) * v * 1.15) + .02 * (1 - v)), 1, 2, 'terrakotta', None, True, (.4, .4), .02)
    n.dreh([(.3, 0), (.4, .1), (.15, .3), (.3, .55), (0, .8)], 14, (0, 0, 7.0), mat='gold'); n.dreh([(.7, 0), (.75, .15), (.6, .2), (.55, .75), (.75, .9), (.75, 1.0), (.6, 1.0), (.5, .85), (0, .82)], 28, (0, 0, .78), mat='bronze'); n.dreh([(0, .93), (.6, .931)], 20, (0, 0, .78), mat='glut'); n.treppe(2.0, 3, (0, 3.9, 0), .34, .26, 'marmor')
    for w in (45, 135, 225, 315): p = polar(w, 3.6, .2); n.dreh([(.12, 0), (.1, .8), (.3, 1.0), (.33, 1.1), (.25, 1.1), (0, 1.0)], 14, p, mat='bronze'); n.dreh([(.2, 0), (.15, .15), (0, .45)], 9, (p[0], p[1], 1.25), mat='glut')

@bau
def obelisk(n):
    [n.kiste(4.4 - i * .8, 4.4 - i * .8, .4 if i else 1.6, (0, 0, i * .36 if i else -1.24), mat='fels', fase=.05) for i in range(3)]
    def seite(a):
        n.rein((0, 0, 1.1), (0, 0, a)); n.flaeche(lambda u, v: ((u - .5) * 2 * (1.0 - .42 * v), 1.0 - .42 * v, v * 8.0), 4, 16, 'fels', .2, uvm=(2, 8)); n.flaeche(lambda u, v: ((u - .5) * 2 * .58 * (1 - v), .58 * (1 - v), 8.0 + v * 1.1), 2, 2, 'gold', .5); R = n.r
        for i in range(9):
            z = .7 + i * .8; t = z / 8; y = 1.0 - .42 * t + .012
            for _ in range(3): x = R.uniform(-.5, .5) * (1 - .4 * t); n.kiste(R.choice((.08, .3)), .03, R.choice((.08, .34)), (x, y, z + R.uniform(-.2, .2)), (2.9, 0, 0), 'glut', .005)
        n.raus()
    [seite(a) for a in (0, 90, 180, 270)]
    for w in (45, 135, 225, 315): p = polar(w, 2.5, 0); n.brocken(.8, .8, 1.9, (p[0], p[1], .5), 'fels', (0, 0, w)); n.dreh([(.09, 0), (.12, .2), (0, .6)], 6, (p[0], p[1], 1.35), mat='glut')

@bau
def koloss(n):
    [n.kiste(11 - i * 1.6, 11 - i * 1.6, .8 if i else 2.0, (0, 0, i * .75 if i else -1.25), mat='quader', fase=.05) for i in range(4)]; n.treppe(3.2, 11, (0, 3.2, 0), .22, .275, 'marmor'); n.kiste(5.0, 5.0, 2.6, (0, 0, 3.0), mat='marmor'); n.kiste(5.5, 5.5, .35, (0, 0, 5.6), mat='marmor'); _figur(n, (0, 0, 5.9), 18, 'bronze')
    for a in (-1, 1):
        for b in (-1, 1): n.saeule((a * 4.6, b * 4.6, .75), 2.4, .3); n.dreh([(.14, 0), (.55, .22), (.6, .34), (.5, .34), (0, .2)], 18, (a * 4.6, b * 4.6, 3.2), mat='bronze'); n.dreh([(.4, 0), (.34, .2), (.14, .55), (0, .9)], 10, (a * 4.6, b * 4.6, 3.42), mat='glut')

@bau
def gehege(n):
    R = n.r; [n.stamm(polar(w, 7.6, -.5), tuple(c * .985 for c in polar(w, 7.6))[:2] + (2.6 + R.uniform(-.15, .25),), .17, .15) for w in range(0, 360, 5) if abs((w - 90 + 180) % 360 - 180) > 14]
    for z in (.8, 2.0): [n.stamm(polar(w, 7.45, z), polar(w + 15, 7.45, z), .07) for w in range(105, 435, 15)]
    for s in (-1, 1): n.balken((s * 2.0, 7.5, -.3), (s * 2.0, 7.5, 4.6), .42); n.fahne((s * 2.0, 7.5, 4.6), 2.6, .8, 1.5)
    n.balken((-2.6, 7.5, 4.5), (2.6, 7.5, 4.5), .36); n.dreh([(.5, 0), (.6, .12), (.1, .3), (0, .3)], 20, (0, 7.72, 3.9), (90, 0, 0), 'gold'); n.rein((0, -3.6, 0)); [n.balken((x, y, 0), (x, y, 3.6), .26) for x in (-3.2, 3.2) for y in (-2.0, 2.0)]; n.dach(-3.2, -2.0, 3.2, 2.0, 3.6, 2.0, 'stroh', .6, None); [n.kiste(.2, .05, 3.5, (-3.1 + i * .21, -2.1, 0), mat='holz', krumm=.01) for i in range(30)]; n.dreh([(2.3, 0), (2.5, .2), (2.0, .4), (0, .3)], 26, (0, 0, 0), mat='stroh', beule=.05); n.raus()
    n.dreh([(1.5, -.2), (1.6, .3), (1.4, .32), (1.3, .1), (0, .1)], 26, (4.2, 2.2, 0), mat='quader'); n.dreh([(0, .24), (1.38, .241)], 24, (4.2, 2.2, 0), mat='wasser'); n.stamm((-4.0, 2.5, -.3), (-4.0, 2.5, 3.0), .3, .24, 'rinde', 14); [n.brocken(1.0, .9, .7, (-4.8 + i * .7, -.4 + R.uniform(-.3, .3), .2)) for i in range(3)]

@bau
def felswall(n): [n.brocken(n.r.uniform(1.4, 2.2), n.r.uniform(1.3, 1.9), n.r.uniform(3.2, 5.4), (-3.1 + i * .95, n.r.uniform(-.3, .3), n.r.uniform(.6, 1.2)), 'fels', (n.r.uniform(-9, 9), n.r.uniform(-9, 9), n.r.uniform(0, 360)), 3) for i in range(7)]; [n.brocken(.8, .7, .6, (n.r.uniform(-3.4, 3.4), n.r.choice((-1, 1)) * n.r.uniform(1, 1.6), .1), 'fels') for _ in range(12)]

@bau
def pyramide(n):
    n.fundament(22.5, 22.5, tief=2.0, mat='quader'); H = 1.9
    for j in range(5):
        s = 21 - j * 3.5; z = j * H; k = max(6, round(s / 1.15))
        for a in range(4):
            n.rein((0, 0, z), (0, 0, a * 90))
            for r in range(3): [n.kiste(s / k * .985, .9, H / 3 * .985 - (.0 if r < 2 else .2), (-s / 2 + s / k * (i + .5 + (.5 if r % 2 and i < k - 1 else 0)), s / 2 - .45 - r * .12 - (a % 2) * .03, r * H / 3), mat='quader', fase=.05, krumm=.02) for i in range(k)]
            n.kiste(s + (.1 if a % 2 else -.92), .5, .22, (0, s / 2 - .15, H - .2), mat='quader', fase=.03)
            if j in (1, 3): [n.kiste(.5, .18, .9, (-s / 2 + .9 + i * 1.5, s / 2 - .05, .5), mat='fahne', fase=.03) for i in range(int(s / 1.5)) if abs(-s / 2 + .9 + i * 1.5) > 2.6]
            n.raus()
        n.kiste(s - 1.2, s - 1.2, .12, (0, 0, z + H - .1), mat='quader', ton=.5)
    for a in (0, 90, 180, 270):
        n.rein((0, 0, 0), (0, 0, a)); k = 30
        for i in range(k): t = i / k; n.kiste(3.4, .6, .36, (0, 10.9 - t * 7.3 + .25, t * 5 * H), mat='quader', fase=.03, krumm=.006)
        for s in (-1, 1): n.rein((s * 2.0, 10.9, 0), (0, 0, 0)); n.vieleck([(0, 0), (-7.4, 5 * H), (-7.4, 5 * H + .7), (.3, .7), (.3, 0)], .5, 'quader', dreh=(0, 0, 90)); n.raus(); n.brocken(.9, 1.2, 1.0, (s * 2.0, 11.2, .5), 'quader', (0, 0, 0), 2, .05); n.dreh([(.26, 0), (.34, .24), (.25, .3)], 12, (s * 2.0, 3.3, 5 * H + .1), mat='terrakotta'); n.dreh([(.22, 0), (.2, .2), (.08, .5), (0, .75)], 9, (s * 2.0, 3.3, 5 * H + .36), mat='glut')
        n.raus()
    n.haus(-2.3, -2.3, 2.3, 1.7, 2.6, 'ocker', .5, vorn=[(2.3, 0, 1.5, 2.0, 'bogen')], z0=5 * H, sockel=None, fundament=False); [n.kiste(5.2 - i * .7, 4.6 - i * .7, .4, (0, -.3, 5 * H + 2.6 + i * .4), mat='quader') for i in range(3)]; [n.kiste(.3, 3.0, .9, (-1.6 + i * .8, -.3, 5 * H + 3.8), mat='fahne', fase=.05) for i in range(5)]; [n.fahne((s * 2.9, 2.6, 5 * H), 4.4, .9, 2.0) for s in (-1, 1)]


# --- Kleinkram und Ausrüstung ---
@bau
def geruest(n):
    """Baugerüst für eine 1 m breite Einheit; wird auf die Größe des Gebäudes gestreckt gesetzt."""
    for s in range(4):
        n.rein((0, 0, 0), (0, 0, s * 90)); [n.stamm((x, 3.0, -.4), (x, 3.0, 4.4), .06, .05) for x in (-3.0, -1.0, 1.0)]
        for z in (1.5, 3.2): n.stamm((-3.3, 3.0, z), (3.3, 3.0, z), .045); [n.kiste(2.9, .24, .05, (-1.5 + i * 3.0, 2.72 - k * .26, z + .06), (0, 0, n.r.uniform(-1, 1)), 'holz') for i in range(2) for k in range(2)]
        n.stamm((-3, 3, .1), (-1, 3, 3.1), .035); n.raus()
    n.leiter((1.9, 3.9, 0), (1.9, 3.1, 1.7)); n.holzstoss((-4.0, 1.0, 0), 4, 1.6); [n.brocken(.45, .4, .35, (3.9 + n.r.gauss(0, .2), n.r.gauss(0, .5), .15 + i * .05), 'bruchstein', n=1) for i in range(9)]

@bau
def truemmer(n):
    R = n.r; [n.brocken(R.uniform(.3, .9), R.uniform(.3, .8), R.uniform(.2, .6), (R.gauss(0, 1.9), R.gauss(0, 1.9), R.uniform(0, .5)), R.choice(('bruchstein', 'bruchstein', 'putz', 'dunkel'))) for _ in range(60)]; [n.balken((R.gauss(0, 1.6), R.gauss(0, 1.6), R.uniform(0, .4)), (R.gauss(0, 2.6), R.gauss(0, 2.6), R.uniform(.1, 1.3)), R.uniform(.1, .2), 'dunkel' if R.random() < .6 else 'holz') for _ in range(16)]; [n.kiste(.26, .36, .03, (R.gauss(0, 2.1), R.gauss(0, 2.1), .08 + R.uniform(0, .2)), (R.uniform(-30, 30), R.uniform(-30, 30), R.uniform(0, 360)), 'terrakotta', .005) for _ in range(80)]

@bau
def lagerfeuer(n):
    R = n.r; [n.brocken(.42, .34, .3, polar(i * 360 / 11 + R.uniform(-5, 5), .95, .08), 'fels') for i in range(11)]; n.dreh([(.9, 0), (.6, .07), (0, .1)], 20, mat='dunkel')
    for i in range(7): w = i * 51; p = polar(w, .72, .04); n.stamm(p, polar(w + 170, .08, .62), .075, .05, 'rinde', 9, .03)
    for i in range(5): n.stamm(polar(i * 72 + 20, .5, .09), polar(i * 72 + 190, .35, .12), .07, .06, 'dunkel', 9, .02)
    [n.brocken(.16, .13, .1, polar(R.uniform(0, 360), R.uniform(0, .55), .12), 'glut', n=1) for _ in range(40)]
    for i in range(4): w = i * 90 + 35; p = polar(w, 3.1); d = math.radians(w + 90); n.stamm((p[0] - math.cos(d) * .95, p[1] - math.sin(d) * .95, .2), (p[0] + math.cos(d) * .95, p[1] + math.sin(d) * .95, .2), .24, .22, 'rinde', 14, .02)

def _einzel(name, f): f.__name__ = name; bau(f)
_einzel('speer', lambda n: (n.stamm((0, 0, -.9), (0, 0, 1.1), .016, .014, 'holz', 8, 0), n.dreh([(.02, 0), (.022, .05), (.04, .09), (.03, .2), (0, .34)], 8, (0, 0, 1.08), mat='bronze'))) 
_einzel('schwert', lambda n: (n.dreh([(.016, -.1), (.02, 0), (.016, .1)], 8, mat='leder'), n.kiste(.17, .04, .03, (0, 0, .1), mat='bronze'), n.vieleck([(-.03, .12), (.03, .12), (.034, .5), (0, .68), (-.034, .5)], .012, 'bronze'), n.dreh([(.0, 0), (.026, .02), (0, .05)], 8, (0, 0, -.15), mat='gold')))
_einzel('schildrund', lambda n: (n.dreh([(.46, 0), (.47, .02), (.42, .05), (.3, .1), (.1, .14), (0, .145)], 32, mat='bronze', ton=.4), n.dreh([(.30, .1), (.33, .098), (.33, .085)], 32, mat='fahne')))
def bogen(n):
    P = [(0, .28 * math.sin(math.pi * t / 12) - .05 * math.sin(3 * math.pi * t / 12), -.72 + 1.44 * t / 12) for t in range(13)]; [n.stamm(P[i], P[i + 1], .016 - abs(i - 5.5) * .0014, mat='holz', n=7, krumm=0) for i in range(12)]; n.stamm(P[0], P[-1], .003, mat='stoff', n=4, krumm=0); n.dreh([(.02, -.06), (.022, 0), (.02, .06)], 8, (0, .33, 0), mat='leder')
bau(bogen)
_einzel('pfeil', lambda n: (n.stamm((0, -.4, 0), (0, .36, 0), .006, mat='holz', n=5, krumm=0), n.dreh([(.014, 0), (0, .07)], 5, (0, .36, 0), (-90, 0, 0), 'bronze'), [n.kiste(.05, .1, .002, (0, -.35, 0), (0, w, 0), 'stoff', .001, True) for w in (0, 60, 120)]))
_einzel('bolzen', lambda n: (n.stamm((0, -1, 0), (0, .8, 0), .035, mat='holz', n=8, krumm=0), n.dreh([(.07, 0), (0, .35)], 8, (0, .8, 0), (-90, 0, 0), 'bronze')))
_einzel('spitzhacke', lambda n: (n.stamm((0, 0, -.35), (0, 0, .5), .018, mat='holz', n=8, krumm=0), n.stamm((0, 0, .46), (0, .3, .4), .024, .006, 'bronze', 8, 0), n.stamm((0, 0, .46), (0, -.3, .4), .024, .006, 'bronze', 8, 0)))
_einzel('sichel', lambda n: (n.stamm((0, 0, -.12), (0, 0, .06), .018, mat='holz', n=8, krumm=0), [n.kiste(.006, .05, .05, (0, .2 - .2 * math.cos(a / 9 * 3.6), .08 + .2 * math.sin(a / 9 * 3.6)), (90 - a * 23, 0, 0), 'bronze', .001, True) for a in range(9)]))
_einzel('hammer', lambda n: (n.stamm((0, 0, -.25), (0, 0, .25), .016, mat='holz', n=8, krumm=0), n.kiste(.07, .18, .08, (0, 0, .22), mat='bronze', fase=.01)))
_einzel('helm', lambda n: (n.dreh([(.125, -.05), (.13, .02), (.118, .09), (.07, .15), (0, .17)], 22, mat='bronze'), [n.kiste(.03, .04, .11, (0, .12 - i * .03, .14 + .05 * math.sin(i / 9 * 3.1)), (0, 0, 0), 'fahne', .006) for i in range(10)], [n.kiste(.012, .07, .11, (s * .115, .05, -.15), mat='bronze') for s in (-1, 1)]))
_einzel('federschmuck', lambda n: (n.dreh([(.12, 0), (.125, .05), (.118, .06)], 20, mat='gold'), [n.vieleck([(-.018, 0), (.018, 0), (.035, .3), (0, .42), (-.035, .3)], .006, ('fahne', 'laub', 'gold')[i % 3], (math.sin(math.radians(-75 + i * 12.5)) * .1, -.05, .03), (12, -75 + i * 12.5, 0)) for i in range(13)]))
_einzel('keule', lambda n: (n.stamm((0, 0, -.2), (0, 0, .15), .02, mat='holz', n=8, krumm=0), n.kiste(.09, .03, .5, (0, 0, .13), mat='holz', fase=.01), [n.vieleck([(0, -.03), (.05, 0), (0, .03)], .01, 'dunkel', (s * .045, 0, .2 + i * .075), (0, 0 if s > 0 else 180, 0)) for s in (-1, 1) for i in range(6)]))
_einzel('korb', lambda n: (n.dreh([(.17, 0), (.23, .2), (.25, .26), (.22, .26), (.16, .04), (0, .04)], 20, mat='stroh'), [n.brocken(.1, .1, .09, (n.r.uniform(-.13, .13), n.r.uniform(-.13, .13), .24), ('korn', 'terrakotta', 'laub')[i % 3], n=1, rau=.04) for i in range(14)]))
_einzel('holzlast', lambda n: [n.stamm((n.r.uniform(-.09, .09), -.5, n.r.uniform(-.09, .09)), (n.r.uniform(-.09, .09), .5, n.r.uniform(-.09, .09)), .045, .04, 'rinde', 8, .01) for _ in range(6)])
_einzel('erzlast', lambda n: (n.dreh([(.15, 0), (.2, .22), (.18, .22), (.13, .03), (0, .03)], 16, mat='leder'), [n.brocken(.14, .13, .12, (n.r.uniform(-.1, .1), n.r.uniform(-.1, .1), .2), 'bronze' if i % 2 else 'fels', n=1) for i in range(10)]))
def belagerer(n):
    """Fahrbares Katapult."""
    [n.balken((s * .7, -1.5, .6), (s * .7, 1.5, .6), .2) for s in (-1, 1)]; [n.balken((-.85, y, .6), (.85, y, .6), .18) for y in (-1.3, 0, 1.3)]; [n.rad((s * 1.0, y, .5), .5, (0, 0, 90)) for s in (-1, 1) for y in (-1.0, 1.0)]; [n.balken((s * .7, .3, .7), (s * .7, .3, 2.1), .2) for s in (-1, 1)]; [n.balken((s * .7, 1.3, .7), (s * .7, .35, 1.9), .12) for s in (-1, 1)]; n.balken((-.9, .32, 2.05), (.9, .32, 2.05), .2); n.stamm((-.7, -.1, .8), (.7, -.1, .8), .15, mat='stoff'); a = Netz(7); a.stamm((0, 0, 0), (0, -2.0, .15), .1, .07, 'holz'); a.dreh([(0, 0), (.22, .03), (.3, .18), (.27, .18), (.18, .07), (0, .05)], 14, (0, -2.1, .12), mat='holz'); a.brocken(.4, .4, .38, (0, -2.1, .34), n=1); return {'arm': (a, (0, -.1, .8))}
bau(belagerer)
