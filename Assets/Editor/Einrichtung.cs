using System.IO;
using System.Linq;
using UnityEditor;
using UnityEditor.Build.Reporting;
using UnityEditor.SceneManagement;
using UnityEngine;
using UnityEngine.Rendering;
using UnityEngine.Rendering.Universal;
using UnityEngine.SceneManagement;

namespace Goetterhand
{
    /// <summary>Richtet das Projekt beim ersten Öffnen ein: Render-Pipeline, Materialien, Szene, Einstellungen.</summary>
    [InitializeOnLoad]
    public static class Einrichtung
    {
        const string O = "Assets/Einstellungen", PIPE = O + "/Goetterhand_URP.asset", REND = O + "/Goetterhand_Renderer.asset", SZENE = "Assets/Scenes/Insel.unity", MATS = "Assets/Resources/Mats";
        static Einrichtung() { EditorApplication.delayCall += Pruefe; }
        static void Pruefe()
        {
            if (EditorApplication.isPlayingOrWillChangePlaymode || Application.isBatchMode) return; if (EditorApplication.isCompiling || EditorApplication.isUpdating) { EditorApplication.delayCall += Pruefe; return; }
            if (Fertig()) return; Alles(); if (!Eingabe()) return; if (string.IsNullOrEmpty(SceneManager.GetActiveScene().path) && File.Exists(SZENE)) EditorSceneManager.OpenScene(SZENE); Debug.Log("Götterhand ist eingerichtet. Drücke auf Play.");
        }
        static bool Fertig() => File.Exists(PIPE) && File.Exists(SZENE) && File.Exists(MATS + "/Objekt.mat") && File.Exists(MATS + "/Funke.mat") && GraphicsSettings.defaultRenderPipeline != null && PlayerSettings.colorSpace == ColorSpace.Linear && EingabeWert() != 1;

        [MenuItem("Götterhand/Projekt neu einrichten")]
        public static void Alles()
        {
            foreach (var d in new[] { O, "Assets/Scenes", MATS }) Directory.CreateDirectory(d); AssetDatabase.Refresh(); PlayerSettings.colorSpace = ColorSpace.Linear; PlayerSettings.productName = "Götterhand"; PlayerSettings.companyName = "Götterhand"; PlayerSettings.defaultScreenWidth = 1920; PlayerSettings.defaultScreenHeight = 1080; PlayerSettings.fullScreenMode = FullScreenMode.FullScreenWindow; PlayerSettings.runInBackground = true;
            if (Application.isBatchMode) { var f = EingabeFeld(); if (f != null && f.intValue == 1) { f.intValue = 0; f.serializedObject.ApplyModifiedProperties(); } }
            Pipeline(); Material_("Objekt", true); Material_("Funke", false); if (!File.Exists(SZENE)) { bool leer = string.IsNullOrEmpty(SceneManager.GetActiveScene().path); var s = EditorSceneManager.NewScene(NewSceneSetup.EmptyScene, leer ? NewSceneMode.Single : NewSceneMode.Additive); EditorSceneManager.SaveScene(s, SZENE); if (!leer) EditorSceneManager.CloseScene(s, true); }
            EditorBuildSettings.scenes = new[] { new EditorBuildSettingsScene(SZENE, true) }; AssetDatabase.SaveAssets();
        }
        static void Pipeline()
        {
            var r = AssetDatabase.LoadAssetAtPath<UniversalRendererData>(REND);
            if (r == null)
            {
                r = ScriptableObject.CreateInstance<UniversalRendererData>(); r.postProcessData = AssetDatabase.LoadAssetAtPath<PostProcessData>("Packages/com.unity.render-pipelines.universal/Runtime/Data/PostProcessData.asset"); AssetDatabase.CreateAsset(r, REND); ResourceReloader.ReloadAllNullIn(r, "Packages/com.unity.render-pipelines.universal");
                // Umgebungsverdeckung: weiche Schatten in Ecken und unter Bäumen
                var ao = ScriptableObject.CreateInstance<ScreenSpaceAmbientOcclusion>(); ao.name = "Umgebungsverdeckung"; AssetDatabase.AddObjectToAsset(ao, r); r.rendererFeatures.Add(ao); AssetDatabase.TryGetGUIDAndLocalFileIdentifier(ao, out string _, out long id);
                var so = new SerializedObject(r); so.Update(); var k = so.FindProperty("m_RendererFeatureMap"); if (k != null) { k.arraySize = 1; k.GetArrayElementAtIndex(0).longValue = id; so.ApplyModifiedPropertiesWithoutUndo(); }
                var sa = new SerializedObject(ao); foreach (var (n, v) in new[] { ("m_Settings.Intensity", 1.1f), ("m_Settings.Radius", .45f), ("m_Settings.DirectLightingStrength", .2f) }) { var q = sa.FindProperty(n); if (q != null) q.floatValue = v; } sa.ApplyModifiedPropertiesWithoutUndo(); EditorUtility.SetDirty(r);
            }
            var p = AssetDatabase.LoadAssetAtPath<UniversalRenderPipelineAsset>(PIPE); if (p == null) { p = UniversalRenderPipelineAsset.Create(r); AssetDatabase.CreateAsset(p, PIPE); }
            p.supportsHDR = true; p.msaaSampleCount = 4; p.shadowDistance = 240; p.shadowCascadeCount = 4; p.maxAdditionalLightsCount = 8; p.supportsCameraDepthTexture = true; var o = new SerializedObject(p); void S(string n, int v) { var q = o.FindProperty(n); if (q == null) return; if (q.propertyType == SerializedPropertyType.Boolean) q.boolValue = v != 0; else q.intValue = v; } S("m_MainLightShadowmapResolution", 4096); S("m_SoftShadowsSupported", 1); S("m_AdditionalLightsRenderingMode", 1); o.ApplyModifiedPropertiesWithoutUndo(); EditorUtility.SetDirty(p);
            GraphicsSettings.defaultRenderPipeline = p; int alt = QualitySettings.GetQualityLevel(); for (int i = 0; i < QualitySettings.names.Length; i++) { QualitySettings.SetQualityLevel(i, false); QualitySettings.renderPipeline = p; QualitySettings.vSyncCount = 1; } QualitySettings.SetQualityLevel(alt, false);
        }
        static void Material_(string n, bool inst) { string pf = MATS + "/" + n + ".mat"; if (File.Exists(pf)) return; var s = AssetDatabase.LoadAssetAtPath<Shader>("Assets/Resources/Shader/" + n + ".shader"); if (s != null) AssetDatabase.CreateAsset(new Material(s) { enableInstancing = inst }, pf); }

