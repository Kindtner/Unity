using UnityEditor;
using UnityEngine;

namespace Goetterhand
{
    /// <summary>Stellt beim Import alles so ein, wie das Spiel es braucht.</summary>
    public sealed class Import : AssetPostprocessor
    {
        public override uint GetVersion() => 3;
        bool Unser => assetPath.StartsWith("Assets/Resources/");
        void OnPreprocessModel()
        {
            if (!Unser) return; var m = (ModelImporter)assetImporter; bool natur = assetPath.Contains("/Natur/"), bau = assetPath.Contains("/Gebaeude/"), lebt = !natur && !bau; m.importCameras = m.importLights = false; m.importBlendShapes = false; m.isReadable = natur; m.meshCompression = ModelImporterMeshCompression.Off; m.importTangents = ModelImporterTangents.None;
            m.materialImportMode = bau ? ModelImporterMaterialImportMode.None : ModelImporterMaterialImportMode.ImportStandard; m.materialLocation = ModelImporterMaterialLocation.InPrefab; if (lebt) { m.animationType = ModelImporterAnimationType.Legacy; m.generateAnimations = ModelImporterGenerateAnimations.GenerateAnimations; m.importAnimation = true; m.animationCompression = ModelImporterAnimationCompression.KeyframeReduction; m.optimizeGameObjects = false; } else { m.animationType = ModelImporterAnimationType.None; m.importAnimation = false; }
        }
        void OnPreprocessTexture()
        {
            if (!Unser) return; var t = (TextureImporter)assetImporter; t.maxTextureSize = 2048; t.mipmapEnabled = true;
            if (assetPath.Contains("/Boden/")) { t.sRGBTexture = false; t.anisoLevel = 8; t.wrapMode = TextureWrapMode.Repeat; t.alphaIsTransparency = false; t.alphaSource = TextureImporterAlphaSource.FromInput; t.textureCompression = TextureImporterCompression.CompressedHQ; }
            else if (assetPath.Contains("/Bilder/")) { t.mipmapEnabled = true; t.alphaIsTransparency = true; t.wrapMode = TextureWrapMode.Clamp; t.textureCompression = TextureImporterCompression.Uncompressed; t.npotScale = TextureImporterNPOTScale.None; }
            else if (assetPath.Contains("/NaturTex/")) { t.anisoLevel = 4; if (assetPath.EndsWith(".png")) { t.alphaIsTransparency = true; t.mipMapsPreserveCoverage = true; t.alphaTestReferenceValue = .42f; } if (assetPath.Contains("_Normal.")) t.textureType = TextureImporterType.NormalMap; }
        }
    }
}
