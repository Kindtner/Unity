"""Bausteine für Gebäude: jedes Brett, jeder Ziegel und jeder Stein ist echtes Drahtgitter. Maße in Metern, vorn ist +Y."""
import math, random
import numpy as np

STOFFE = ['putz', 'ocker', 'bruchstein', 'quader', 'marmor', 'terrakotta', 'holz', 'rinde', 'stroh', 'stoff', 'bronze', 'erde', 'pflaster', 'fels', 'laub', 'korn', 'gold', 'glut', 'wasser', 'fahne', 'leder', 'dunkel']

STEIN = ('putz', 'ocker', 'bruchstein', 'quader', 'marmor', 'pflaster')  # Lagen laufen waagerecht


def rot(rx=0, ry=0, rz=0):
    a, b, c = (math.radians(v) for v in (rx, ry, rz)); ca, sa, cb, sb, cc, sc = math.cos(a), math.sin(a), math.cos(b), math.sin(b), math.cos(c), math.sin(c)
    return np.array([[cc, -sc, 0], [sc, cc, 0], [0, 0, 1]]) @ np.array([[cb, 0, sb], [0, 1, 0], [-sb, 0, cb]]) @ np.array([[1, 0, 0], [0, ca, -sa], [0, sa, ca]])


class Netz:
    def __init__(self, saat=1):
        self.v, self.n, self.uv, self.f, self.m, self.c = [], [], [], [], [], []; self.zahl = 0; self.r = random.Random(saat); self.stapel = [(np.eye(3), np.zeros(3))]

    # --- Lage ---
    def rein(self, at=(0, 0, 0), dreh=(0, 0, 0)):
        R, t = self.stapel[-1]; self.stapel.append((R @ rot(*dreh), R @ np.array(at, float) + t))

    def raus(self): self.stapel.pop()

    def roh(self, v, n, uv, f, mat, ton=None, at=(0, 0, 0), dreh=(0, 0, 0)):
        R, t = self.stapel[-1]; Q = R @ rot(*dreh); p = R @ np.array(at, float) + t; v = np.asarray(v, float) @ Q.T + p; n = np.asarray(n, float) @ Q.T
        ton = self.r.random() if ton is None else ton; uv = np.asarray(uv, float) + (self.r.random() * 7, self.r.random() * 7)
        self.v.append(v); self.n.append(n); self.uv.append(uv); self.c.append(np.full(len(v), ton)); self.f += [tuple(i + self.zahl for i in q) for q in f]; self.m += [STOFFE.index(mat)] * len(f); self.zahl += len(v)

    # --- Körper ---
    def kiste(self, l, b, h, at=(0, 0, 0), dreh=(0, 0, 0), mat='holz', fase=.02, mitte=False, krumm=0, ton=None):
        """Quader mit gebrochenen Kanten. Steht auf z=0, außer bei mitte=True. Die Maserung läuft längs der längsten Seite."""
        s = np.array([l, b, h], float) / 2; fase = min(fase, s.min() * .7); V, N, U, F = [], [], [], []; lang = 2 if mat in STEIN and h > .5 else int(np.argmax(s)); ix = {}
        ecke = {}
        if krumm:
            for a in (-1, 1):
                for c in (-1, 1):
                    for d in (-1, 1): ecke[(a, c, d)] = np.array([self.r.uniform(-krumm, krumm) for _ in range(3)])
        for ax in range(3):
            u, w = [(1, 2), (2, 0), (0, 1)][ax]
            for sg in (-1, 1):
                q = []
                for a, c in ((-1, -1), (1, -1), (1, 1), (-1, 1)):
                    p = np.zeros(3); p[ax] = sg * s[ax]; p[u] = a * (s[u] - fase); p[w] = c * (s[w] - fase); k = [0, 0, 0]; k[ax], k[u], k[w] = sg, a, c
                    if krumm: p = p + ecke[tuple(k)]
                    nn = np.zeros(3); nn[ax] = sg; ix[(ax, tuple(k))] = len(V); q.append(len(V)); V.append(p); N.append(nn)
                    e, g = (u, w) if w == lang else (w, u) if u == lang else (u, w); U.append((p[e], p[g]))
                F.append(tuple(q) if sg > 0 else tuple(reversed(q)))
        for ax in range(3):
            u, w = [(1, 2), (2, 0), (0, 1)][ax]
            for a in (-1, 1):
                for c in (-1, 1):
                    k0, k1 = [0, 0, 0], [0, 0, 0]; k0[ax], k1[ax] = -1, 1; k0[u] = k1[u] = a; k0[w] = k1[w] = c
                    q = (ix[(u, tuple(k0))], ix[(u, tuple(k1))], ix[(w, tuple(k1))], ix[(w, tuple(k0))]); nn = np.cross(V[q[1]] - V[q[0]], V[q[2]] - V[q[0]]); F.append(q if nn @ (N[q[0]] + N[q[2]]) > 0 else tuple(reversed(q)))
        for k in [(a, b_, c) for a in (-1, 1) for b_ in (-1, 1) for c in (-1, 1)]:
            q = (ix[(0, k)], ix[(1, k)], ix[(2, k)]); nn = np.cross(V[q[1]] - V[q[0]], V[q[2]] - V[q[0]]); F.append(q if nn @ np.array(k) > 0 else tuple(reversed(q)))
        V = np.array(V)
        if not mitte: V[:, 2] += s[2]
        self.roh(V, N, U, F, mat, ton, at, dreh)

    def dreh(self, profil, n=16, at=(0, 0, 0), dreh=(0, 0, 0), mat='marmor', rillen=0, tief=.06, ton=None, teil=1.0, beule=0):
        """Drehkörper aus (Radius, Höhe)-Punkten von unten nach oben."""
        V, N, U, F = [], [], [], []; P = profil; m = n + 1; weg = 0; rb = [self.r.uniform(-beule, beule) for _ in range(n)]; rb.append(rb[0])
        for j, (r, z) in enumerate(P):
            a, b = P[max(0, j - 1)], P[min(len(P) - 1, j + 1)]; dr, dz = b[0] - a[0], b[1] - a[1]; L = math.hypot(dr, dz) or 1
            if j: weg += math.hypot(r - P[j - 1][0], z - P[j - 1][1])
            for i in range(m):
                w = 2 * math.pi * teil * i / n; rr = r * (1 - tief * (.5 + .5 * math.cos(w * rillen)) * (1 if rillen else 0)) + rb[i] * r; cw, sw = math.cos(w), math.sin(w)
                tn = tief * .5 * rillen * math.sin(w * rillen) if rillen else 0; nn = np.array([cw * dz / L + sw * tn, sw * dz / L - cw * tn, -dr / L]); V.append((rr * cw, rr * sw, z)); N.append(nn / (np.linalg.norm(nn) or 1)); U.append((w * max(.05, max(p[0] for p in P)), weg))
        for j in range(len(P) - 1):
            for i in range(n): F.append((j * m + i, j * m + i + 1, (j + 1) * m + i + 1, (j + 1) * m + i))
        for j, zn in ((0, -1), (len(P) - 1, 1)):
            r, z = P[j]
            if r < .002: continue
            k = len(V); V.append((0, 0, z)); N.append((0, 0, zn)); U.append((0, 0))
            for i in range(m): w = 2 * math.pi * teil * i / n; V.append((r * math.cos(w), r * math.sin(w), z)); N.append((0, 0, zn)); U.append((r * math.cos(w), r * math.sin(w)))
            F += [(k, k + 1 + i, k + 2 + i) if zn > 0 else (k, k + 2 + i, k + 1 + i) for i in range(n)]
        self.roh(V, N, U, F, mat, ton, at, dreh)

    def stamm(self, a, b, r0, r1=None, mat='rinde', n=9, krumm=.03, ton=None):
        """Rundholz oder Seil von Punkt a nach b."""
        a, b = np.array(a, float), np.array(b, float); d = b - a; L = np.linalg.norm(d); z = d / L; x = np.cross(z, (0, 0, 1) if abs(z[2]) < .9 else (1, 0, 0)); x /= np.linalg.norm(x); y = np.cross(z, x); r1 = r0 if r1 is None else r1
        V, N, U, F = [], [], [], []; K = max(2, int(L / .5) + 1); m = n + 1; off = [np.array([self.r.uniform(-krumm, krumm), self.r.uniform(-krumm, krumm)]) if 0 < k < K else np.zeros(2) for k in range(K + 1)]
        for k in range(K + 1):
            t = k / K; r = r0 + (r1 - r0) * t; c = a + d * t + x * off[k][0] + y * off[k][1]
            for i in range(m): w = 2 * math.pi * i / n; nn = x * math.cos(w) + y * math.sin(w); V.append(c + nn * r); N.append(nn); U.append((w * r0, t * L))
        for k in range(K):
            for i in range(n): F.append((k * m + i, k * m + i + 1, (k + 1) * m + i + 1, (k + 1) * m + i))
        for k, s in ((0, -1), (K, 1)):
            c = a if k == 0 else b; o = len(V); V.append(c); N.append(z * s); U.append((0, 0)); rr = r0 if k == 0 else r1
            for i in range(m): w = 2 * math.pi * i / n; q = x * math.cos(w) + y * math.sin(w); V.append(c + q * rr); N.append(z * s); U.append((math.cos(w) * rr, math.sin(w) * rr))
            F += [(o, o + 1 + i, o + 2 + i) if s > 0 else (o, o + 2 + i, o + 1 + i) for i in range(n)]
        self.roh(V, N, U, F, mat, ton)

    def flaeche(self, punkt, nu, nv, mat, ton=None, doppelt=False, uvm=(1, 1), dicke=0):
        """Gitterfläche aus punkt(u, v) mit u, v von 0 bis 1."""
        P = np.array([[punkt(i / nu, j / nv) for i in range(nu + 1)] for j in range(nv + 1)], float); du = np.gradient(P, axis=1); dv = np.gradient(P, axis=0); N = np.cross(du, dv); N /= np.linalg.norm(N, axis=2, keepdims=True) + 1e-9
        U = [(i / nu * uvm[0], j / nv * uvm[1]) for j in range(nv + 1) for i in range(nu + 1)]; m = nu + 1; F = [(j * m + i, j * m + i + 1, (j + 1) * m + i + 1, (j + 1) * m + i) for j in range(nv) for i in range(nu)]
        ton = self.r.random() if ton is None else ton; self.roh(P.reshape(-1, 3), N.reshape(-1, 3), U, F, mat, ton)
        if doppelt: self.roh((P - N * max(dicke, .004)).reshape(-1, 3), -N.reshape(-1, 3), U, [tuple(reversed(q)) for q in F], mat, ton)

    def vieleck(self, pts, dicke, mat, at=(0, 0, 0), dreh=(0, 0, 0), ton=None):
        """Flache Platte mit beliebigem (konvexem) Umriss in der XZ-Ebene, Dicke längs Y."""
        V, N, U, F = [], [], [], []; h = dicke / 2; k = len(pts)
        for s in (1, -1):
            o = len(V)
            for x, z in pts: V.append((x, s * h, z)); N.append((0, s, 0)); U.append((x, z))
            F.append(tuple(range(o, o + k)) if s < 0 else tuple(reversed(range(o, o + k))))
        for i in range(k):
            a, b = pts[i], pts[(i + 1) % k]; L = math.hypot(b[0] - a[0], b[1] - a[1]) or 1; nn = ((b[1] - a[1]) / L, 0, -(b[0] - a[0]) / L); o = len(V)
            for (x, z), y, u in ((a, -h, 0), (b, -h, L), (b, h, L), (a, h, 0)): V.append((x, y, z)); N.append(nn); U.append((u, y))
            F.append((o, o + 1, o + 2, o + 3))
        # Umlauf prüfen
        fl = sum(pts[i][0] * pts[(i + 1) % k][1] - pts[(i + 1) % k][0] * pts[i][1] for i in range(k))
        if fl < 0: F = [tuple(reversed(q)) for q in F]; N = [(n[0] * (-1 if abs(n[1]) < .5 else 1), n[1], n[2] * (-1 if abs(n[1]) < .5 else 1)) for n in N]
        self.roh(V, N, U, F, mat, ton, at, dreh)

    def brocken(self, l, b, h, at, mat='fels', dreh=None, n=2, rau=.16):
        """Unregelmäßiger Stein: verbeulte Kugel, abgeflacht."""
        t = (1 + 5 ** .5) / 2; V = [np.array(p, float) / math.hypot(1, t) for p in [(-1, t, 0), (1, t, 0), (-1, -t, 0), (1, -t, 0), (0, -1, t), (0, 1, t), (0, -1, -t), (0, 1, -t), (t, 0, -1), (t, 0, 1), (-t, 0, -1), (-t, 0, 1)]]
        F = [(0, 11, 5), (0, 5, 1), (0, 1, 7), (0, 7, 10), (0, 10, 11), (1, 5, 9), (5, 11, 4), (11, 10, 2), (10, 7, 6), (7, 1, 8), (3, 9, 4), (3, 4, 2), (3, 2, 6), (3, 6, 8), (3, 8, 9), (4, 9, 5), (2, 4, 11), (6, 2, 10), (8, 6, 7), (9, 8, 1)]
        for _ in range(n):
            ix, G = {}, []
            def mi(a, c):
                k = (min(a, c), max(a, c))
                if k not in ix: p = V[a] + V[c]; V.append(p / np.linalg.norm(p)); ix[k] = len(V) - 1
                return ix[k]
            for a, c, d in F: x, y, z = mi(a, c), mi(c, d), mi(d, a); G += [(a, x, z), (c, y, x), (d, z, y), (x, y, z)]
            F = G
        R = self.r; eb = [(np.array([R.gauss(0, 1) for _ in range(3)]), R.uniform(.52, .86)) for _ in range(15 if n > 1 else 9)]; V = np.array(V)
        for w, d in eb: w = w / np.linalg.norm(w); s = V @ w; V = V - np.outer(np.maximum(0, s - d) * .93, w)
        V = V / max(.5, np.abs(V).max()) * .97; ph = [R.uniform(0, 6.28) for _ in range(6)]; V = V * (1 + .05 * np.sin(V[:, :1] * 5 + ph[0]) * np.sin(V[:, 1:2] * 6 + ph[1]) + .03 * np.sin(V[:, 2:3] * 13 + ph[2] + V[:, :1] * 7))
        V = V + np.array([[R.uniform(-rau, rau) * .25 for _ in range(3)] for _ in V]); V = V * (l / 2, b / 2, h / 2); N = np.zeros_like(V)
        for q in F: nn = np.cross(V[q[1]] - V[q[0]], V[q[2]] - V[q[0]]); N[list(q)] += nn
        N /= np.linalg.norm(N, axis=1, keepdims=True) + 1e-9; self.roh(V, N, [(p[0] + p[2] * .5, p[1] + p[2] * .6) for p in V], F, mat, None, at, dreh or (R.uniform(-20, 20), R.uniform(-20, 20), R.uniform(0, 360)))

    # --- Bauteile ---
    def wand(self, a, b, h, dicke, mat, loecher=(), z0=0.0, sockel=None):
        """Wand von a nach b (Außenseite rechts der Laufrichtung). loecher: (Mitte entlang, unten, Breite, Höhe, Art) mit Art tuer, fenster, bogen, leer."""
        (ax, ay), (bx, by) = a, b; L = math.hypot(bx - ax, by - ay); w = math.degrees(math.atan2(by - ay, bx - ax)); self.rein((ax, ay, z0), (0, 0, w)); y = dicke / 2
        x = 0.0
        for m, u, br, ho, art in sorted(loecher):
            l, r = m - br / 2, m + br / 2
            if l - x > .01: self.kiste(l - x, dicke, h, (x + (l - x) / 2, y, 0), mat=mat, fase=.012, ton=.5)
            if u > .02: self.kiste(br, dicke, u, (m, y, 0), mat=mat, fase=.005, ton=.5)
            if h - u - ho > .02: self.kiste(br, dicke, h - u - ho, (m, y, u + ho), mat=mat, fase=.005, ton=.5)
            self.oeffnung(m, u, br, ho, art, dicke); x = r
        if L - x > .01: self.kiste(L - x, dicke, h, (x + (L - x) / 2, y, 0), mat=mat, fase=.012, ton=.5)
        if sockel: self.sockel(L, sockel, loecher)
        self.raus()

    def sockel(self, L, h, loecher=()):
        x = 0
        while x < L - .05:
            l = min(self.r.uniform(.32, .68), L - x)
            if not any(art in ('tuer', 'bogen') and abs(x + l / 2 - m) < (br + l) / 2 and u < .1 for m, u, br, ho, art in loecher): self.kiste(l - .015, .16, h * self.r.uniform(.88, 1.06), (x + l / 2, -.03, -.02), mat='bruchstein', fase=.03, krumm=.015)
            x += l

    def oeffnung(self, m, u, b, h, art, d):
        y = d / 2
        if art == 'leer': return
        self.kiste(b, .03, h, (m, d * .8, u), mat='dunkel', fase=.001)
        self.kiste(b + .46, d * .55, .2, (m, d * .18, u + h), mat='holz', fase=.02, krumm=.01)
        for s in (-1, 1): self.kiste(.11, d * .5, h, (m + s * (b / 2 - .03), d * .2, u), mat='holz', fase=.012)
        if art == 'tuer':
            k = max(3, round(b / .2)); bw = (b - .16) / k
            for i in range(k): self.kiste(bw - .012, .05, h - .04, (m - b / 2 + .08 + bw * (i + .5), d * .5, u + .02), mat='holz', fase=.008)
            for z in (.25, .72): self.kiste(b - .2, .035, .1, (m, d * .5 - .04, u + h * z), mat='bronze', fase=.01)
            self.dreh([(.05, 0), (.05, .03)], 10, (m + b * .3, d * .5 - .05, u + h * .5), (90, 0, 0), 'bronze'); self.kiste(b + .5, .55, .16, (m, -.22, -.03), mat='quader', fase=.03, krumm=.01)
        elif art == 'fenster':
            self.kiste(b + .24, d * .6, .1, (m, d * .1, u - .1), mat='holz', fase=.02)
            for s in (-1, 1):
                self.rein((m + s * (b / 2 + .02), -.02, u), (0, 0, -s * self.r.uniform(4, 24)))
                bw = b / 2; k = 3
                for i in range(k): self.kiste(bw / k - .01, .035, h, (s * bw * (i + .5) / k, -.02, 0), mat='holz', fase=.006)
                for z in (.2, .75): self.kiste(bw * .95, .03, .07, (s * bw / 2, -.05, h * z), mat='holz', fase=.006)
                self.raus()

    def haus(self, x0, y0, x1, y1, h, mat='putz', dicke=.36, vorn=(), hinten=(), links=(), rechts=(), z0=0.0, sockel=.5, fundament=True):
        """Vier Wände. Die Löcher zählen jeweils von links nach rechts, von außen gesehen."""
        self.wand((x1, y1), (x0, y1), h, dicke, mat, vorn, z0, sockel); self.wand((x0, y0), (x1, y0), h, dicke, mat, hinten, z0, sockel); 
        e = lambda l: [(m - dicke, *r) for m, *r in l]  # Seitenwände sitzen zwischen Vorder- und Rückwand
        self.wand((x0, y1 - dicke), (x0, y0 + dicke), h, dicke, mat, e(links), z0, sockel); self.wand((x1, y0 + dicke), (x1, y1 - dicke), h, dicke, mat, e(rechts), z0, sockel)
        if fundament: self.fundament(x1 - x0 + .24, y1 - y0 + .24, ((x0 + x1) / 2, (y0 + y1) / 2))

    def fundament(self, l, b, mitte=(0, 0), tief=1.6, mat='bruchstein'): self.kiste(l, b, tief + .06, (mitte[0], mitte[1], -tief), mat=mat, fase=.03, ton=.4)

    def balken(self, a, b, s=.16, mat='holz'):
        a, b = np.array(a, float), np.array(b, float); d = b - a; L = np.linalg.norm(d); hz = math.hypot(d[0], d[1]); self.kiste(s, L, s, tuple((a + b) / 2), (math.degrees(math.atan2(d[2], hz)), 0, math.degrees(math.atan2(-d[0], d[1])) if hz > 1e-4 else 0), mat, s * .12, True, s * .05)

    def dach(self, x0, y0, x1, y1, z, hoehe, art='ziegel', ueber=.45, giebel='putz', first='x', dicke=.36):
        """Satteldach; der First läuft längs X oder Y."""
        mx, my = (x0 + x1) / 2, (y0 + y1) / 2; L, B = (x1 - x0, y1 - y0) if first == 'x' else (y1 - y0, x1 - x0); self.rein((mx, my, z), (0, 0, 0 if first == 'x' else 90)); hb = B / 2; w = math.degrees(math.atan2(hoehe, hb)); lang = math.hypot(hoehe, hb) + ueber
        if giebel:
            for s in (-1, 1): self.vieleck([(-hb, 0), (hb, 0), (0, hoehe)], dicke, giebel, (s * (L / 2 - dicke / 2), 0, 0), (0, 0, 90), .5)
        k = max(2, round(L / .9))
        for s in (-1, 1):
            self.rein((0, 0, hoehe + .02), (-w * s if s > 0 else w, 0, 0))
            # lokale Achse: y vom First nach außen
            for i in range(k + 1): self.kiste(.1, lang, .13, (-L / 2 - ueber * .6 + (L + ueber * 1.2) * i / k, s * lang / 2, -.02), mat='holz', fase=.012, krumm=.004)
            (self.ziegel if art == 'ziegel' else self.stroh if art == 'stroh' else self.schindeln)(L + ueber * 1.6, lang + .06, s); self.raus()
        if art == 'ziegel':
            n = int((L + ueber * 1.6) / .36)
            for i in range(n + 1): self.dreh([(.135, 0), (.12, .42)], 10, (-(L + ueber * 1.6) / 2 + i * .36, 0, hoehe + .1 + self.r.uniform(-.01, .01)), (0, 90, 0), 'terrakotta')
        elif art == 'stroh': self.stamm((-(L / 2 + ueber * .8), 0, hoehe + .2), (L / 2 + ueber * .8, 0, hoehe + .2), .2, .2, 'stroh', 12, .03)
        else: self.balken((-(L / 2 + ueber * .8), 0, hoehe + .16), (L / 2 + ueber * .8, 0, hoehe + .16), .16)
        self.raus()

    def ziegel(self, br, lang, s):
        """Mönch und Nonne: flache Ziegel mit gewölbten Deckziegeln, leicht verrutscht."""
        sp, re = .30, .40; nx, ny = max(2, round(br / sp)), max(2, round(lang / re)); sp, re = br / nx, lang / ny
        self.kiste(br, lang, .04, (0, s * lang / 2, .11), mat='holz', fase=.005)
        for j in range(ny):
            for i in range(nx):
                x, y, j0 = -br / 2 + (i + .5) * sp, s * (j + .5) * re, self.r.uniform(-.008, .008)
                self.kiste(sp * .96, re * 1.12, .022, (x, y, .155 + j0), (-s * 2.4, 0, self.r.uniform(-.8, .8)), 'terrakotta', .006)
            for i in range(nx + 1):
                x, y = -br / 2 + i * sp, s * (j + .5) * re; R0, R1 = .088, .072; g = self.r.uniform(-1.6, 1.6); dz = self.r.uniform(-.005, .007); ln = re * 1.13; V, N, U, F = [], [], [], []
                for t, r, hh in ((-.5, R1, .012), (.5, R0, .03)):
                    for k in range(7): a = math.pi * k / 6; V.append((r * math.cos(a), s * t * ln, r * math.sin(a) + hh)); N.append((math.cos(a), 0, math.sin(a))); U.append((a * .09, t * ln))
                F = [(k, k + 1, k + 8, k + 7) if s < 0 else (k + 1, k, k + 7, k + 8) for k in range(6)]; o = len(V)
                for k in range(7): a = math.pi * k / 6; V += [(R0 * math.cos(a), s * .5 * ln, R0 * math.sin(a) + .03), (.062 * math.cos(a), s * .5 * ln, .062 * math.sin(a) + .03)]; N += [(0, s, 0)] * 2; U += [(k * .03, 0), (k * .03, .02)]
                F += [(o + 2 * k, o + 2 * k + 2, o + 2 * k + 3, o + 2 * k + 1) if s < 0 else (o + 2 * k + 1, o + 2 * k + 3, o + 2 * k + 2, o + 2 * k) for k in range(6)]
                self.roh(V, N, U, F, 'terrakotta', None, (x, y, .155 + dz), (0, 0, g))

    def schindeln(self, br, lang, s):
        ny = max(2, round(lang / .42)); re = lang / ny
        for j in range(ny):
            x = -br / 2
            while x < br / 2 - .03: b = min(self.r.uniform(.14, .3), br / 2 - x); self.kiste(b - .01, re * 1.35, .03, (x + b / 2, s * (j + .5) * re, .11 + self.r.uniform(0, .012)), (-s * 3.2, 0, self.r.uniform(-1, 1)), 'holz', .006); x += b

    def stroh(self, br, lang, s):
        ny = max(3, round(lang / .55)); re = lang / ny; R = self.r
        for j in range(ny):
            n = int(br / .12); ph = [R.uniform(-.05, .05) for _ in range(n + 1)]; di = [R.uniform(.0, .05) for _ in range(n + 1)]; y0, y1 = j * re - (.16 if j else 0), (j + 1) * re + .10
            def p(u, v, y0=y0, y1=y1, ph=ph, di=di, n=n):
                i = u * n; a = int(min(i, n - 1)); f = i - a; q = ph[a] * (1 - f) + ph[a + 1] * f; d = di[a] * (1 - f) + di[a + 1] * f; yy = y0 + (y1 + q * 1.5 - y0) * min(1, v / .86); dick = .12 + .17 * min(1, v / .7) + d
                if v > .86: dick *= max(0, 1 - (v - .86) / .14) ** .7; yy += .03 * (1 - (v - .86) / .14)
                return ((u - .5) * br * (1 if s < 0 else -1), s * yy, .06 + dick)
            self.flaeche(p, n, 8, 'stroh', uvm=(br, re * 1.4))
            for i in range(int(br / .045)):
                x = R.uniform(-br / 2, br / 2); l = R.uniform(.07, .2); self.kiste(.014, l, .012, (x, s * (y1 + l * .2), .1 + R.uniform(0, .13)), (-s * R.uniform(5, 24), 0, R.uniform(-12, 12)), 'stroh', .002)
        for e in (-1, 1): self.kiste(.05, lang, .2, (e * (br / 2 - .03), s * lang / 2, .05), mat='stroh', fase=.02)

    def saeule(self, at, h, r=.3, mat='marmor'):
        x, y, z = at; self.kiste(r * 2.7, r * 2.7, r * .35, at, mat=mat, fase=.02); z += r * .35; s = h - r * 1.25
        self.dreh([(r * 1.22, 0), (r * 1.28, r * .1), (r * 1.2, r * .24), (r * 1.02, r * .27)], 24, (x, y, z), mat=mat, ton=.5); z += r * .25
        self.dreh([(r * (1 - .17 * t ** 1.6), s * t) for t in (0, .15, .35, .55, .75, .9, 1)], 40, (x, y, z), mat=mat, rillen=20 if r > .22 else 12, tief=.075, ton=.5); z += s
        self.dreh([(r * .84, 0), (r * .9, r * .05), (r * 1.26, r * .3), (r * 1.3, r * .36)], 24, (x, y, z), mat=mat, ton=.5); self.kiste(r * 2.75, r * 2.75, r * .3, (x, y, z + r * .35), mat=mat, fase=.02)

    def treppe(self, br, stufen, at, tritt=.34, hoch=.17, mat='quader', dreh=0):
        self.rein(at, (0, 0, dreh))
        for i in range(stufen): self.kiste(br, tritt * (stufen - i), hoch, (0, tritt * (stufen - i) / 2, i * hoch), mat=mat, fase=.02, krumm=.004)
        self.raus()

    # --- Kram, der bewohnt wirkt ---
    def fass(self, at, s=1):
        x, y, z = at; n = 14
        for i in range(n):
            w = 360 * i / n; a = math.radians(w)
            def p(u, v, a=a): r = (.29 + .07 * math.sin(math.pi * v)) * s; b = a + (u - .5) * 2 * math.pi / n * .97; return (x + r * math.cos(b), y + r * math.sin(b), z + v * .9 * s)
            self.flaeche(p, 1, 6, 'holz', uvm=(.13, .9))
        for v in (.12, .32, .68, .88): r = (.29 + .07 * math.sin(math.pi * v)) * s + .006; self.dreh([(r, 0), (r + .004, .02), (r, .05)], 20, (x, y, z + v * .9 * s - .025), mat='bronze')
        self.dreh([(.285 * s, 0), (.285 * s, .02)], 16, (x, y, z + .84 * s), mat='holz')

    def amphore(self, at, s=1, schief=0):
        p = [(.05, 0), (.07, .04), (.17, .25), (.2, .42), (.17, .58), (.07, .7), (.055, .82), (.085, .88), (.07, .89)]; self.dreh([(r * s, z * s) for r, z in p], 16, at, (schief, 0, self.r.uniform(0, 360)), 'terrakotta')
        if not schief:
            for e in (-1, 1): a = np.array(at); self.stamm(a + (e * .06 * s, 0, .8 * s), a + (e * .17 * s, 0, .72 * s), .016 * s, mat='terrakotta', n=6, krumm=0); self.stamm(a + (e * .17 * s, 0, .72 * s), a + (e * .17 * s, 0, .56 * s), .016 * s, mat='terrakotta', n=6, krumm=0)

    def truhe(self, at, s=.7, dreh=0):
        self.rein(at, (0, 0, dreh)); k = 4; h = s * .8
        for i in range(k):
            z = h * (i + .5) / k
            for a in (0, 90, 180, 270): R = self.r.uniform(-.004, .004); self.rein((0, 0, z), (0, 0, a)); self.kiste(s * .98, .03, h / k - .012, (0, s / 2 - .015 + R, 0), mat='holz', fase=.006, mitte=True); self.raus()
        for a in (-1, 1):
            for b in (-1, 1): self.kiste(.06, .06, h + .02, (a * s / 2, b * s / 2, 0), mat='holz', fase=.01)
        for i in range(k): self.kiste(s * 1.02, s / k - .01, .03, (0, s * ((i + .5) / k - .5), h), mat='holz', fase=.006)
        self.raus()

    def sack(self, at, s=.5, dreh=0): self.dreh([(.02, 0), (s * .46, .03), (s * .5, s * .25), (s * .46, s * .7), (s * .28, s * 1.0), (s * .09, s * 1.12), (s * .17, s * 1.3), (s * .1, s * 1.32)], 14, at, (self.r.uniform(-6, 6), self.r.uniform(-6, 6), dreh), 'stoff', beule=.07)

    def holzstoss(self, at, n=5, lang=1.0, dreh=0):
        self.rein(at, (0, 0, dreh)); r = .09
        for j in range(n):
            for i in range(n + 2 - j):
                x = (i - (n + 1 - j) / 2) * r * 2.05 + self.r.uniform(-.01, .01); z = r + j * r * 1.78; q = self.r.uniform(.07, .1); d = self.r.uniform(-.05, .05); self.stamm((x, -lang / 2 + d, z), (x, lang / 2 + d, z), q, q * .95, n=8, krumm=.006)
        self.raus()

    def leiter(self, unten, oben, b=.42):
        a, c = np.array(unten, float), np.array(oben, float); d = c - a; q = np.cross(d, (0, 0, 1)); q = q / (np.linalg.norm(q) + 1e-9) * b / 2
        for s in (-1, 1): self.stamm(a + q * s, c + q * s, .035, .03, n=7, krumm=.008)
        k = int(np.linalg.norm(d) / .32)
        for i in range(1, k): p = a + d * i / k; self.stamm(p - q * 1.12, p + q * 1.12, .02, mat='holz', n=6, krumm=0)

    def rad(self, at, r=.5, dreh=(0, 0, 0), speichen=8):
        self.rein(at, dreh); n = 20; self.dreh([(.09, -.1), (.1, 0), (.09, .1)], 12, mat='holz', dreh=(90, 0, 0))
        for i in range(n): w = 360 * (i + .5) / n; a = math.radians(w); self.kiste(2 * math.pi * r / n * 1.02, .07, .08, (math.cos(a) * r, 0, math.sin(a) * r), (0, 90 - w, 0), 'holz', .008, True)
        for i in range(speichen): a = 2 * math.pi * i / speichen; self.stamm((math.cos(a) * .08, 0, math.sin(a) * .08), (math.cos(a) * r, 0, math.sin(a) * r), .024, mat='holz', n=6, krumm=0)
        self.raus()

    def karren(self, at, dreh=0):
        self.rein(at, (0, 0, dreh))
        for i in range(6): self.kiste(.17, 1.7, .04, (-.45 + i * .18, 0, .62), mat='holz', fase=.006)
        for s in (-1, 1):
            self.kiste(.05, 1.7, .28, (s * .53, 0, .64), mat='holz', fase=.01); self.rad((s * .66, -.1, .5), .48, (0, 0, 90)); self.stamm((s * .42, .7, .6), (s * .3, 2.1, .35), .035, .03, 'holz', 7)
        self.raus()

    def tuch(self, a, b, c, d, haengt=.3, mat='stoff', n=14, ton=None, wind=0):
        """Stoffbahn zwischen vier Punkten, hängt in der Mitte durch."""
        a, b, c, d = (np.array(p, float) for p in (a, b, c, d)); w = [self.r.uniform(0, 6) for _ in range(3)]
        def p(u, v): q = (a * (1 - u) + b * u) * (1 - v) + (d * (1 - u) + c * u) * v; q = q.copy(); q[2] -= haengt * 4 * u * (1 - u) * (.4 + .6 * 4 * v * (1 - v)) - .025 * math.sin(u * 17 + w[0]) * v - .02 * math.sin(v * 11 + u * 5 + w[1]); return q
        self.flaeche(p, n, n, mat, ton, True, (np.linalg.norm(b - a), np.linalg.norm(d - a)))

    def fahne(self, at, h=3.2, b=.75, l=1.5):
        x, y, z = at; self.stamm((x, y, z), (x, y, z + h), .045, .035, 'holz', 8, .01); self.stamm((x - .1, y, z + h - .15), (x + b + .1, y, z + h - .15), .025, mat='holz', n=6, krumm=0); self.dreh([(.02, 0), (.07, .06), (.05, .14), (0, .26)], 10, (x, y, z + h), mat='gold')
        w = self.r.uniform(0, 6); self.flaeche(lambda u, v: (x + .05 + u * b, y + .05 * math.sin(v * 5 + w + u * 2) * v, z + h - .17 - v * l * (1 - .12 * abs(u - .5) * 2)), 8, 14, 'fahne', .5, True, (b, l))

    def zaun(self, a, b, h=1.0, art='latten'):
        a, b = np.array(a, float), np.array(b, float); d = b - a; L = np.linalg.norm(d); k = max(1, round(L / 1.5))
        for i in range(k + 1): p = a + d * i / k; self.stamm(p - (0, 0, .3), p + (0, 0, h * self.r.uniform(.95, 1.08)), .06, .05, n=7, krumm=.01)
        for z in (.38, .78): self.stamm(a + (0, 0, h * z), b + (0, 0, h * z + self.r.uniform(-.04, .04)), .04, .035, n=6, krumm=.02)
        if art == 'weide':
            for i in range(int(L / .14)): p = a + d * (i + .5) * .14 / L; self.stamm(p + (0, 0, -.1), p + (0, 0, h * self.r.uniform(.75, .95)), .018, n=5, krumm=.02)

    def busch(self, at, s=.5, dichte=150, bluete=None):
        R = self.r
        for i in range(int(dichte * s)):
            a, e, q = R.uniform(0, 6.283), math.asin(R.uniform(-.1, 1)), s * R.uniform(.6, 1); p = (at[0] + math.cos(a) * math.cos(e) * q, at[1] + math.sin(a) * math.cos(e) * q, at[2] + math.sin(e) * q * .9 + s * .12)
            self.blatt(p, R.uniform(.09, .16), (R.uniform(-60, 60), R.uniform(-60, 60), R.uniform(0, 360)), bluete if bluete and R.random() < .2 else 'laub')

    def blatt(self, at, l, dreh, mat='laub'): b = l * .32; self.roh([(0, 0, 0), (b, l * .45, .02), (0, l, 0), (-b, l * .45, .02)], [(0, 0, 1)] * 4, [(0, 0), (.1, .1), (0, .2), (-.1, .1)], [(0, 1, 2, 3)], mat, None, at, dreh)

    # --- Ausgabe ---
    def mesh(self, name):
        import bpy
        v = np.concatenate(self.v); n = np.concatenate(self.n); uv = np.concatenate(self.uv); c = np.concatenate(self.c); me = bpy.data.meshes.new(name); nutz = sorted(set(self.m)); neu = {k: i for i, k in enumerate(nutz)}; F = []
        for q in self.f:  # Umlauf an den Normalen ausrichten
            a, b, d = v[q[0]], v[q[1]], v[q[2]]; g = np.cross(b - a, d - a); F.append(q if g @ (n[q[0]] + n[q[1]] + n[q[2]]) >= 0 else tuple(reversed(q)))
        me.from_pydata(v.tolist(), [], F)
        for k in nutz: me.materials.append(bpy.data.materials.get(STOFFE[k]) or bpy.data.materials.new(STOFFE[k]))
        me.polygons.foreach_set('material_index', [neu[k] for k in self.m]); ix = np.empty(len(me.loops), int); me.loops.foreach_get('vertex_index', ix); me.uv_layers.new(name='UVMap').data.foreach_set('uv', uv[ix].ravel())
        at = me.color_attributes.new('Col', 'BYTE_COLOR', 'CORNER'); k = np.ones((len(ix), 4)); k[:, 0] = c[ix]; k[:, 1] = 0; k[:, 2] = 0; at.data.foreach_set('color', k.ravel()); me.polygons.foreach_set('use_smooth', [True] * len(me.polygons)); me.normals_split_custom_set(n[ix].tolist()); me.update(); ob = bpy.data.objects.new(name, me); bpy.context.scene.collection.objects.link(ob); return ob
