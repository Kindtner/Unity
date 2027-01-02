#include "Volk.h"
#include "Effekte.h"
#include "Insel.h"
#include "Kleidung.h"
#include "Ton.h"
#include "Animation/AnimSequence.h"
#include "Async/ParallelFor.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInstanceDynamic.h"

using namespace Goetter;

namespace
{
/** Werkzeuge in der rechten Hand. */
enum EWerkzeug : int32 { WKeins = -1, WAxt, WHammer, WSpitzhacke, WSichel, WSpeer, WSchwert, WKeule, WBogen };
const TCHAR* const WerkzeugName[] = {TEXT("axt"), TEXT("hammer"), TEXT("spitzhacke"), TEXT("sichel"), TEXT("speer"), TEXT("schwert"), TEXT("keule"), TEXT("bogen")};
const FLinearColor Stoffe[] = {{.60f, .53f, .40f}, {.47f, .27f, .08f}, {.33f, .10f, .045f}, {.07f, .11f, .20f}, {.16f, .16f, .07f}, {.21f, .035f, .05f}, {.50f, .46f, .38f}, {.26f, .17f, .09f}, {.11f, .17f, .14f}, {.56f, .40f, .18f}};
const FLinearColor Azteken[] = {{.56f, .50f, .40f}, {.40f, .05f, .03f}, {.03f, .17f, .13f}, {.50f, .22f, .03f}, {.05f, .12f, .24f}};
bool Weiblich(const std::string& N) { for (int32 V = 0; V <= 4; V++) { const auto& L = Daten::StammNamen(V); for (size_t I = 0; I < L.size(); I++) if (N == L[I]) return I % 2 == 1; } return false; }
/** Farben und Haut der vier Völker: Kleid, Borte, Umhang der Truppen; Tönung der Dorfkleider; Haut von, bis. */
struct FTracht { FLinearColor Kleid, Borte, Umhang, Dorf; float Haut0, Haut1; };
const FTracht Trachten[] = {{{.25f, .035f, .025f}, {.55f, .36f, .12f}, {.30f, .03f, .022f}, {.56f, .50f, .40f}, .06f, .46f}, {{.06f, .10f, .17f}, {.30f, .24f, .15f}, {.11f, .085f, .065f}, {.17f, .20f, .22f}, .01f, .16f}, {{.60f, .54f, .42f}, {.03f, .27f, .30f}, {.02f, .20f, .24f}, {.62f, .56f, .44f}, .42f, .80f}, {{.030f, .035f, .065f}, {.38f, .035f, .03f}, {.34f, .025f, .025f}, {.13f, .15f, .24f}, .10f, .26f}};
float Strecke(const UAnimSequence* S, float Ersatz) { const float V = S && S->GetPlayLength() > .1f ? float(const_cast<UAnimSequence*>(S)->ExtractRootMotionFromRange(0, S->GetPlayLength(), FAnimExtractContext()).GetTranslation().Size()) / S->GetPlayLength() * .01f : 0; return V > .6f ? V : Ersatz; }
}

