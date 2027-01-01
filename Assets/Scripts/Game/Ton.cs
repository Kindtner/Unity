using System;
using System.Collections.Generic;
using UnityEngine;

namespace Goetterhand
{
    /// <summary>Alle Klänge werden beim Start berechnet, es gibt keine Tondateien.</summary>
    public sealed class Ton : MonoBehaviour
    {
        const int HZ = 32000; readonly Dictionary<string, AudioClip> clips = new Dictionary<string, AudioClip>(); readonly List<AudioSource> quellen = new List<AudioSource>(); AudioSource wind, regen, nacht; readonly Dictionary<string, float> zuletzt = new Dictionary<string, float>(); Spiel sp; int n; public float laut = .7f;
        static readonly System.Random z = new System.Random(5); static float R() => (float)z.NextDouble() * 2 - 1;
        AudioClip Mach(string name, float dauer, Func<float, float> f, bool schleife = false)
        {
            int N = (int)(dauer * HZ); var d = new float[N]; for (int i = 0; i < N; i++) d[i] = Mathf.Clamp(f(i / (float)HZ), -1, 1); if (schleife) { int u = HZ / 2; for (int i = 0; i < u; i++) { float k = i / (float)u; d[i] = d[i] * k + d[N - u + i] * (1 - k); } Array.Resize(ref d, N - u); }
            var c = AudioClip.Create(name, d.Length, 1, HZ, false); c.SetData(d, 0); return clips[name] = c;
        }
        public void Baue(Spiel s)
        {
            sp = s; float S(float f, float t) => Mathf.Sin(6.28318f * f * t); float E(float t, float k) => Mathf.Exp(-t * k); float tief = 0, tief2 = 0; float Tp(float v, float k) { tief += (v - tief) * k; return tief; } float Tp2(float v, float k) { tief2 += (v - tief2) * k; return tief2; }
            Mach("hack", .16f, t => R() * E(t, 60) * .5f + S(210, t) * E(t, 35) * .5f); Mach("hammer", .2f, t => S(900, t) * E(t, 40) * .25f + R() * E(t, 90) * .5f + S(180, t) * E(t, 30) * .4f); Mach("klirr", .3f, t => (S(2100, t) + S(3170, t) * .6f + S(4380, t) * .4f) * E(t, 16) * .18f + R() * E(t, 80) * .3f);
            Mach("pfeil", .22f, t => Tp(R(), .35f) * Mathf.Sin(t / .22f * 3.14f) * .6f); Mach("dumpf", .5f, t => S(62 - t * 40, t) * E(t, 8) * .8f + Tp(R(), .08f) * E(t, 9)); Mach("knall", 1.8f, t => Tp(R(), .05f) * E(t, 2.4f) * 2.4f + S(48, t) * E(t, 4) * .7f); Mach("donner", 3.4f, t => Tp(R(), .03f) * E(t, 1.1f) * (2.6f + S(7, t)) + R() * E(t, 22) * .5f);
            Mach("beben", 5, t => Tp(R(), .012f) * 5 * Mathf.Min(1, t * 2) * Mathf.Min(1, (5 - t))); Mach("fall", 1.1f, t => Tp(R(), .2f) * E(Mathf.Abs(t - .75f), 9) * .8f + S(70, t) * E(Mathf.Abs(t - .8f), 12) * .6f);
            Mach("glocke", 2.6f, t => (S(523, t) + S(659, t) * .7f + S(784, t) * .6f + S(1046, t) * .35f) * E(t, 1.7f) * .2f * Mathf.Min(1, t * 60)); Mach("horn", 1.8f, t => (S(98, t) + S(147, t) * .7f + S(196, t) * .5f + S(294, t) * .25f) * Mathf.Min(1, t * 6) * Mathf.Min(1, (1.8f - t) * 2) * .28f);
            Mach("alarm", 1.5f, t => (S(196, t) + S(392, t) * .5f + S(588, t) * .3f) * Mathf.Min(1, t * 9) * (t < .6f ? 1 : t < .7f ? .1f : 1) * Mathf.Min(1, (1.5f - t) * 4) * .28f); Mach("fertig", .9f, t => (t < .16f ? S(523, t) : t < .32f ? S(659, t) : S(784, t)) * .25f * Mathf.Min(1, (.9f - t) * 2)); Mach("klick", .06f, t => S(700, t) * E(t, 80) * .3f); Mach("nein", .2f, t => S(150, t) * E(t, 12) * .4f);
            Mach("greif", .3f, t => S(300 + t * 500, t) * Mathf.Sin(t / .3f * 3.14f) * .22f); Mach("wolf", 1.4f, t => S(330 + 130 * Mathf.Sin(Mathf.Min(t, 1) * 2.4f), t) * Mathf.Min(1, t * 5) * Mathf.Min(1, (1.4f - t) * 2) * .25f); Mach("schrei", .35f, t => S(260 - t * 220, t) * E(t, 7) * .3f + Tp(R(), .3f) * E(t, 12) * .2f);
            wind = Schleife(Mach("wind", 8, t => Tp(R(), .03f) * (1.5f + .8f * S(.25f, t)), true)); regen = Schleife(Mach("regen", 5, t => (R() - Tp2(R(), .2f)) * .16f, true)); nacht = Schleife(Mach("grillen", 6, t => S(4200, t) * (S(28, t) > .2f ? 1 : 0) * (S(.9f, t) > .1f ? 1 : 0) * .07f, true));
            for (int i = 0; i < 18; i++) { var q = new GameObject("Ton " + i).AddComponent<AudioSource>(); q.transform.SetParent(transform, false); q.playOnAwake = false; q.rolloffMode = AudioRolloffMode.Linear; q.minDistance = 20; q.maxDistance = 330; q.dopplerLevel = 0; quellen.Add(q); }
        }
        AudioSource Schleife(AudioClip c) { var q = gameObject.AddComponent<AudioSource>(); q.clip = c; q.loop = true; q.volume = 0; q.spatialBlend = 0; q.Play(); return q; }
        public void Spiele(string name, Vector3 p, float l = 1) => Los(name, p, l, 1);
        public void Oberflaeche(string name, float l = .6f) => Los(name, Vector3.zero, l, 0);
        void Los(string name, Vector3 p, float l, float raum)
        {
            if (sp == null || !clips.TryGetValue(name, out var c)) return; float jetzt = Time.unscaledTime; if (zuletzt.TryGetValue(name, out float v) && jetzt - v < .07f) return; zuletzt[name] = jetzt; if (raum > 0 && (p - sp.kam.transform.position).sqrMagnitude > 330 * 330) return;
            var q = quellen[n++ % quellen.Count]; q.transform.position = p; q.spatialBlend = raum; q.pitch = raum > 0 ? UnityEngine.Random.Range(.9f, 1.12f) : 1; q.clip = c; q.volume = l * laut; q.Play();
        }
        void Update()
        {
            if (sp == null || sp.sim == null || wind == null) return; float h = Mathf.Clamp01(sp.kamera.dist / 260); wind.volume = laut * (.06f + .35f * sp.himmel.wind + .16f * h); regen.volume = laut * .9f * sp.sim.regen * (1 - .5f * h); nacht.volume = laut * .5f * sp.sim.Nacht * (1 - h) * (1 - sp.sim.schnee);
        }
    }
}
