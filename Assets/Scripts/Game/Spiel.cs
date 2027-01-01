using UnityEngine;
using UnityEngine.Rendering;
using UnityEngine.Rendering.Universal;
using UnityEngine.SceneManagement;

namespace Goetterhand
{
    /// <summary>Startet alles. Die Szene darf leer sein: Das Spiel baut sich selbst auf.</summary>
    public sealed class Spiel : MonoBehaviour
    {
        public Simulation sim; public Camera kam; public KameraFahrt kamera; public Landschaft boden; public HimmelSicht himmel; public FigurenSicht figuren; public BautenSicht bauten; public Effekte effekte; public Ton ton; public Hand hand; public Anzeige anzeige;
        public float tempo = 1; public bool laeuft; public bool menue => !laeuft || fertig; bool fertig; float akku;
        public Vector3 Boden(float x, float z) => new Vector3(x, Mathf.Max(0, sim.welt.H(Mathf.Clamp(x, -599, 599), Mathf.Clamp(z, -599, 599))), z);

        [RuntimeInitializeOnLoadMethod(RuntimeInitializeLoadType.AfterSceneLoad)]
        static void Beginne() { SceneManager.sceneLoaded += (s, m) => { if (m == LoadSceneMode.Single) Lege(); }; Lege(); }
        static void Lege() { if (FindAnyObjectByType<Spiel>() == null) new GameObject("Götterhand").AddComponent<Spiel>(); }

        void Awake()
        {
            Application.targetFrameRate = -1; QualitySettings.vSyncCount = 1; Random.InitState(7); sim = new Simulation(new Welt());
            foreach (var l in FindObjectsByType<Light>(FindObjectsSortMode.None)) Destroy(l.gameObject); kam = Camera.main; if (kam == null) { var g = new GameObject("Kamera") { tag = "MainCamera" }; kam = g.AddComponent<Camera>(); } if (FindAnyObjectByType<AudioListener>() == null) kam.gameObject.AddComponent<AudioListener>();
            kam.farClipPlane = 3200; kam.fieldOfView = 48; kam.clearFlags = CameraClearFlags.Skybox; kam.allowHDR = true; var d = kam.GetUniversalAdditionalCameraData(); d.renderPostProcessing = true; d.renderShadows = true; d.antialiasing = AntialiasingMode.None;
            T Neu<T>(string n) where T : Component { var g = new GameObject(n); g.transform.SetParent(transform, false); return g.AddComponent<T>(); }
            kamera = kam.gameObject.GetComponent<KameraFahrt>(); if (kamera == null) kamera = kam.gameObject.AddComponent<KameraFahrt>(); boden = Neu<Landschaft>("Landschaft"); himmel = Neu<HimmelSicht>("Himmel"); effekte = Neu<Effekte>("Effekte"); ton = Neu<Ton>("Ton"); figuren = Neu<FigurenSicht>("Figuren"); bauten = Neu<BautenSicht>("Bauten"); hand = Neu<Hand>("Hand"); anzeige = new GameObject("Anzeige", typeof(RectTransform)).AddComponent<Anzeige>();
            kamera.Baue(this, kam); himmel.Baue(sim, kam); ton.Baue(this); boden.Baue(sim, kam); effekte.Baue(this); figuren.Baue(this); bauten.Baue(this); hand.Baue(this); anzeige.Baue(this); Grafik();
        }
        public void Los() { laeuft = true; kamera.dreh = 30; kamera.dist = 46; ton.Oberflaeche("glocke", .6f); }
        public void Neustart() { Destroy(anzeige.gameObject); SceneManager.LoadScene(SceneManager.GetActiveScene().buildIndex < 0 ? 0 : SceneManager.GetActiveScene().buildIndex); }
        public void Grafik()
        {
            if (!(GraphicsSettings.currentRenderPipeline is UniversalRenderPipelineAsset u)) return; int g = Landschaft.Guete; u.shadowDistance = g == 0 ? 90 : g == 1 ? 160 : 240; u.renderScale = g == 0 ? .8f : 1; u.msaaSampleCount = g == 0 ? 1 : g == 1 ? 2 : 4;
        }
        void Update()
        {
            float dt = Mathf.Min(.1f, Time.deltaTime); if (laeuft && !fertig)
            {
                anzeige.Tasten(); akku = Mathf.Min(akku + dt * tempo, .4f); int n = 0; while (akku >= .05f && n++ < 8) { akku -= .05f; sim.Schritt(.05f); } Ereignisse(); hand.Steuere(dt); if (sim.gewonnen || sim.verloren) { fertig = true; Cursor.visible = true; anzeige.ZeigeEnde(sim.gewonnen); }
            }
            bauten.Zeige(dt); figuren.Zeige(dt); anzeige.Aktualisiere(Time.unscaledDeltaTime);
        }
        void Ereignisse()
        {
            while (sim.ereignisse.Count > 0)
            {
                var e = sim.ereignisse.Dequeue(); var a = Boden(e.a.x, e.a.z); var b = Boden(e.b.x, e.b.z);
                switch (e.was)
                {
                    case Was.Meldung: case Was.Geburt: anzeige.Melde(e.text, false); break;
                    case Was.Alarm: anzeige.Melde(e.text, true); ton.Oberflaeche("alarm", .55f); break;
                    case Was.Auftrag: case Was.Erobert: anzeige.Melde(e.text, false); ton.Oberflaeche("fertig", .7f); if (e.was == Was.Erobert && e.a.Laenge > 1) { effekte.Saeule(a, new Color(.5f, .75f, 1, .6f), 8, 3); effekte.Glut(a + Vector3.up, 80, new Color(1, .85f, .45f, 1), 5, 7, .5f, 2); } break;
                    case Was.Fertig: anzeige.Melde(e.text, false); ton.Oberflaeche("fertig", .45f); break;
                    case Was.Ertrag: anzeige.Schwebe(a + Vector3.up * 2, e.text, new Color(1, .85f, .45f)); break;
                    case Was.Treffer: ton.Spiele("klirr", b, .4f); effekte.Glut(b + Vector3.up * 1.2f, 4, new Color(1, .75f, .4f, 1), .2f, 2, .14f, .35f); break;
                    case Was.Pfeil: ton.Spiele("pfeil", a, .4f); effekte.Schiesse(0, new Vector3(a.x, e.h, a.z), b + Vector3.up * 1.2f); break;
                    case Was.Feuerkugel: ton.Spiele("pfeil", a, .5f); effekte.Schiesse(2, new Vector3(a.x, e.h, a.z), b + Vector3.up * 1.2f); break;
                    case Was.Fels: if (e.text == "einschlag") effekte.Explosion(a, e.id == "meteor" ? 24 : 10); else effekte.Schiesse(1, new Vector3(a.x, e.h, a.z), b); break;
                    case Was.Tod: anzeige.Melde(e.text, true); ton.Spiele("schrei", a, .5f); effekte.Glut(a + Vector3.up, 10, new Color(.75f, .85f, 1, .8f), .3f, 3, .35f, 1.6f); break;
                    case Was.Baumfall: ton.Spiele("fall", a, .6f); effekte.Staub(a, 10, 1.3f); boden.WaldGeaendert(); break;
                    case Was.Zerstoert: anzeige.Melde(e.text, true); break; case Was.Wunder: effekte.Wunder(e.id, a); break; case Was.Blitz: effekte.Blitz(a); break;
                }
            }
        }
    }
}