AVolk::AVolk() { PrimaryActorTick.bCanEverTick = true; RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Wurzel")); }
void AVolk::Lade()
{
	const TCHAR* const Ort = TEXT("/Game/Characters/Mannequins/"); const auto Hole = [&](const TCHAR* Kurz, const TCHAR* Pfad, const TCHAR* Name) { UAnimSequence* S = LoadObject<UAnimSequence>(nullptr, *FString::Printf(TEXT("%sAnims/%s/%s.%s"), Ort, Pfad, Name, Name), nullptr, LOAD_NoWarn | LOAD_Quiet); if (S) Filme.Add(Kurz, S); else UE_LOG(LogTemp, Warning, TEXT("Bewegung fehlt: %s"), Name); };
	Mann = LoadObject<USkeletalMesh>(nullptr, *FString::Printf(TEXT("%sMeshes/SKM_Manny_Simple.SKM_Manny_Simple"), Ort), nullptr, LOAD_NoWarn | LOAD_Quiet); Frau = LoadObject<USkeletalMesh>(nullptr, *FString::Printf(TEXT("%sMeshes/SKM_Quinn_Simple.SKM_Quinn_Simple"), Ort), nullptr, LOAD_NoWarn | LOAD_Quiet); if (!Frau) Frau = Mann;
	Hole(TEXT("Steh"), TEXT("Unarmed"), TEXT("MM_Idle")); Hole(TEXT("Geh"), TEXT("Unarmed/Walk"), TEXT("MF_Unarmed_Walk_Fwd")); Hole(TEXT("Lauf"), TEXT("Unarmed/Jog"), TEXT("MF_Unarmed_Jog_Fwd")); Hole(TEXT("Fall"), TEXT("Unarmed/Jump"), TEXT("MM_Fall_Loop"));
	const TCHAR* const Tode[] = {TEXT("MM_Death_Back_01"), TEXT("MM_Death_Front_01"), TEXT("MM_Death_Front_02"), TEXT("MM_Death_Front_03"), TEXT("MM_Death_Left_01"), TEXT("MM_Death_Right_01")}; for (int32 K = 0; K < 6; K++) Hole(*FString::Printf(TEXT("Tod%d"), K), TEXT("Death"), Tode[K]);
	if (!Mann) { UE_LOG(LogTemp, Warning, TEXT("Körper fehlt")); return; }
	BauMann.Beginne(*Mann); BauFrau.Beginne(*Frau); UMaterialInterface* H = Form::Stoff(TEXT("M_Mensch"));
	const auto Stoff = [&](const FKoerperbau& B) { UMaterialInstanceDynamic* M = UMaterialInstanceDynamic::Create(H, this); const auto P = [&](const TCHAR* N, EGlied G) { const FVector L = B.R(G).GetLocation(); M->SetVectorParameterValue(N, FLinearColor(FMath::Abs(L.X), L.Y, L.Z, 0)); }; P(TEXT("Schulter"), GOberarmL); P(TEXT("Ellbogen"), GUnterarmL); P(TEXT("Hand"), GHandL); M->SetVectorParameterValue(TEXT("Mass"), FLinearColor(B.R(GHals).GetLocation().Z, B.R(GBecken).GetLocation().Z, B.R(GWadeL).GetLocation().Z, B.R(GFussL).GetLocation().Z)); return M; };
	MannStoff = Stoff(BauMann); FrauStoff = Stoff(BauFrau);
	using namespace Kleidung; UMaterialInterface *K = Form::Stoff(TEXT("M_Kopf")), *T = Form::Stoff(TEXT("M_Kleid")), *Holz = Form::Stoff(TEXT("MI_holz")), *Bronze = Form::Stoff(TEXT("MI_bronze"));
	const struct { bool bFrau; EHaar H; float B; } Koepfe[] = {{false, EHaar::Kurz, 0}, {false, EHaar::Kurz, .9f}, {false, EHaar::Locken, .1f}, {false, EHaar::Glatze, 1.5f}, {false, EHaar::Locken, 1.1f}, {false, EHaar::Lang, .1f}, {true, EHaar::Knoten, 0}, {true, EHaar::Lang, 0}, {true, EHaar::Locken, 0}, {true, EHaar::Kurz, 0}, {false, EHaar::Helmhaar, .8f}, {false, EHaar::Lang, 0}};
	TArray<FNetzdaten> D; D.SetNum(UE_ARRAY_COUNT(Koepfe)); ParallelFor(D.Num(), [&](int32 I) { D[I] = Kopf(Koepfe[I].bFrau, Koepfe[I].H, Koepfe[I].B, I + 1); }); for (int32 I = 0; I < D.Num(); I++) Netze.Add(*FString::Printf(TEXT("kopf%d"), I), Form::Netz(this, D[I], K));
	Netze.Add(TEXT("strohhut"), Form::Netz(this, Strohhut(), T)); Netze.Add(TEXT("nemes"), Form::Netz(this, Nemes(), T)); Netze.Add(TEXT("haube"), Form::Netz(this, Haube(), T));
	{ using P = FVector3f; const FColor Horn(214, 200, 170), Spitze(70, 56, 44); TArray<FKapsel> L; for (const float Y : {1.f, -1.f}) L.Append({{P(8.5f * Y, 0, 7), P(15 * Y, 0, 9), 2.5f, 2.1f, Horn}, {P(15 * Y, 0, 9), P(19 * Y, 1, 15), 2.1f, 1.4f, Horn}, {P(19 * Y, 1, 15), P(18 * Y, 2, 21), 1.4f, .35f, Spitze}}); Netze.Add(TEXT("hoerner"), Form::Netz(this, Tierbau::Huelle(L, .6f, 1, Horn, 0, false), Form::Stoff(TEXT("M_Tier")))); }
	Netze.Add(TEXT("tunika"), Form::Netz(this, Rock(47, 6, 13, .055f), T)); Netze.Add(TEXT("gewand"), Form::Netz(this, Rock(86, 11, 15, .075f), T)); Netze.Add(TEXT("schurz"), Form::Netz(this, Rock(30, 4, 21, .05f), T)); Netze.Add(TEXT("huefttuch"), Form::Netz(this, Rock(34, 3, 9, .04f), T)); Netze.Add(TEXT("lende"), Form::Netz(this, Lendentuch(44), T)); Netze.Add(TEXT("umhang"), Form::Netz(this, Umhang(104), T)); Netze.Add(TEXT("axtstiel"), Form::Netz(this, Stiel(-30, 44, 1.7f), Holz)); Netze.Add(TEXT("axtblatt"), Form::Netz(this, Axtblatt(), Bronze));
}
FTransform AVolk::KopfLage(const FKoerperbau& B) const { const FVector H = B.R(GKopf).GetLocation(); return FTransform(FQuat::Identity, H + FVector(0, 2.2, 8.2)); }
FTransform AVolk::SchildLage(const FKoerperbau& B) const
{
	const FVector E = B.R(GUnterarmL).GetLocation(), H = B.R(GHandL).GetLocation(), F = (H - E).GetSafeNormal(); FVector N = -B.Handflaeche(false); N = (N - F * FVector::DotProduct(N, F)).GetSafeNormal(); return FTransform(FRotationMatrix::MakeFromZX(N, F).ToQuat(), FMath::Lerp(E, H, .55) + N * 6);
}
UStaticMeshComponent* AVolk::Haenge(FFigur& F, UStaticMesh* M, EGlied G, const FTransform& Lage, UMaterialInterface* W)
{
	if (!M || !F.Leib) return nullptr; static const TCHAR* const N[GZahl] = {TEXT("pelvis"), TEXT("spine_01"), TEXT("spine_03"), TEXT("spine_05"), TEXT("neck_01"), TEXT("head"), TEXT("upperarm_l"), TEXT("upperarm_r"), TEXT("lowerarm_l"), TEXT("lowerarm_r"), TEXT("hand_l"), TEXT("hand_r")};
	UStaticMeshComponent* C = Form::Neu(this, F.Leib, M, W); C->AttachToComponent(F.Leib, FAttachmentTransformRules::KeepRelativeTransform, N[G]); C->SetRelativeTransform(F.Bau->An(G, Lage)); return C;
}
void AVolk::Mensch(FFigur& F)
{
	const Goetter::Mensch& M = *F.M; const uint32 Z = uint32(M.aussehen * 7919 + M.id * 104729); const auto W = [Z](int32 K) { return float((Z * (2 * K + 1) * 2654435761u) >> 12 & 1023) / 1023.f; };
	F.Art = M.art; F.Wurzel = NewObject<USceneComponent>(this); F.Wurzel->SetMobility(EComponentMobility::Movable); F.Wurzel->SetupAttachment(RootComponent); F.Wurzel->RegisterComponent();
	if (M.art == Kaempfer::Bestie) { F.Tier = MakeUnique<FTier>(); F.Tier->Baue(this, F.Wurzel, ETier::Bestie); F.Groesse = 1.5f; return; }
	if (M.art == Kaempfer::Katapult) { F.Wagen = Form::Neu(this, F.Wurzel, Form::Bauteil(TEXT("belagerer"))); Form::Kleide(*F.Wagen); F.Wagen->SetRelativeRotation(FRotator(0, 90, 0)); F.Arm = Form::Neu(this, F.Wagen, LoadObject<UStaticMesh>(nullptr, TEXT("/Game/Bauten/belagerer/belagerer/StaticMeshes/belagerer__arm.belagerer__arm"), nullptr, LOAD_NoWarn | LOAD_Quiet)); if (!F.Arm->GetStaticMesh()) F.Arm->SetStaticMesh(Form::Bauteil(TEXT("belagerer__arm"))); Form::Kleide(*F.Arm); F.Arm->SetRelativeLocation(FVector(0, 10, 80)); return; }
	const bool bFeind = M.team == 1, bFrau = M.art == Kaempfer::Keiner && Weiblich(M.name), bGeist = M.art == Kaempfer::Ahne, bStein = M.art == Kaempfer::Waechter; F.Bau = bFrau ? &BauFrau : &BauMann; F.Groesse = M.art == Kaempfer::Haeuptling ? 1.5f : bStein ? 4.2f : (bFrau ? .97f : 1.f) * (.955f + .10f * W(1));
	F.Leib = NewObject<USkeletalMeshComponent>(this); F.Leib->SetMobility(EComponentMobility::Movable); F.Leib->SetSkeletalMeshAsset(bFrau ? Frau : Mann); F.Leib->SetCollisionEnabled(ECollisionEnabled::NoCollision); F.Leib->SetGenerateOverlapEvents(false); F.Leib->SetCanEverAffectNavigation(false); F.Leib->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::OnlyTickPoseWhenRendered; F.Leib->bEnableUpdateRateOptimizations = true; F.Leib->SetBoundsScale(1.6f); F.Leib->SetupAttachment(F.Wurzel); F.Leib->RegisterComponent(); F.Leib->SetRelativeRotation(FRotator(0, -90, 0));
	F.Leib->SetAnimInstanceClass(UMenschAnim::StaticClass()); F.Anim = Cast<UMenschAnim>(F.Leib->GetAnimInstance()); if (F.Anim) F.Anim->H.Bau = F.Bau; for (int32 K = 0; K < F.Leib->GetNumMaterials(); K++) F.Leib->SetMaterial(K, bFrau ? FrauStoff : MannStoff);
	// Was jemand gelernt hat, bestimmt Waffe, Rüstung und Kopfbedeckung; das Volk bestimmt die Farben
	const int32 St = FMath::Clamp(Insel->Spiel().stamm, 0, 3), Sc = bFeind ? 0 : M.schulen ? M.schulen : M.art == Kaempfer::Hoplit ? int32(SchuleNah) : M.art == Kaempfer::Reiter ? SchuleNah | SchuleReiten : M.art == Kaempfer::Bogen || M.art == Kaempfer::Langbogen ? int32(SchuleFern) : M.art == Kaempfer::Heiler ? int32(SchuleWeihe) : 0; const FTracht& Tr = Trachten[St]; const bool bNahkampf = (Sc & SchuleNah) != 0, bFernkampf = (Sc & SchuleFern) && !bNahkampf, bGeweiht = (Sc & SchuleWeihe) != 0, bSchwert = bNahkampf && !(Sc & SchuleReiten) && (St == 3 || (Sc & (SchuleFern | SchuleWeihe))); const int32 Rang = FMath::CountBits64(uint64(Sc)); if (Rang == 4) F.Groesse *= 1.14f;
	F.Waffe = Sc ? bFernkampf ? WBogen : bSchwert ? WSchwert : Sc == SchuleWeihe ? WKeins : WSpeer : M.art == Kaempfer::Ahne ? WSpeer : M.art == Kaempfer::Krieger || M.art == Kaempfer::Jaguar || M.art == Kaempfer::Haeuptling ? WKeule : M.art == Kaempfer::Schuetze ? WBogen : WKeins;
	int32 Art = 0; const TCHAR* Rock = TEXT("tunika"); FLinearColor C = Stoffe[int32(W(2) * 9.99f)], C2 = Stoffe[int32(W(3) * 9.99f)]; if (bFeind) { C = Azteken[int32(W(2) * 4.99f)]; C2 = Azteken[int32(W(3) * 4.99f)]; } float Hautton = bFeind ? .42f + .30f * W(4) : FMath::Lerp(Tr.Haut0, Tr.Haut1, W(4)); if (!bFeind) { C = FMath::Lerp(C, Tr.Dorf, .62f); C2 = FMath::Lerp(C2, Tr.Borte, .7f); } float Schiene = 0;
	switch (M.art)
	{
	case Kaempfer::Keiner: if (bFrau) Rock = TEXT("gewand"); if (bFeind) { Art = bFrau ? 0 : 1; if (!bFrau) Rock = TEXT("huefttuch"); } else if (!bFrau && W(5) < .25f) Art = 1; break;
	case Kaempfer::Hoplit: case Kaempfer::Reiter: case Kaempfer::Bogen: case Kaempfer::Langbogen: case Kaempfer::Heiler: C = Tr.Kleid; C2 = Rang > 2 ? FLinearColor(.72f, .46f, .12f) : Tr.Borte; if (bNahkampf) { Art = St == 2 && Rang < 3 ? 1 : 2; Rock = St == 2 ? TEXT("huefttuch") : St == 3 ? TEXT("tunika") : TEXT("schurz"); } else if (bFernkampf) { Art = St == 2 ? 1 : 0; Rock = St == 2 ? TEXT("huefttuch") : TEXT("tunika"); Schiene = 1; C = FMath::Lerp(C, FLinearColor(.12f, .15f, .08f), St == 2 ? 0.f : .45f); } else { Rock = TEXT("gewand"); C = St == 3 ? FLinearColor(.50f, .22f, .03f) : FLinearColor(.62f, .58f, .50f); } break;
	case Kaempfer::Krieger: case Kaempfer::Schuetze: Art = 1; Rock = TEXT("huefttuch"); break;
	case Kaempfer::Jaguar: Art = 6; Rock = TEXT("huefttuch"); C = FLinearColor(.40f, .05f, .03f); break;
	case Kaempfer::Priester: Art = 7; Rock = TEXT("gewand"); C = FLinearColor(.025f, .022f, .03f); C2 = FLinearColor(.50f, .06f, .02f); break;
	case Kaempfer::Haeuptling: Art = 6; Rock = TEXT("tunika"); C = FLinearColor(.03f, .18f, .14f); C2 = FLinearColor(.60f, .36f, .06f); break;
	case Kaempfer::Ahne: Art = 4; C = FLinearColor(.1f, .2f, .3f); break;
	case Kaempfer::Waechter: Art = 3; Rock = nullptr; break; default: break;
	}
	const auto D = [&](int32 K, float X) { F.Leib->SetCustomPrimitiveDataFloat(K, X); }; D(0, Hautton); D(1, C.R); D(2, C.G); D(3, C.B); D(4, 1); D(5, float(Art)); D(6, 0); D(7, bStein ? 0.f : 1.f); D(8, Schiene); D(9, 0);
	if (!bStein)
	{
		const int32 Kopfnr = bNahkampf && St < 2 ? 10 : bFeind ? (bFrau ? 7 : 11) : bFrau ? 6 + int32(W(6) * 3.99f) : int32(W(6) * 5.99f); F.Kopf = Haenge(F, Netz(*FString::Printf(TEXT("kopf%d"), Kopfnr)), GKopf, KopfLage(*F.Bau));
		if (F.Kopf) { F.Kopf->SetCustomPrimitiveDataFloat(0, Hautton); F.Kopf->SetCustomPrimitiveDataFloat(1, bFeind ? .03f : W(7) < .08f ? .95f : FMath::Square(W(8)) * .75f); F.Kopf->SetCustomPrimitiveDataFloat(2, bGeist ? 1.f : 0.f); F.Kopf->SetCustomPrimitiveDataFloat(3, 0); }
	}
	const UMaterialInterface* T = Form::Stoff(TEXT("M_Kleid")); const auto Faerbe = [&](UStaticMeshComponent* K, const FLinearColor& A, const FLinearColor& B) { if (!K) return; const float V[14] = {A.R, A.G, A.B, 1, 0, 0, 0, 0, B.R, B.G, B.B, 1, 0, bGeist ? 1.f : 0.f}; for (int32 I = 0; I < 14; I++) K->SetCustomPrimitiveDataFloat(I, V[I]); };
	if (Rock) { const FVector B = F.Bau->R(GBecken).GetLocation(); F.Rock = Haenge(F, Netz(Rock), GBecken, FTransform(FQuat::Identity, FVector(0, B.Y + 1.5, B.Z), FVector(bFrau ? .96 : 1, bFrau ? .96 : 1, 1))); Faerbe(F.Rock, C, C2); }
	const FTransform Haupt = KopfLage(*F.Bau), Um(FQuat(FVector::UpVector, PI)); const FVector Schulter = F.Bau->R(GRuecken5).GetLocation();
	if (Rang > 1 || bGeweiht || (bNahkampf && St < 2) || M.art == Kaempfer::Haeuptling || M.art == Kaempfer::Priester) { F.Umhang = Haenge(F, Netz(TEXT("umhang")), GRuecken5, FTransform(FQuat::Identity, FVector(0, Schulter.Y - 2, F.Bau->R(GHals).GetLocation().Z - 5))); Faerbe(F.Umhang, M.art == Kaempfer::Haeuptling ? FLinearColor(.50f, .24f, .03f) : M.art == Kaempfer::Priester ? FLinearColor(.02f, .02f, .025f) : Rang == 4 ? FLinearColor(.62f, .38f, .07f) : bGeweiht ? FMath::Lerp(FLinearColor(.66f, .62f, .54f), Tr.Umhang, Rang > 1 ? .45f : .1f) : Tr.Umhang, C2); }
	const auto Kopfputz = [&](const TCHAR* N, const FLinearColor& A, const FLinearColor& B, float G = 1) { F.Schmuck = Haenge(F, Netz(N), GKopf, FTransform(FQuat::Identity, Haupt.GetLocation(), FVector(G))); Faerbe(F.Schmuck, A, B); };
	if (Sc && St == 3) { if (bNahkampf && Rang < 3 && !bFernkampf && !bGeweiht && Rang > 1) { F.Schmuck = Haenge(F, Form::Bauteil(TEXT("helm")), GKopf, Um * FTransform(FQuat::Identity, Haupt.GetLocation() + FVector(0, 0, 1.5), FVector(.92))); if (F.Schmuck) Form::Kleide(*F.Schmuck); } else Kopfputz(TEXT("strohhut"), Rang == 4 ? FLinearColor(.60f, .36f, .06f) : Rang == 3 ? FLinearColor(.05f, .045f, .05f) : FLinearColor(.50f, .36f, .15f), Tr.Borte, Sc == SchuleWeihe ? 1.12f : 1.f); }
	else if (Sc && St == 2) Kopfputz(TEXT("nemes"), Rang > 2 ? FLinearColor(.66f, .42f, .08f) : bGeweiht ? FLinearColor(.66f, .62f, .54f) : Tr.Borte, Tr.Borte);
	else if (bNahkampf) { F.Schmuck = Haenge(F, Form::Bauteil(TEXT("helm")), GKopf, Um * FTransform(FQuat::Identity, Haupt.GetLocation() + FVector(0, 0, 1.5), FVector(.92))); if (F.Schmuck) { Form::Kleide(*F.Schmuck); if (St == 1) { UStaticMeshComponent* Ho = Form::Neu(this, F.Schmuck, Netz(TEXT("hoerner"))); Ho->SetRelativeTransform(Um * FTransform(FQuat::Identity, FVector(0, 0, -1), FVector(Rang > 1 ? 1.25f : 1.05f))); F.Blech = Ho; } } }
	else if (Sc == SchuleWeihe || (bFernkampf && St == 1)) Kopfputz(TEXT("haube"), Sc == SchuleWeihe ? FLinearColor(.62f, .58f, .50f) : FLinearColor(.10f, .12f, .08f), Tr.Borte);
	if (M.art == Kaempfer::Haeuptling || M.art == Kaempfer::Jaguar || M.art == Kaempfer::Priester) { const float G = M.art == Kaempfer::Haeuptling ? .92f : .5f; F.Schmuck = Haenge(F, Form::Bauteil(TEXT("federschmuck")), GKopf, Um * FTransform(FQuat::Identity, Haupt.GetLocation() + FVector(0, 0, 4), FVector(G))); if (F.Schmuck) Form::Kleide(*F.Schmuck); }
	if ((bNahkampf && St != 3 && !(Sc & SchuleFern)) || M.art == Kaempfer::Krieger || M.art == Kaempfer::Haeuptling) { FTransform S = SchildLage(*F.Bau); S.SetScale3D(FVector(M.art == Kaempfer::Krieger ? .62 : .92)); F.Schild = Haenge(F, Form::Bauteil(TEXT("schildrund")), GUnterarmL, S); if (F.Schild) { Form::Kleide(*F.Schild); F.Schild->SetCustomPrimitiveDataFloat(1, float(M.team)); } }
	if (M.art == Kaempfer::Reiter) { F.Tier = MakeUnique<FTier>(); F.Tier->Baue(this, F.Wurzel, ETier::Pferd); F.Leib->SetRelativeLocation(FVector(-6, 0, F.Tier->Ruecken - F.Bau->R(GBecken).GetLocation().Z + 9)); }
	for (UStaticMeshComponent* K : {F.Schmuck, F.Schild}) if (K && K->GetMaterial(0) != T) K->SetCustomPrimitiveDataFloat(2, -1000);
	F.Leib->SetRelativeScale3D(FVector(F.Groesse)); F.Yaw = FMath::RadiansToDegrees(M.blick);
}
void AVolk::Nimm(FFigur& F, int32 W)
{
	if (F.Werkzeug == W || !F.Leib) return; F.Werkzeug = W; for (UStaticMeshComponent** C : {&F.Blatt, &F.Geraet}) if (*C) { (*C)->DestroyComponent(); *C = nullptr; } if (W < 0) return; const bool bLinks = W == WBogen; FTransform G = F.Bau->Griff(!bLinks); if (bLinks) G = FTransform(FVector(0, 33, 0)) * G;
	F.Geraet = Haenge(F, W == WAxt ? Netz(TEXT("axtstiel")) : Form::Bauteil(WerkzeugName[W]), bLinks ? GHandL : GHandR, G); if (!F.Geraet) return; if (W == WAxt) { F.Blatt = Form::Neu(this, F.Geraet, Netz(TEXT("axtblatt"))); F.Blatt->SetRelativeLocation(FVector(0, 0, 38)); F.Blatt->SetCustomPrimitiveDataFloat(2, -1000); } else Form::Kleide(*F.Geraet); F.Geraet->SetCustomPrimitiveDataFloat(2, -1000);
}
void AVolk::Trage(FFigur& F, int32 Art)
{
	if (F.LastArt == Art || !F.Leib) return; F.LastArt = Art; if (F.Last) { F.Last->DestroyComponent(); F.Last = nullptr; } if (Art < 0) return; const FVector S = F.Bau->R(GOberarmR).GetLocation();
	F.Last = Haenge(F, Form::Bauteil(Art == 0 ? TEXT("holzlast") : Art == 1 || Art == 3 || Art == 4 ? TEXT("erzlast") : TEXT("korb")), GRuecken5, FTransform(FRotator(0, 0, Art == 0 ? 6 : 0), S + (Art == 0 ? FVector(4, 4, 19) : FVector(2, 2, 11)), FVector(Art == 0 ? 1.15 : .95))); if (F.Last) { Form::Kleide(*F.Last); F.Last->SetCustomPrimitiveDataFloat(2, -1000); }
}
void AVolk::Entferne(FFigur& F)
{
	if (F.Tier) F.Tier->Entferne(); for (UStaticMeshComponent* C : {F.Blech, F.Arm, F.Wagen, F.Blatt, F.Geraet, F.Kopf, F.Rock, F.Umhang, F.Schild, F.Schmuck, F.Last}) if (C) C->DestroyComponent(); if (F.Leib) F.Leib->DestroyComponent(); if (F.Wurzel) F.Wurzel->DestroyComponent();
}

/** Wählt Gang und Bewegung nach dem, was die Regeln gerade sagen. */
void AVolk::Belebe(FFigur& F, float Dt, double Weit)
{
	const Goetter::Mensch& M = *F.M; const Simulation& S = Insel->Spiel(); const bool bReiter = F.Tier.IsValid(), bFrei = M.tun == Tun::Gehalten || M.tun == Tun::Flug; if (!F.Anim) return;
	static const float Gehtempo = Strecke(Film(TEXT("Geh")), 2.2f), Lauftempo = Strecke(Film(TEXT("Lauf")), 4.8f);
	// Grundbewegung
	const float V = F.Tempo / F.Groesse; UAnimSequence* Soll = Film(TEXT("Steh")); float Rate = 1; bool bRund = true; if (!M.Lebt()) { Soll = Film(*FString::Printf(TEXT("Tod%d"), M.id % 6)); bRund = false; } else if (bFrei) Soll = Film(TEXT("Fall")); else if (!bReiter && M.laeuft && V > .25f) { if (V < 2.5f) { Soll = Film(TEXT("Geh")); Rate = FMath::Clamp(V / Gehtempo, .5f, 1.7f); } else { Soll = Film(TEXT("Lauf")); Rate = FMath::Clamp(V / Lauftempo, .6f, 1.7f); } }
	if (!Soll) Soll = Film(TEXT("Steh")); if (!Soll) return;
	if (Soll != F.Gang) { const float Alt = F.Gang ? F.GangZeit / FMath::Max(.1f, F.Gang->GetPlayLength()) : 0; F.Vorher = F.Gang; F.VorherZeit = F.GangZeit; const bool bGleich = (F.Gang == Film(TEXT("Geh")) && Soll == Film(TEXT("Lauf"))) || (F.Gang == Film(TEXT("Lauf")) && Soll == Film(TEXT("Geh"))); F.GangZeit = bGleich ? Alt * Soll->GetPlayLength() : bRund ? FMath::FRand() * Soll->GetPlayLength() : 0; F.Gang = Soll; F.Misch = F.Vorher ? 0 : 1; }
	if (M.gefroren <= 0) { F.GangZeit += Dt * Rate; F.VorherZeit += Dt; } if (bRund) F.GangZeit = FMath::Fmod(F.GangZeit, Soll->GetPlayLength()); if (F.Vorher) F.VorherZeit = FMath::Fmod(F.VorherZeit, FMath::Max(.1f, F.Vorher->GetPlayLength())); F.Misch = FMath::Min(1.f, F.Misch + Dt * 5.5f);
	// Tätigkeit
	F.Seit += Dt; ETat Tat = ETat::Keine; int32 W = WKeins; float Ph = 0, GriffL = .28f; const bool bRuhig = M.Lebt() && !bFrei && !M.laeuft; const auto Schlagphase = [&](float Treffpunkt) { return FMath::Frac(Treffpunkt + F.Seit / FMath::Max(.5f, F.Dauer)); };
	W = F.Waffe;
	if (bFrei) Tat = ETat::Baumeln; else if (!M.Lebt()) { Tat = ETat::Keine; } else if (bReiter) { Tat = ETat::Reiten; Ph = M.tun == Tun::Kaempfen ? FMath::Min(1.f, F.Seit / .75f) : 1; }
	else if (M.tun == Tun::Schlafen && bRuhig) { Tat = ETat::Liegen; if (!M.Soldat()) W = WKeins; }
	else if (M.tun == Tun::Arbeiten && bRuhig)
	{
		switch (M.rolle) { case Rolle::Holz: Tat = ETat::Hacken; W = WAxt; Ph = Schlagphase(.75f); GriffL = .95f; break; case Rolle::Erz: Tat = ETat::Hauen; W = WSpitzhacke; Ph = Schlagphase(.75f); GriffL = .95f; break; case Rolle::Bau: Tat = ETat::Haemmern; W = WHammer; Ph = Schlagphase(.71f); break; case Rolle::Gebet: Tat = ETat::Beten; Ph = FMath::Frac(Zeit * .17f + M.id * .137f); break; default: Tat = ETat::Ernten; W = WSichel; Ph = FMath::Frac(Zeit * .55f + M.id * .31f); break; }
	}
	else if (M.tun == Tun::Beten && bRuhig) { Tat = ETat::Beten; Ph = FMath::Frac(Zeit * .17f + M.id * .137f); }
	else if (M.tun == Tun::Kaempfen && bRuhig)
	{
		if (W == WBogen) { Tat = ETat::Bogen; Ph = FMath::Clamp(F.Seit / FMath::Max(.6f, F.Dauer), 0.f, 1.f); GriffL = .95f; } else if (M.art == Kaempfer::Priester || M.art == Kaempfer::Heiler) { Tat = ETat::Jubeln; } else { Tat = W == WSpeer ? ETat::Stechen : ETat::Schlagen; Ph = FMath::Min(1.f, F.Seit / .75f); GriffL = .8f; }
	}
	else if (M.menge > 0 && !M.Soldat()) { Tat = ETat::Tragen; } else if (W == WSpeer || W == WKeule || W == WSchwert) { Tat = ETat::Halten; GriffL = .8f; } else if (W == WBogen) GriffL = .95f;
	if (bRuhig && (Tat == ETat::Keine || Tat == ETat::Halten || Tat == ETat::Beten || Tat == ETat::Haemmern)) for (const FFeier& Q : Feiern) if (FVector::Dist2D(Q.P, F.Pos) < Q.R + (M.id % 5)) { Tat = ETat::Jubeln; break; }
	if (bFrei && !M.Soldat()) W = WKeins; if (!M.Lebt() && M.Soldat() && S.zeit - M.gestorben > .4f) W = WKeins; Nimm(F, W); Trage(F, Tat == ETat::Tragen || (M.Lebt() && M.menge > 0 && !M.Soldat() && M.tun == Tun::Abliefern) ? int32(M.traegt) : -1);
	if (Tat != F.Tat) { F.Gewicht = FMath::Max(0.f, F.Gewicht - Dt * 7); if (F.Gewicht <= .02f || F.Tat == ETat::Keine) { F.Tat = Tat; F.Gewicht = 0; } } else F.Gewicht = Tat == ETat::Keine ? 0 : FMath::Min(1.f, F.Gewicht + Dt * 5);
	// Blick zur Hand des Gottes, wenn sie nah ist
	float BD = 0, BN = 0; const FVector Zur = Handort - (F.Pos + FVector(0, 0, 1.6)); const double Nah = Zur.Size(); if (Nah < 26 && M.Lebt() && !bFrei && (F.Tat == ETat::Keine || F.Tat == ETat::Halten || F.Tat == ETat::Tragen)) { const float A = FMath::FindDeltaAngleDegrees(F.Yaw, FMath::RadiansToDegrees(FMath::Atan2(Zur.Y, Zur.X))); if (FMath::Abs(A) < 115) { BD = FMath::Clamp(A, -72.f, 72.f); BN = FMath::Clamp(FMath::RadiansToDegrees(FMath::Atan2(Zur.Z, Zur.Size2D())), -25.f, 48.f); } }
	F.Blick = FMath::FInterpTo(F.Blick, BD, Dt, 3.5f); F.Nick = FMath::FInterpTo(F.Nick, BN, Dt, 3.5f);
	FHaltung& H = F.Anim->H; H.A = F.Gang; H.B = F.Vorher; H.ZeitA = F.GangZeit; H.ZeitB = F.VorherZeit; H.Misch = F.Misch; H.Tat = F.Tat; H.Gewicht = FMath::SmoothStep(0.f, 1.f, F.Gewicht); if (M.gefroren <= 0) { H.Phase = Tat == F.Tat ? Ph : H.Phase; H.Zeit = Zeit + M.id * 1.7f; } H.GriffR = F.Geraet && F.Werkzeug != WBogen ? .95f : F.Tat == ETat::Bogen ? .7f : .28f; H.GriffL = GriffL; H.KopfDreh = F.Blick; H.KopfNick = F.Nick;
	const float Eis = M.gefroren > 0 ? 1.f : 0.f; F.Leib->SetCustomPrimitiveDataFloat(6, Eis); if (F.Kopf) F.Kopf->SetCustomPrimitiveDataFloat(3, Eis);
	// Knie und Füße schieben den Stoff vor sich her
	if (F.Rock && Weit < 130)
	{
		const FTransform T = F.Rock->GetComponentTransform(); const auto Druck = [&](const TCHAR* N, float R) { const float Y = float(T.InverseTransformPosition(F.Leib->GetSocketLocation(N)).Y); return Y > 0 ? FMath::Max(0.f, Y + 8 - R) : FMath::Min(0.f, Y - 7 + R); };
		F.Rock->SetCustomPrimitiveDataFloat(4, Druck(TEXT("calf_l"), 17)); F.Rock->SetCustomPrimitiveDataFloat(5, Druck(TEXT("calf_r"), 17)); F.Rock->SetCustomPrimitiveDataFloat(6, Druck(TEXT("foot_l"), 24)); F.Rock->SetCustomPrimitiveDataFloat(7, Druck(TEXT("foot_r"), 24)); F.Rock->SetCustomPrimitiveDataFloat(12, Eis);
		if (F.Umhang) { const float Zug = -FMath::Min(38.f, F.Tempo * 7); for (int32 K = 4; K < 8; K++) F.Umhang->SetCustomPrimitiveDataFloat(K, Zug * (K < 6 ? .5f : 1.f)); F.Umhang->SetCustomPrimitiveDataFloat(12, Eis); }
	}
}
void AVolk::Zeige(FFigur& F, float Dt, const FVector& Kamera)
{
	const Goetter::Mensch& M = *F.M; Simulation& S = Insel->Spiel(); const bool bFrei = M.tun == Tun::Gehalten || M.tun == Tun::Flug; const float Boden = FMath::Max(-.35f, Insel->Hoehe(M.p.x, M.p.z)); const FVector Ziel(M.p.z, M.p.x, bFrei ? M.hoehe : Boden); const float Blick = FMath::RadiansToDegrees(M.blick);
	if (F.bNeu || FVector::DistSquared(Ziel, F.Pos) > 64) { F.Pos = F.Alt = Ziel; F.Yaw = Blick; F.bNeu = false; } F.Pos = FMath::Lerp(F.Pos, Ziel, M.tun == Tun::Gehalten ? 1.0 : 1 - FMath::Exp(-15.0 * Dt)); F.Yaw += FMath::FindDeltaAngleDegrees(F.Yaw, Blick) * (1 - FMath::Exp(-9 * Dt));
	const float V = Dt > 1e-4f ? float(FVector::Dist2D(F.Pos, F.Alt)) / Dt : 0; F.Alt = F.Pos; F.Tempo = FMath::FInterpTo(F.Tempo, FMath::Min(V, 12.f), Dt, 7.f); const double Weit = FVector::Dist(F.Pos, Kamera);
	if (M.takt > F.Takt + .2f && M.Lebt())
	{
		F.Seit = 0; F.Dauer = M.takt; ATon* T = Insel->Ton; AEffekte* E = Insel->Effekte; if (M.tun == Tun::Arbeiten && Weit < 160 && T && E)
		{
			const FVector Vorn = F.Pos + FRotator(0, F.Yaw, 0).RotateVector(FVector(.95, 0, .9)); if (M.rolle == Rolle::Holz) { T->Spiele(TEXT("hack"), F.Pos, .5f); for (int32 K = 0; K < 4; K++) E->Wirf(ETeil::Funke, Vorn, FMath::VRand() * 1.6 + FVector(0, 0, 1.6), FLinearColor(.05f, .035f, .02f, .9f), .05f, .7f, 1, 6); } else if (M.rolle == Rolle::Bau) { T->Spiele(TEXT("hammer"), F.Pos, .5f); E->Staub(Vorn, 1, .3f, .5f); } else if (M.rolle == Rolle::Erz) { T->Spiele(TEXT("klirr"), F.Pos, .35f); E->Glut(Vorn - FVector(0, 0, .5), 4, FLinearColor(1, .7f, .3f, 1), .1f, 2.2f, .06f, .35f); E->Staub(Vorn - FVector(0, 0, .7), 1, .3f, .5f); }
		}
	}
	F.Takt = M.takt;
	// Haltung des ganzen Körpers
	FRotator Lage(0, F.Yaw, 0); FVector P = F.Pos; const float Seit = float(S.zeit) - M.gestorben; F.Baumel += Dt * 4.2f;
	if (M.tun == Tun::Gehalten) { Lage.Pitch = FMath::Sin(F.Baumel) * 13; Lage.Roll = FMath::Cos(F.Baumel * .8f) * 11; } else if (M.tun == Tun::Flug) { Lage.Pitch = F.Baumel * 95; P.Z += .9; } else if (!M.Lebt()) { P.Z -= FMath::Clamp((Seit - 4) / 2, 0.f, 1.f) * 1.3f * F.Groesse; if (!F.Leib) Lage.Roll = 82 * FMath::Square(FMath::Clamp(Seit * 2, 0.f, 1.f)); } else if (M.tun == Tun::Schlafen && !M.laeuft && !F.Tier) { Lage.Pitch = 89; P.Z += .17; } else if (M.bann > 0) P.Z += .5f + .2f * FMath::Sin(F.Baumel);
	FTransform T(Lage, P * 100); if (M.tun == Tun::Flug) T.SetLocation(P * 100 - Lage.RotateVector(FVector(0, 0, 90))); F.Wurzel->SetWorldTransform(T);
	if (F.Leib) Belebe(F, Dt, Weit);
	if (F.Tier) { const bool bBestie = M.art == Kaempfer::Bestie; F.Tier->Setze(P * 100, Lage, bBestie ? F.Groesse : 1.04f); F.Tier->Bewege(M.gefroren > 0 ? 0 : Dt, M.Lebt() ? F.Tempo / (bBestie ? 4.5f : 2.3f) : 0, M.tun == Tun::Kaempfen && F.Seit < .8f ? 1 : 0, M.Lebt() ? 0 : 1); }
	if (F.Arm) { const float W = FMath::Clamp(1 - F.Seit * .9f, 0.f, 1.f); F.Arm->SetRelativeRotation(FRotator(0, 0, 70 * W)); }
	const bool bNah = Weit < 170; if (bNah != F.bNah) { F.bNah = bNah; for (UStaticMeshComponent* C : {F.Schild, F.Last, F.Umhang}) if (C) C->SetCastShadow(bNah); }
}

/** Die Kreatur, Hirsche im Wald und Möwen über der Küste. */
void AVolk::Tiere(float Dt, const FVector& Kamera)
{
	Simulation& S = Insel->Spiel(); const Goetter::Kreatur& K = S.kreatur; if (KreaturArt != K.art) { static const ETier Koerper[] = {ETier::Wolf, ETier::Loewe, ETier::Baer, ETier::Hirsch, ETier::Stier, ETier::Eber, ETier::Panther, ETier::Drache}; KreaturArt = K.art; Kreatur.Entferne(); Kreatur.Baue(this, RootComponent, Koerper[FMath::Clamp(K.art, 0, 7)]); }
	const FVector Ziel(K.p.z, K.p.x, FMath::Max(-.3f, Insel->Hoehe(K.p.x, K.p.z))), Alt = Wolf; if (Wolf.IsZero()) Wolf = Ziel; Wolf = FMath::Lerp(Wolf, Ziel, 1 - FMath::Exp(-9.0 * Dt)); WolfDreh += FMath::FindDeltaAngleDegrees(WolfDreh, FMath::RadiansToDegrees(K.blick)) * (1 - FMath::Exp(-7 * Dt)); const float Gr = 1.55f * (1 + K.groesse * 1.05f);
	WolfTempo = FMath::FInterpTo(WolfTempo, Alt.IsZero() || Dt < 1e-4f ? 0 : float(FVector::Dist2D(Wolf, Alt)) / Dt, Dt, 6.f); const auto Blick = [](const FVector& P, float Dreh, const FVector& Hin) { return FMath::Clamp(FMath::FindDeltaAngleDegrees(Dreh, FMath::RadiansToDegrees(FMath::Atan2(Hin.Y - P.Y, Hin.X - P.X))), -65.f, 65.f); };
	// Neigung am Hang
	const FVector Vor = FRotator(0, WolfDreh, 0).Vector(); const float Hang = FMath::RadiansToDegrees(FMath::Atan2(Insel->Hoehe(Wolf.Y + Vor.Y * Gr, Wolf.X + Vor.X * Gr) - Insel->Hoehe(Wolf.Y - Vor.Y * Gr, Wolf.X - Vor.X * Gr), 2 * Gr)); const bool bHand = FVector::Dist(Handort, Wolf) < 30; const bool bSchlaf = K.tut.find("schl") != std::string::npos;
	Kreatur.Setze(Wolf * 100, FRotator(FMath::Clamp(Hang, -30.f, 30.f), WolfDreh, 0), Gr); Kreatur.Bewege(Dt, WolfTempo / (Gr * 1.25f), K.kaempft ? 1 : 0, bSchlaf ? 1 : 0, bHand ? Blick(Wolf, WolfDreh, Handort) : 0, bHand ? 14 : 0); Kreatur.Werte(0, FMath::Clamp(S.gesinnung / 100, -1.f, 1.f));
	for (auto& Q : Herde)
	{
		FWild& W = *Q; const FVector P(W.P.Y, W.P.X, Insel->Hoehe(W.P.X, W.P.Y)); const double Weit = FVector::Dist(P, Kamera); W.T.Zeige(Weit < 420); if (Weit > 520) continue; W.Ruhe -= Dt;
		FVector2D Angst(0, 0); const auto Scheu = [&](const FVector& Vor, double R) { const FVector D = P - Vor; const double L = D.Size2D(); if (L < R && FMath::Abs(D.Z) < 30) Angst += FVector2D(D.Y, D.X) / FMath::Max(.5, L) * (1 - L / R); }; Scheu(Handort, 20); Scheu(Wolf, 32); if ((GFrameCounter + uint64(W.Heim.X)) % 8 == 0 || W.bFlucht) for (const Goetter::Mensch* M : S.leute) if (M->Lebt()) Scheu(FVector(M->p.z, M->p.x, P.Z), 15);
		if (!Angst.IsNearlyZero(.02)) { W.Ziel = W.P + Angst.GetSafeNormal() * 34; W.bFlucht = true; W.Ruhe = 3; } else if (W.Ruhe <= 0) { W.bFlucht = false; W.Ruhe = FMath::FRandRange(5.f, 16.f); if (FMath::FRand() < .6f) W.Ziel = W.Heim + FVector2D(FMath::FRandRange(-22.f, 22.f), FMath::FRandRange(-22.f, 22.f)); }
		const FVector2D Hin = W.Ziel - W.P; const bool bGeht = Hin.Size() > 1.5; const float Soll = !bGeht ? 0 : W.bFlucht ? 9.5f : 1.3f; W.Tempo = FMath::FInterpTo(W.Tempo, Soll, Dt, 3.f); if (bGeht) W.Dreh += FMath::FindDeltaAngleDegrees(W.Dreh, FMath::RadiansToDegrees(float(FMath::Atan2(Hin.X, Hin.Y)))) * (1 - FMath::Exp(-(W.bFlucht ? 6 : 2) * Dt));
		const float R = FMath::DegreesToRadians(W.Dreh); const FVector2D Neu = W.P + FVector2D(FMath::Sin(R), FMath::Cos(R)) * (W.Tempo * Dt); if (Insel->Karte().Begehbar({float(Neu.X), float(Neu.Y)})) W.P = Neu; else W.Ziel = W.Heim; W.T.Setze(P * 100, FRotator(0, W.Dreh, 0), 1); W.T.Bewege(Dt, W.Tempo / 1.5f, 0, 0, 0, bGeht ? 0 : -62 * FMath::SmoothStep(-.2f, .3f, FMath::Sin(Zeit * .22f + float(W.Heim.Y))));
	}
	const float Sturm = FMath::Max3(S.Nacht() * 1.2f, S.wetter == Wetter::Gewitter ? 1.f : 0.f, S.schneefall); for (auto& Q : Voegel)
	{
		FVogel& W = *Q; W.W += Dt * W.Tempo / W.R; const float R = W.R * (1 + .25f * FMath::Sin(W.W * 2.3f)); const FVector P = W.Mitte + FVector(FMath::Cos(W.W) * R, FMath::Sin(W.W) * R, W.Hoch + 5 * FMath::Sin(W.W * 3.1f)), N = W.Mitte + FVector(FMath::Cos(W.W + .02f) * R, FMath::Sin(W.W + .02f) * R, W.Hoch + 5 * FMath::Sin((W.W + .02f) * 3.1f));
		W.T.Zeige(Sturm < .8f && FVector::Dist(P, Kamera) < 600); W.T.Setze(P * 100, FRotator((N - P).Rotation().Pitch, (N - P).Rotation().Yaw, 17), 1.9f); W.T.Bewege(Dt, 1);
	}
}
void AVolk::Beginne(AInsel& I)
{
	Insel = &I; Lade(); Simulation& S = I.Spiel(); FRandomStream R(77);
	const auto Hirsch = [&](float X, float Z) { if (!I.Karte().Begehbar({X, Z}) || I.Hoehe(X, Z) < 2) return; TUniquePtr<FWild> W = MakeUnique<FWild>(); W->T.Baue(this, RootComponent, ETier::Hirsch); W->P = W->Ziel = W->Heim = FVector2D(X, Z); W->Dreh = R.FRandRange(0, 360); Herde.Add(MoveTemp(W)); };
	for (const Goetter::Ort& O : S.orte) if (O.art == OrtArt::Wildgrund) for (int32 K = 0; K < 4; K++) Hirsch(O.p.x + R.FRandRange(-16, 16), O.p.z + R.FRandRange(-16, 16));
	for (int32 V = 0; V < 900 && Herde.Num() < 26; V++) { const float X = R.FRandRange(-480, 480), Z = R.FRandRange(-480, 480); const Goetter::Boden B = I.Art(X, Z); if (B.wald < .25f || B.wald > .7f || Goetter::Abstand({X, Z}, S.welt.start) < 70) continue; for (int32 K = 0; K < 3; K++) Hirsch(X + R.FRandRange(-8, 8), Z + R.FRandRange(-8, 8)); }
	for (int32 K = 0; K < 15; K++) { TUniquePtr<FVogel> W = MakeUnique<FVogel>(); W->T.Baue(this, RootComponent, ETier::Moewe); float X = 0, Z = 0; for (int32 V = 0; V < 300; V++) { X = R.FRandRange(-560, 560); Z = R.FRandRange(-560, 560); const float H = I.Hoehe(X, Z); if (H > -2.5f && H < .8f && (K > 7 || Goetter::Abstand({X, Z}, S.welt.start) < 260)) break; } if (K < 3) { X = S.welt.start.x + 20; Z = S.welt.start.z; } W->Mitte = FVector(Z, X, 0); W->R = R.FRandRange(18, 46); W->W = R.FRandRange(0, 6); W->Hoch = R.FRandRange(16, 38); W->Tempo = R.FRandRange(7, 11); Voegel.Add(MoveTemp(W)); }
	UE_LOG(LogTemp, Display, TEXT("Volk: %d Hirsche, %d Moewen, %d Bewegungen"), Herde.Num(), Voegel.Num(), Filme.Num());
}
void AVolk::Tick(float Dt)
{
	Super::Tick(Dt); const APlayerController* C = GetWorld()->GetFirstPlayerController(); if (!Insel || !C || !C->PlayerCameraManager) return; const AInsel::FMess Me(Insel->Mess[3]); Dt *= Insel->bLaeuft ? Insel->Tempo : 1; Zeit += Dt; const FVector K = C->PlayerCameraManager->GetCameraLocation() * .01; Simulation& S = Insel->Spiel(); for (int32 I = Feiern.Num() - 1; I >= 0; I--) if ((Feiern[I].Rest -= Dt) <= 0) Feiern.RemoveAtSwap(I);
	if (StammArt != S.stamm) { StammArt = S.stamm; for (auto& P : Da) Entferne(*P.Value); Da.Empty(); } // anderes Volk, andere Trachten
	TSet<int32> Hier; int32 Neu = 0; const bool bHaus = S.Wohnraum() > 10; if (Mann) for (const Goetter::Mensch* M : S.leute)
	{
		const double Weit = FVector::Dist(FVector(M->p.z, M->p.x, M->hoehe), K); const bool bDrin = M->tun == Tun::Schlafen && M->team == 0 && bHaus && !M->posten; if (bDrin || M->drin || (Weit > 480 && M->tun != Tun::Gehalten)) continue; TUniquePtr<FFigur>* F = Da.Find(M->id); if (F && ((*F)->Art != M->art || (*F)->Schulen != M->schulen)) { Entferne(**F); Da.Remove(M->id); F = nullptr; }
		if (!F) { if (Neu++ > 6) continue; TUniquePtr<FFigur> X = MakeUnique<FFigur>(); X->M = M; X->Schulen = M->schulen; Mensch(*X); F = &Da.Add(M->id, MoveTemp(X)); } Hier.Add(M->id); Zeige(**F, Dt, K);
	}
	for (auto I = Da.CreateIterator(); I; ++I) if (!Hier.Contains(I.Key())) { Entferne(*I.Value()); I.RemoveCurrent(); }
	Tiere(Dt, K);
	// Glühwürmchen in warmen Nächten
	if (Insel->Effekte && S.Nacht() > .6f && S.regen < .1f && S.schnee < .1f && FMath::FRand() < Dt * 16) { const FVector P = K + FVector(FMath::FRandRange(-40.f, 40.f), FMath::FRandRange(-40.f, 40.f), 0); const float H = Insel->Hoehe(P.Y, P.X); if (H > 1.5f && H < 26 && FMath::Abs(K.Z - H) < 60) Insel->Effekte->Wirf(ETeil::Funke, FVector(P.X, P.Y, H + FMath::FRandRange(.4f, 2.2f)), FVector(FMath::FRandRange(-.4f, .4f), FMath::FRandRange(-.4f, .4f), .1), FLinearColor(.75f, 1, .25f, .9f), .045f, 3.5f); }
}
