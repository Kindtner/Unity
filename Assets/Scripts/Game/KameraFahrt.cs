using UnityEngine;

namespace Goetterhand
{
    /// <summary>Freie Kamera: WASD oder Bildrand, Mausrad, mittlere Maustaste oder Q/E zum Drehen.</summary>
    public sealed class KameraFahrt : MonoBehaviour
    {
        public Vector3 ziel; public float dreh = 30, neig = 48, dist = 62; Spiel sp; Vector3 zi; float di = 90, dr = 30, ne = 48, ruettel; public Camera kam;
        public void Baue(Spiel s, Camera k) { sp = s; kam = k; ziel = zi = s.Boden(s.sim.welt.start.x, s.sim.welt.start.z); }
        public void Ruettle(float st, Vector3 p) { float d = Vector3.Distance(p, transform.position); ruettel = Mathf.Max(ruettel, Mathf.Clamp(st, 0, 2.5f) * Mathf.Clamp01(1.3f - d / 320)); }
        public void Springe(V2 p, float abstand = -1) { ziel = sp.Boden(p.x, p.z); if (abstand > 0) dist = abstand; }
        void LateUpdate()
        {
            if (sp == null || sp.sim == null) return; float dt = Mathf.Min(.05f, Time.unscaledDeltaTime);
            if (!sp.menue)
            {
                var v = Vector3.zero; if (Input.GetKey(KeyCode.W) || Input.GetKey(KeyCode.UpArrow)) v.z++; if (Input.GetKey(KeyCode.S) || Input.GetKey(KeyCode.DownArrow)) v.z--; if (Input.GetKey(KeyCode.A) || Input.GetKey(KeyCode.LeftArrow)) v.x--; if (Input.GetKey(KeyCode.D) || Input.GetKey(KeyCode.RightArrow)) v.x++;
                var m = Input.mousePosition; if (Application.isFocused && !Application.isEditor && !Input.GetMouseButton(2)) { if (m.x <= 2) v.x--; if (m.x >= Screen.width - 3) v.x++; if (m.y <= 2) v.z--; if (m.y >= Screen.height - 3) v.z++; }
                if (Input.GetKey(KeyCode.Q)) dreh += 80 * dt; if (Input.GetKey(KeyCode.E)) dreh -= 80 * dt; if (Input.GetMouseButton(2)) { dreh += Input.GetAxisRaw("Mouse X") * 3.2f; neig -= Input.GetAxisRaw("Mouse Y") * 2.2f; }
                neig = Mathf.Clamp(neig, 12, 85); float r = Input.mouseScrollDelta.y; if (Mathf.Abs(r) > .01f && !sp.anzeige.MausDrauf) dist = Mathf.Clamp(dist * Mathf.Pow(.88f, r), 9, 420);
                if (v != Vector3.zero) ziel += Quaternion.Euler(0, dr, 0) * v.normalized * ((Input.GetKey(KeyCode.LeftShift) ? 2 : 1) * (10 + dist * .95f) * dt); if (Input.GetKeyDown(KeyCode.Space)) Springe(sp.sim.welt.start);
            }
            else if (!sp.laeuft) dreh += dt * 3;
            ziel.x = Mathf.Clamp(ziel.x, -560, 560); ziel.z = Mathf.Clamp(ziel.z, -560, 560); ziel.y = Mathf.Max(0, sp.sim.welt.H(ziel.x, ziel.z)); float k = 1 - Mathf.Exp(-9 * dt); zi = Vector3.Lerp(zi, ziel, k); di = Mathf.Lerp(di, dist, k); dr = Mathf.LerpAngle(dr, dreh, k); ne = Mathf.Lerp(ne, neig, k);
            var q = Quaternion.Euler(ne, dr, 0); var p = zi + Vector3.up * 1.5f - q * Vector3.forward * di; float boden = Mathf.Max(0, Mathf.Abs(p.x) < 598 && Mathf.Abs(p.z) < 598 ? sp.sim.welt.H(p.x, p.z) : 0) + 2; if (p.y < boden) p.y = boden;
            ruettel = Mathf.Max(0, ruettel - dt * 1.9f); transform.SetPositionAndRotation(p + Random.insideUnitSphere * (ruettel * .5f), Quaternion.LookRotation(zi + Vector3.up * 1.5f - p) * Quaternion.Euler(0, 0, Random.Range(-.4f, .4f) * ruettel)); kam.nearClipPlane = di > 120 ? 1 : .3f;
        }
    }
}
