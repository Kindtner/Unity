#include "Form.h"
#include "Baukasten.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"
#include "MeshDescription.h"
#include "StaticMeshAttributes.h"

void FNetzdaten::Glaette()
{
	N.Init(FVector3f::ZeroVector, P.Num()); for (int32 K = 0; K + 2 < I.Num(); K += 3) { const FVector3f F = FVector3f::CrossProduct(P[I[K + 2]] - P[I[K]], P[I[K + 1]] - P[I[K]]); for (int32 E = 0; E < 3; E++) N[I[K + E]] += F; }
	// Ecken am selben Ort (Nähte) teilen sich die Normale
	TMap<FIntVector, FVector3f> Ort; const auto S = [](const FVector3f& V) { return FIntVector(FMath::RoundToInt(V.X * 50), FMath::RoundToInt(V.Y * 50), FMath::RoundToInt(V.Z * 50)); };
	for (int32 K = 0; K < P.Num(); K++) Ort.FindOrAdd(S(P[K]), FVector3f::ZeroVector) += N[K]; for (int32 K = 0; K < P.Num(); K++) { N[K] = Ort[S(P[K])].GetSafeNormal(); if (N[K].IsNearlyZero()) N[K] = FVector3f(0, 0, 1); }
}

namespace Form
{
static UStaticMesh* Lade(const FString& Pfad) { return LoadObject<UStaticMesh>(nullptr, *Pfad, nullptr, LOAD_NoWarn | LOAD_Quiet); }
UMaterialInterface* Stoff(const FString& Name) { return LoadObject<UMaterialInterface>(nullptr, *FString::Printf(TEXT("/Game/Stoffe/%s.%s"), *Name, *Name), nullptr, LOAD_NoWarn | LOAD_Quiet); }
UStaticMesh* Bauteil(const FString& N) { if (UStaticMesh* M = Baukasten::Hole(N)) return M; return Lade(FString::Printf(TEXT("/Game/Bauten/%s/%s/StaticMeshes/%s.%s"), *N, *N, *N, *N)); }
UStaticMesh* Natur(const TCHAR* O, const TCHAR* N) { return Lade(FString::Printf(TEXT("/Game/Natur/%s/%s/StaticMeshes/%s.%s"), O, O, N, N)); }
void Kleide(UStaticMeshComponent& C, bool bBaustelle)
{
	if (!C.GetStaticMesh()) return; const TArray<FStaticMaterial>& S = C.GetStaticMesh()->GetStaticMaterials();
	for (int32 K = 0; K < S.Num(); K++) if (UMaterialInterface* W = Stoff(TEXT("MI_") + S[K].MaterialSlotName.ToString() + (bBaustelle ? TEXT("_bau") : TEXT("")))) C.SetMaterial(K, W);
}
void KleideNatur(UStaticMeshComponent& C)
{
	if (!C.GetStaticMesh()) return; const TArray<FStaticMaterial>& S = C.GetStaticMesh()->GetStaticMaterials();
	for (int32 K = 0; K < S.Num(); K++) { const FString N = TEXT("MI_") + S[K].MaterialSlotName.ToString().ToLower(); if (UMaterialInterface* W = LoadObject<UMaterialInterface>(nullptr, *FString::Printf(TEXT("/Game/Natur/Stoffe/%s.%s"), *N, *N), nullptr, LOAD_NoWarn | LOAD_Quiet)) C.SetMaterial(K, W); }
}
UStaticMeshComponent* Neu(UObject* Besitzer, USceneComponent* An, UStaticMesh* Mesh, UMaterialInterface* W, bool bSchatten)
{
	UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(Besitzer); C->SetMobility(EComponentMobility::Movable); C->SetStaticMesh(Mesh); C->SetCollisionEnabled(ECollisionEnabled::NoCollision); C->SetCanEverAffectNavigation(false); C->SetCastShadow(bSchatten);
	if (W && Mesh) for (int32 K = 0; K < FMath::Max(1, Mesh->GetStaticMaterials().Num()); K++) C->SetMaterial(K, W); C->SetupAttachment(An); C->RegisterComponent(); return C;
}
static void Fuege(FMeshDescription& M, FStaticMeshAttributes& A, const FNetzdaten& D, FName Platz)
{
	auto P = A.GetVertexPositions(); auto N = A.GetVertexInstanceNormals(), T = A.GetVertexInstanceTangents(); auto B = A.GetVertexInstanceBinormalSigns(); auto C = A.GetVertexInstanceColors(); auto U = A.GetVertexInstanceUVs();
	const FPolygonGroupID G = M.CreatePolygonGroup(); A.GetPolygonGroupMaterialSlotNames()[G] = Platz; TArray<FVertexInstanceID> E; E.Reserve(D.P.Num());
	for (int32 K = 0; K < D.P.Num(); K++) { const FVertexID V = M.CreateVertex(); P[V] = D.P[K]; const FVertexInstanceID I = M.CreateVertexInstance(V); const FVector3f Nk = D.N.IsValidIndex(K) ? D.N[K] : FVector3f(0, 0, 1); FVector3f Tk = FVector3f::CrossProduct(FVector3f(0, 0, 1), Nk); if (Tk.SizeSquared() < 1e-4f) Tk = FVector3f(1, 0, 0); N[I] = Nk; T[I] = Tk.GetSafeNormal(); B[I] = 1; C[I] = FVector4f(FLinearColor(D.C[K])); U.Set(I, 0, D.UV[K]); E.Add(I); }
	for (int32 K = 0; K + 2 < D.I.Num(); K += 3) { const int32 X = D.I[K], Y = D.I[K + 1], Z = D.I[K + 2]; if (X != Y && Y != Z && X != Z) M.CreateTriangle(G, {E[X], E[Y], E[Z]}); }
}
static UStaticMesh* Giesse(UObject* Besitzer, const FMeshDescription& M, const TArray<TPair<FName, UMaterialInterface*>>& Plaetze)
{
	UStaticMesh* S = NewObject<UStaticMesh>(Besitzer); for (const auto& Q : Plaetze) { FStaticMaterial Platz(Q.Value, Q.Key); Platz.UVChannelData = FMeshUVChannelInfo(1.f); S->GetStaticMaterials().Add(Platz); } UStaticMesh::FBuildMeshDescriptionsParams Bauart; Bauart.bFastBuild = true; Bauart.bMarkPackageDirty = false; Bauart.bBuildSimpleCollision = false; S->BuildFromMeshDescriptions({&M}, Bauart); return S;
}
UStaticMesh* Netz(UObject* Besitzer, const FNetzdaten& D, UMaterialInterface* W) { FMeshDescription M; FStaticMeshAttributes A(M); A.Register(); A.GetVertexInstanceUVs().SetNumChannels(1); Fuege(M, A, D, TEXT("Stoff")); return Giesse(Besitzer, M, {TPair<FName, UMaterialInterface*>(TEXT("Stoff"), W)}); }
UStaticMesh* Netz(UObject* Besitzer, const TMap<FName, FNetzdaten>& Teile) { FMeshDescription M; FStaticMeshAttributes A(M); A.Register(); A.GetVertexInstanceUVs().SetNumChannels(1); TArray<TPair<FName, UMaterialInterface*>> P; for (const auto& T : Teile) { Fuege(M, A, T.Value, T.Key); P.Emplace(T.Key, Stoff(TEXT("MI_") + T.Key.ToString())); } return Giesse(Besitzer, M, P); }
void Schlauch(FNetzdaten& D, const TArray<FVector3f>& L, const TArray<FVector2f>& R, int32 Seiten, float Falten, int32 Zahl)
{
	const int32 Start = D.P.Num(); float Weg = 0;
	for (int32 K = 0; K < L.Num(); K++)
	{
		const FVector3f Ri = (L[FMath::Min(K + 1, L.Num() - 1)] - L[FMath::Max(K - 1, 0)]).GetSafeNormal(); FVector3f X = FVector3f(1, 0, 0); X = (X - Ri * FVector3f::DotProduct(X, Ri)).GetSafeNormal(); if (X.IsNearlyZero()) X = FVector3f(0, 1, 0); const FVector3f Y = FVector3f::CrossProduct(Ri, X); if (K) Weg += FVector3f::Dist(L[K], L[K - 1]);
		for (int32 S = 0; S <= Seiten; S++) { const float W = 2 * PI * S / Seiten, F = 1 + Falten * (float(K) / L.Num()) * FMath::Sin(W * Zahl); D.Ecke(L[K] + (X * FMath::Cos(W) * R[K].X + Y * FMath::Sin(W) * R[K].Y) * F, FVector2f(float(S) / Seiten, Weg * .01f), FColor(128, 128, 128)); }
	}
	for (int32 K = 0; K + 1 < L.Num(); K++) for (int32 S = 0; S < Seiten; S++) { const int32 A = Start + K * (Seiten + 1) + S, B = A + Seiten + 1; D.Drei(A, B, A + 1); D.Drei(A + 1, B, B + 1); }
}
}
