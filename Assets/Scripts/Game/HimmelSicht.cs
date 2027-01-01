using UnityEngine;
using UnityEngine.Rendering;
using UnityEngine.Rendering.Universal;

namespace Goetterhand
{
    /// <summary>Sonne, Mond, Himmelsfarben, Dunst, Niederschlag und Bildstimmung.</summary>
    public sealed class HimmelSicht : MonoBehaviour
    {
        Simulation sim; Camera kam; Light sonne; ParticleSystem regen, schnee; ColorAdjustments ton; float blitz; public float wind;
        static Color C(string h) { ColorUtility.TryParseHtmlString(h, out var c); return c.linear; }
        static readonly (float t, Color oben, Color unten, Color sonne, float staerke)[] verlauf =
        {
            (0, C("#070C1C"), C("#101A30"), C("#8FA8D8"), .34f), (.20f, C("#0C1530"), C("#25304E"), C("#8FA8D8"), .30f), (.255f, C("#35528C"), C("#F0A070"), C("#FF9A56"), .9f), (.32f, C("#3E79C0"), C("#E8D2B4"), C("#FFD3A0"), 2.0f),
            (.5f, C("#1F62BE"), C("#92C4EA"), C("#FFF3DE"), 2.7f), (.66f, C("#3A78C0"), C("#C9D3D2"), C("#FFE0B0"), 2.3f), (.745f, C("#3B4F8C"), C("#FF8A50"), C("#FF8540"), 1.1f), (.81f, C("#141F42"), C("#3A3A5C"), C("#8FA8D8"), .28f), (1, C("#070C1C"), C("#101A30"), C("#8FA8D8"), .34f)
        };

        public void Baue(Simulation s, Camera k)
        {
            sim = s; kam = k; var g = new GameObject("Sonne"); g.transform.SetParent(transform, false); sonne = g.AddComponent<Light>(); sonne.type = LightType.Directional; sonne.shadows = LightShadows.Soft; sonne.shadowStrength = 1; RenderSettings.sun = sonne;
            RenderSettings.skybox = new Material(Modelle.Shader_("Himmel")); RenderSettings.fog = false; RenderSettings.defaultReflectionMode = DefaultReflectionMode.Custom;
            var v = new GameObject("Bildstimmung").AddComponent<Volume>(); v.transform.SetParent(transform, false); v.isGlobal = true; v.priority = 10; var p = ScriptableObject.CreateInstance<VolumeProfile>(); v.profile = p;
            var b = p.Add<Bloom>(true); b.threshold.Override(1.05f); b.intensity.Override(.55f); b.scatter.Override(.68f); var t = p.Add<Tonemapping>(true); t.mode.Override(TonemappingMode.ACES);
            ton = p.Add<ColorAdjustments>(true); ton.postExposure.Override(.05f); ton.contrast.Override(8); ton.saturation.Override(14); var vi = p.Add<Vignette>(true); vi.intensity.Override(.2f); vi.smoothness.Override(.5f);
            regen = Niederschlag("Regen", false); schnee = Niederschlag("Schnee", true); Update();
        }
        ParticleSystem Niederschlag(string name, bool flocken)
        {
            var g = new GameObject(name); g.transform.SetParent(transform, false); var ps = g.AddComponent<ParticleSystem>(); ps.Stop(); var m = ps.main; m.simulationSpace = ParticleSystemSimulationSpace.World; m.maxParticles = 9000; m.startLifetime = flocken ? 6 : 1.1f; m.startSpeed = 0; m.startSize = flocken ? new ParticleSystem.MinMaxCurve(.07f, .17f) : new ParticleSystem.MinMaxCurve(.035f, .06f);
            m.startColor = flocken ? new Color(1, 1, 1, .9f) : new Color(.75f, .82f, .95f, .5f); m.scalingMode = ParticleSystemScalingMode.Local; var sh = ps.shape; sh.shapeType = ParticleSystemShapeType.Box; sh.scale = new Vector3(70, 1, 70); var v = ps.velocityOverLifetime; v.enabled = true; v.space = ParticleSystemSimulationSpace.World; v.x = 1; v.y = flocken ? -4.5f : -34; v.z = .5f;
            if (flocken) { var n = ps.noise; n.enabled = true; n.strength = .8f; n.frequency = .3f; } var em = ps.emission; em.rateOverTime = 0; var r = g.GetComponent<ParticleSystemRenderer>(); r.sharedMaterial = Modelle.Funke(name, flocken ? 0 : 2, 1, false); r.shadowCastingMode = ShadowCastingMode.Off;
            if (!flocken) { r.renderMode = ParticleSystemRenderMode.Stretch; r.velocityScale = .035f; r.lengthScale = 1; } ps.Play(); return ps;
        }
        public void Blitze() { blitz = 1; }