        static SerializedProperty EingabeFeld() { var a = AssetDatabase.LoadAllAssetsAtPath("ProjectSettings/ProjectSettings.asset").FirstOrDefault(); return a == null ? null : new SerializedObject(a).FindProperty("activeInputHandler"); }
        static int EingabeWert() => EingabeFeld()?.intValue ?? 0;
        /// <summary>Das Spiel nutzt den klassischen Input Manager. Ein Wechsel braucht einen Neustart des Editors.</summary>
        static bool Eingabe() { var f = EingabeFeld(); if (f == null || f.intValue != 1) return true; f.intValue = 0; f.serializedObject.ApplyModifiedProperties(); AssetDatabase.SaveAssets(); if (EditorUtility.DisplayDialog("Götterhand", "Die Eingabe wurde umgestellt. Unity muss dafür einmal neu starten.", "Jetzt neu starten", "Später")) EditorApplication.OpenProject(Directory.GetCurrentDirectory()); return false; }

        [MenuItem("Götterhand/Windows-Spiel bauen")] public static void BaueWindows() => Bau_(BuildTarget.StandaloneWindows64, "Build/Windows/Goetterhand.exe");
        [MenuItem("Götterhand/Mac-Spiel bauen")] public static void BaueMac() => Bau_(BuildTarget.StandaloneOSX, "Build/Mac/Goetterhand.app");
        [MenuItem("Götterhand/Linux-Spiel bauen")] public static void BaueLinux() => Bau_(BuildTarget.StandaloneLinux64, "Build/Linux/Goetterhand.x86_64");
        static void Bau_(BuildTarget z, string pfad)
        {
            if (!Fertig()) Alles(); Directory.CreateDirectory(Path.GetDirectoryName(pfad)); var r = BuildPipeline.BuildPlayer(new[] { SZENE }, pfad, z, BuildOptions.None); bool ok = r.summary.result == BuildResult.Succeeded; if (ok) Debug.Log("Fertig: " + pfad); else Debug.LogError("Der Bau ist fehlgeschlagen. Die Gründe stehen weiter oben in der Konsole."); if (Application.isBatchMode) EditorApplication.Exit(ok ? 0 : 1); else if (ok) EditorUtility.RevealInFinder(pfad);
        }
    }
}
