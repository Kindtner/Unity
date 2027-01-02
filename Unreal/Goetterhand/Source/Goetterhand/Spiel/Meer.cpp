// Meeresnetz und Tiefenkarte, beim Spielstart berechnet.
#include "Insel.h"
#include "Async/ParallelFor.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/Texture2D.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Math/Float16Color.h"
#include "MeshDescription.h"
#include "StaticMeshAttributes.h"

void AInsel::Wasser()
{
	UMaterialInterface* Stoff = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Stoffe/M_Meer.M_Meer"));
	// Netz: Ringe um den Blick, nah ganz fein, am Horizont grob. Es wandert mit der Kamera.
	constexpr int32 N = 512; TArray<float> Ringe; for (float R = .6f; R < 70000; R *= R < 1500 ? 1.0175f : 1.06f) Ringe.Add(R);
	FMeshDescription M; FStaticMeshAttributes A(M); A.Register(); auto P = A.GetVertexPositions(); auto Nor = A.GetVertexInstanceNormals(), Tan = A.GetVertexInstanceTangents(); auto Bi = A.GetVertexInstanceBinormalSigns(); auto Col = A.GetVertexInstanceColors(); auto UV = A.GetVertexInstanceUVs(); UV.SetNumChannels(1);
	M.ReserveNewVertices(N * Ringe.Num() + 1); M.ReserveNewVertexInstances(N * Ringe.Num() + 1); M.ReserveNewTriangles(N * Ringe.Num() * 2); const FPolygonGroupID G = M.CreatePolygonGroup(); A.GetPolygonGroupMaterialSlotNames()[G] = TEXT("Meer");
	const auto Ecke = [&](FVector3f O) { const FVertexID V = M.CreateVertex(); P[V] = O; const FVertexInstanceID I = M.CreateVertexInstance(V); Nor[I] = FVector3f(0, 0, 1); Tan[I] = FVector3f(1, 0, 0); Bi[I] = 1; Col[I] = FVector4f(1, 1, 1, 1); UV.Set(I, 0, FVector2f::ZeroVector); return I; };
	const FVertexInstanceID Mitte = Ecke(FVector3f::ZeroVector); TArray<FVertexInstanceID> E; E.Reserve(N * Ringe.Num()); const auto Drei = [&](FVertexInstanceID X, FVertexInstanceID Y, FVertexInstanceID Z) { M.CreateTriangle(G, {X, Y, Z}); };
	for (int32 R = 0; R < Ringe.Num(); R++) for (int32 I = 0; I < N; I++) { const float W = 2 * PI * (I + .5f * (R & 1)) / N; E.Add(Ecke(FVector3f(FMath::Cos(W), FMath::Sin(W), 0) * Ringe[R] * 100)); }
	for (int32 I = 0; I < N; I++) Drei(Mitte, E[(I + 1) % N], E[I]);
	for (int32 R = 0; R + 1 < Ringe.Num(); R++) for (int32 I = 0; I < N; I++) { const int32 J = (I + 1) % N; const FVertexInstanceID X = E[R * N + I], Y = E[R * N + J], U = E[(R + 1) * N + I], W = E[(R + 1) * N + J]; if (R & 1) { Drei(X, W, U); Drei(X, Y, W); } else { Drei(X, Y, U); Drei(Y, W, U); } }
	MeerNetz = NewObject<UStaticMesh>(this); FStaticMaterial Platz(Stoff, TEXT("Meer")); Platz.UVChannelData = FMeshUVChannelInfo(1.f); MeerNetz->GetStaticMaterials().Add(Platz); UStaticMesh::FBuildMeshDescriptionsParams Bauart; Bauart.bFastBuild = true; Bauart.bMarkPackageDirty = false; Bauart.bBuildSimpleCollision = false; MeerNetz->BuildFromMeshDescriptions({&M}, Bauart); Meer->SetStaticMesh(MeerNetz);

	// Tiefenkarte: R = Höhe des Grundes in Metern, G = offenes Meer (1) oder See (0)
	const Goetter::Welt& W = *Welt; constexpr int32 B = Goetter::Welt::Breite; const float Halb = Goetter::Welt::Halb; TArray<int32> Weit; Weit.Init(-1, B * B); TArray<int32> Liste; const auto Nass = [&](int32 K) { return W.hoehe[size_t(K)] < .05f; };
	for (int32 I = 0; I < B; I++) for (const int32 K : {I, (B - 1) * B + I, I * B, I * B + B - 1}) if (Nass(K) && Weit[K] < 0) { Weit[K] = 0; Liste.Add(K); }
	const auto Nachbarn = [&](int32 K, auto&& F) { const int32 X = K % B, Z = K / B; if (X > 0) F(K - 1); if (X < B - 1) F(K + 1); if (Z > 0) F(K - B); if (Z < B - 1) F(K + B); };
	for (int32 I = 0; I < Liste.Num(); I++) { const int32 K = Liste[I]; Nachbarn(K, [&](int32 Q) { if (Weit[Q] < 0 && Nass(Q)) { Weit[Q] = 0; Liste.Add(Q); } }); }
	for (int32 I = 0; I < Liste.Num(); I++) { const int32 K = Liste[I]; if (Weit[K] < 14) Nachbarn(K, [&](int32 Q) { if (Weit[Q] < 0) { Weit[Q] = Weit[K] + 1; Liste.Add(Q); } }); }
	constexpr int32 T = 2048; TArray<FFloat16Color> D; D.SetNumUninitialized(T * T);
	ParallelFor(T, [&](int32 V) { for (int32 U = 0; U < T; U++)
	{
		const float Z = (U + .5f) / T * 2 * Halb - Halb, X = (V + .5f) / T * 2 * Halb - Halb; const float Gx = FMath::Clamp((X + Halb) / 2, 0.f, B - 1.001f), Gz = FMath::Clamp((Z + Halb) / 2, 0.f, B - 1.001f); const int32 I = int32(Gx), J = int32(Gz);
		const auto O = [&](int32 DA, int32 C) { const int32 S = Weit[FMath::Min(J + C, B - 1) * B + FMath::Min(I + DA, B - 1)]; return S < 0 ? 0.f : 1 - FMath::SmoothStep(7.f, 14.f, float(S)); };
		D[V * T + U] = FFloat16Color(FLinearColor(FMath::Lerp(Gelaende->H(X, Z), -30.f, FMath::SmoothStep(520.f, 596.f, FMath::Max(FMath::Abs(X), FMath::Abs(Z)))), FMath::BiLerp(O(0, 0), O(1, 0), O(0, 1), O(1, 1), Gx - I, Gz - J), 0, 1));
	} });
	TiefeTex = UTexture2D::CreateTransient(T, T, PF_FloatRGBA); TiefeTex->SRGB = false; TiefeTex->Filter = TF_Bilinear; TiefeTex->AddressX = TiefeTex->AddressY = TA_Clamp; TiefeTex->NeverStream = true;
	FTexture2DMipMap& Stufe = TiefeTex->GetPlatformData()->Mips[0]; FMemory::Memcpy(Stufe.BulkData.Lock(LOCK_READ_WRITE), D.GetData(), int64(D.Num()) * sizeof(FFloat16Color)); Stufe.BulkData.Unlock(); TiefeTex->UpdateResource();
	if (Stoff) { MeerStoff = UMaterialInstanceDynamic::Create(Stoff, this); MeerStoff->SetTextureParameterValue(TEXT("Tiefe"), TiefeTex); Meer->SetMaterial(0, MeerStoff); }
}