        void Update()
        {
            if (sim == null) return; float t = sim.tag; int i = 0; while (i < verlauf.Length - 2 && verlauf[i + 1].t < t) i++; var a = verlauf[i]; var b = verlauf[i + 1]; float f = Mathf.Clamp01((t - a.t) / (b.t - a.t));
            Color oben = Color.Lerp(a.oben, b.oben, f), unten = Color.Lerp(a.unten, b.unten, f), licht = Color.Lerp(a.sonne, b.sonne, f); float st = Mathf.Lerp(a.staerke, b.staerke, f), nacht = sim.Nacht, wo = sim.wolken, tag = 1 - nacht;
            // schlechtes Wetter graut den Himmel ein
            float grau = Mathf.Clamp01(wo * .75f + sim.nebel * .4f); Color g = new Color(.42f, .47f, .53f) * (.10f + .9f * tag); oben = Color.Lerp(oben, g * .8f, grau * .85f); unten = Color.Lerp(unten, g * 1.15f, grau * .85f); st *= 1 - .72f * Mathf.Clamp01(wo * 1.1f - .1f);
            float w = (t - .25f) * 6.28318f; var ds = new Vector3(Mathf.Cos(w), Mathf.Sin(w), .38f).normalized; var dm = new Vector3(-Mathf.Cos(w), Mathf.Max(.25f, -Mathf.Sin(w)), .45f).normalized; bool istMond = nacht > .72f; var d = istMond ? dm : ds; if (d.y < .07f) { d.y = .07f; d.Normalize(); }
            float wechsel = Mathf.Clamp01(Mathf.Abs(nacht - .72f) * 9); sonne.transform.rotation = Quaternion.LookRotation(-d); sonne.color = licht.gamma; sonne.intensity = st * Mathf.Lerp(.25f, 1, wechsel) + blitz * 3; sonne.shadowStrength = 1 - .35f * wo; blitz = Mathf.Max(0, blitz - Time.deltaTime * 4.5f);
            bool winter = sim.Zeit4 == Jahreszeit.Winter; wind = Mathf.MoveTowards(wind, sim.wetter == Wetter.Gewitter ? 1 : sim.wetter == Wetter.Regen ? .55f : sim.wetter == Wetter.Schnee ? .35f : .18f, Time.deltaTime * .08f);
            float j = sim.jahr * 4, herbst = Mathf.Clamp01((j - 1.85f) * 2.2f) * Mathf.Clamp01((3.9f - j) * 3), fruehling = Mathf.Clamp01(j * 5) * Mathf.Clamp01((1 - j) * 3), kahl = Mathf.Clamp01((j - 2.85f) * 4) * Mathf.Clamp01((4 - j) * 8);
            if (j < .15f) kahl = 0;
            Shader.SetGlobalVector("_GHWetter", new Vector4(sim.schnee, sim.naesse, Mathf.Max(sim.regen, 0), wind)); Shader.SetGlobalVector("_GHJahr", new Vector4(herbst, fruehling, kahl, nacht)); Shader.SetGlobalFloat("_GHWolken", Mathf.Clamp01(wo)); Shader.SetGlobalFloat("_GHBlitz", blitz);
            Shader.SetGlobalVector("_GHSonneDir", new Vector4(d.x, d.y, d.z, d.y)); Shader.SetGlobalVector("_GHMondDir", dm); var sf = licht * (st * .55f); Shader.SetGlobalVector("_GHSonneFarbe", istMond ? sf * .5f : sf); Shader.SetGlobalVector("_GHHimmelOben", oben); Shader.SetGlobalVector("_GHHimmelUnten", unten);
            var dunst = Color.Lerp(unten, oben, .25f); Shader.SetGlobalVector("_GHNebel", new Vector4(dunst.r, dunst.g, dunst.b, Mathf.Lerp(.00062f, .0065f, sim.nebel) + .0011f * Mathf.Max(sim.regen, sim.schneefall)));
            var uo = oben * .75f + unten * .35f + new Color(.045f, .055f, .085f) + new Color(.5f, .55f, .7f) * (blitz * .6f); var uu = unten * .28f + (winter ? new Color(.12f, .13f, .15f) : new Color(.07f, .065f, .04f)) * (.15f + .85f * tag); Shader.SetGlobalVector("_GHUmOben", uo); Shader.SetGlobalVector("_GHUmUnten", uu);
            RenderSettings.ambientMode = AmbientMode.Flat; RenderSettings.ambientLight = ((uo + uu) * .5f).gamma; ton.postExposure.value = Mathf.Lerp(.05f, .7f, nacht);
            var c = kam.transform.position; var vor = kam.transform.forward; vor.y = 0; float hoch = 15; regen.transform.position = schnee.transform.position = c + vor.normalized * 22 + Vector3.up * hoch; var er = regen.emission; er.rateOverTime = sim.regen * (Landschaft.Guete == 0 ? 1500 : 4200); var es = schnee.emission; es.rateOverTime = sim.schneefall * (Landschaft.Guete == 0 ? 500 : 1300);
            var vr = regen.velocityOverLifetime; vr.x = wind * 7; var vs = schnee.velocityOverLifetime; vs.x = wind * 3;
        }
    }
}
