#include "Werkzeug.h"
#include "Kern/Gelaende.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"
#if WITH_EDITOR
#include "AssetRegistry/AssetRegistryModule.h"
#include "Async/ParallelFor.h"
#include "FileHelpers.h"
#include "MeshDescription.h"
#include "StaticMeshAttributes.h"
#endif

int32 UWerkzeug::BaueGelaende(UMaterialInterface* Material, float Schritt, int32 Von, int32 Anzahl)
{
	int32 Fertig = 0;
#if WITH_EDITOR
	static Goetter::Welt Welt; const Goetter::Gelaende G(Welt);
	const float Breite = 2.f * Goetter::Welt::Halb / Kacheln; const int32 N = FMath::RoundToInt(Breite / Schritt); const float S = Breite / N;
	for (int32 K = Von; K < FMath::Min(Von + Anzahl, Kacheln * Kacheln); K++)
	{
		// Unreal: X = Norden (z), Y = Osten (x), in Zentimetern. Ursprung der Kachel liegt in ihrer Ecke.
		const float X0 = -Goetter::Welt::Halb + (K % Kacheln) * Breite, Z0 = -Goetter::Welt::Halb + (K / Kacheln) * Breite; const int32 R = N + 3;
		TArray<float> H; H.SetNumUninitialized(R * R); TArray<FVector4f> Farbe; Farbe.SetNumUninitialized((N + 1) * (N + 1));
		ParallelFor(R, [&](int32 J) { for (int32 I = 0; I < R; I++) H[J * R + I] = G.H(X0 + (I - 1) * S, Z0 + (J - 1) * S); });
		// Der Editor speichert Eckfarben sRGB-verschlüsselt, M_Boden entschlüsselt sie wieder.
		ParallelFor(N + 1, [&](int32 J) { for (int32 I = 0; I <= N; I++) { const Goetter::Boden B = G.Art(X0 + I * S, Z0 + J * S); Farbe[J * (N + 1) + I] = FVector4f(B.wald, B.fels, B.ufer, B.acker); } });
		FMeshDescription M; FStaticMeshAttributes A(M); A.Register(); auto Ort = A.GetVertexPositions(); auto Nor = A.GetVertexInstanceNormals(); auto Tan = A.GetVertexInstanceTangents(); auto Bi = A.GetVertexInstanceBinormalSigns(); auto Col = A.GetVertexInstanceColors(); auto UV = A.GetVertexInstanceUVs();
		UV.SetNumChannels(1); M.ReserveNewVertices((N + 1) * (N + 1)); M.ReserveNewVertexInstances((N + 1) * (N + 1)); M.ReserveNewTriangles(N * N * 2);
		const FPolygonGroupID Gruppe = M.CreatePolygonGroup(); A.GetPolygonGroupMaterialSlotNames()[Gruppe] = TEXT("Boden"); TArray<FVertexInstanceID> E; E.Reserve((N + 1) * (N + 1));
		for (int32 J = 0; J <= N; J++) for (int32 I = 0; I <= N; I++)
		{
			const auto At = [&](int32 DI, int32 DJ) { return H[(J + 1 + DJ) * R + I + 1 + DI]; };
			const FVertexID V = M.CreateVertex(); Ort[V] = FVector3f(J * S, I * S, At(0, 0)) * 100; const FVertexInstanceID VI = M.CreateVertexInstance(V); E.Add(VI);
			Nor[VI] = FVector3f(-(At(0, 1) - At(0, -1)), -(At(1, 0) - At(-1, 0)), 2 * S).GetSafeNormal(); Tan[VI] = FVector3f(2 * S, 0, At(0, 1) - At(0, -1)).GetSafeNormal(); Bi[VI] = 1;
			Col[VI] = Farbe[J * (N + 1) + I]; UV.Set(VI, 0, FVector2f((Z0 + J * S + Goetter::Welt::Halb) / (2.f * Goetter::Welt::Halb), (X0 + I * S + Goetter::Welt::Halb) / (2.f * Goetter::Welt::Halb)));
		}
		for (int32 J = 0; J < N; J++) for (int32 I = 0; I < N; I++)
		{
			const FVertexInstanceID P = E[J * (N + 1) + I], Q = E[J * (N + 1) + I + 1], U = E[(J + 1) * (N + 1) + I], W = E[(J + 1) * (N + 1) + I + 1];
			M.CreateTriangle(Gruppe, {P, Q, U}); M.CreateTriangle(Gruppe, {Q, W, U});
		}
		const FString Name = FString::Printf(TEXT("SM_Gelaende_%02d"), K); UPackage* Paket = CreatePackage(*(TEXT("/Game/Welt/") + Name)); Paket->FullyLoad();
		UStaticMesh* Mesh = FindObject<UStaticMesh>(Paket, *Name); const bool bNeu = !Mesh; if (bNeu) Mesh = NewObject<UStaticMesh>(Paket, *Name, RF_Public | RF_Standalone);
		Mesh->GetStaticMaterials() = {FStaticMaterial(Material, TEXT("Boden"), TEXT("Boden"))}; Mesh->SetNumSourceModels(1); FStaticMeshSourceModel& Quelle = Mesh->GetSourceModel(0);
		Quelle.BuildSettings.bRecomputeNormals = false; Quelle.BuildSettings.bRecomputeTangents = false; Quelle.BuildSettings.bGenerateLightmapUVs = false; Quelle.BuildSettings.DistanceFieldResolutionScale = 2;
		FMeshNaniteSettings Nanite = Mesh->GetNaniteSettings(); Nanite.bEnabled = true; Mesh->SetNaniteSettings(Nanite);
		Mesh->CreateMeshDescription(0, MoveTemp(M)); Mesh->CommitMeshDescription(0); Mesh->Build(true); Mesh->MarkPackageDirty(); if (bNeu) FAssetRegistryModule::AssetCreated(Mesh);
		if (UEditorLoadingAndSavingUtils::SavePackages({Paket}, false)) Fertig++;
	}
#endif
	return Fertig;
}

int32 UWerkzeug::SetzeStoffe(UStaticMesh* Mesh, const TArray<UMaterialInterface*>& Stoffe, int32 Erhalt)
{
#if WITH_EDITOR
	if (!Mesh) return -1;
	bool bStoff = false; TArray<FStaticMaterial>& M = Mesh->GetStaticMaterials(); for (int32 I = 0; I < FMath::Min(M.Num(), Stoffe.Num()); I++) if (Stoffe[I] && M[I].MaterialInterface != Stoffe[I]) { M[I].MaterialInterface = Stoffe[I]; bStoff = true; }
	FMeshNaniteSettings N = Mesh->GetNaniteSettings(); const ENaniteShapePreservation E = Erhalt == 2 ? ENaniteShapePreservation::Voxelize : Erhalt == 1 ? ENaniteShapePreservation::PreserveArea : ENaniteShapePreservation::None;
	const bool bBau = !N.bEnabled || N.ShapePreservation != E; if (!bStoff && !bBau) return 0;
	N.bEnabled = true; N.ShapePreservation = E; Mesh->SetNaniteSettings(N); if (bBau) Mesh->Build(true); Mesh->MarkPackageDirty();
	return UEditorLoadingAndSavingUtils::SavePackages({Mesh->GetPackage()}, false) ? (bBau ? 2 : 1) : -1;
#else
	return -1;
#endif
}
