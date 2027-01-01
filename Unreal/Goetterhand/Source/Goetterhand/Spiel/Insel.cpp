#include "Insel.h"
#include "Werkzeug.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/PostProcessComponent.h"
#include "Components/SkyAtmosphereComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/VolumetricCloudComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/CommandLine.h"

AInsel::AInsel()
{
	PrimaryActorTick.bCanEverTick = true; RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Wurzel"));
	const auto Neu = [this](auto*& Zeiger, const TCHAR* Name) { using T = std::remove_reference_t<decltype(*Zeiger)>; Zeiger = CreateDefaultSubobject<T>(Name); Zeiger->SetupAttachment(RootComponent); };
	UDirectionalLightComponent *S, *M; USkyLightComponent* H; USkyAtmosphereComponent* L; UVolumetricCloudComponent* W; UExponentialHeightFogComponent* N; UPostProcessComponent* B; UStaticMeshComponent* Me;
	Neu(S, TEXT("Sonne")); Neu(M, TEXT("Mond")); Neu(H, TEXT("Himmelslicht")); Neu(L, TEXT("Luft")); Neu(W, TEXT("Wolken")); Neu(N, TEXT("Nebel")); Neu(B, TEXT("Bild")); Neu(Me, TEXT("Meer"));
	Sonne = S; Mond = M; Himmelslicht = H; Luft = L; Wolken = W; Nebel = N; Bild = B; Meer = Me;
	for (UDirectionalLightComponent* D : {S, M}) { D->SetMobility(EComponentMobility::Movable); D->SetAtmosphereSunLight(true); D->bCastCloudShadows = true; }
	S->SetAtmosphereSunLightIndex(0); S->LightSourceAngle = .53f; S->bEnableLightShaftBloom = true; S->VolumetricScatteringIntensity = 1.4f; S->bPerPixelAtmosphereTransmittance = true;
	M->SetAtmosphereSunLightIndex(1); M->SetLightColor(FLinearColor(.58f, .70f, 1.f)); M->LightSourceAngle = .53f;
	H->SetMobility(EComponentMobility::Movable); H->bRealTimeCapture = true; H->bLowerHemisphereIsBlack = false;
	N->SetMobility(EComponentMobility::Movable); N->SetVolumetricFog(true); N->SetFogDensity(.006f); N->SetFogHeightFalloff(.08f); N->SetVolumetricFogScatteringDistribution(.55f); N->SetVolumetricFogDistance(16000);
	B->bUnbound = true; FPostProcessSettings& P = B->Settings;
	P.bOverride_AutoExposureMinBrightness = P.bOverride_AutoExposureMaxBrightness = P.bOverride_AutoExposureBias = P.bOverride_AutoExposureSpeedUp = P.bOverride_AutoExposureSpeedDown = true;
	P.AutoExposureMinBrightness = -1.5f; P.AutoExposureMaxBrightness = 14; P.AutoExposureBias = .35f; P.AutoExposureSpeedUp = 1.5f; P.AutoExposureSpeedDown = .8f;
	P.bOverride_BloomIntensity = P.bOverride_VignetteIntensity = P.bOverride_FilmGrainIntensity = P.bOverride_MotionBlurAmount = P.bOverride_ColorSaturation = P.bOverride_ColorContrast = true;
	P.BloomIntensity = .55f; P.VignetteIntensity = .28f; P.FilmGrainIntensity = .05f; P.MotionBlurAmount = .15f; P.ColorSaturation = FVector4(1, 1, 1, 1.04); P.ColorContrast = FVector4(1, 1, 1, 1.03);
	Me->SetMobility(EComponentMobility::Movable); Me->SetCollisionEnabled(ECollisionEnabled::NoCollision); Me->SetCastShadow(false);
}

void AInsel::BeginPlay()
{
	Super::BeginPlay();
	Welt = std::make_unique<Goetter::Welt>(); Gelaende = std::make_unique<Goetter::Gelaende>(*Welt); Simulation = std::make_unique<Goetter::Simulation>(*Welt);
	float Tag; if (FParse::Value(FCommandLine::Get(), TEXT("Tag="), Tag)) { Simulation->tag = Tag; Simulation->sonneHaelt = true; }
	const float Breite = 2.f * Goetter::Welt::Halb / UWerkzeug::Kacheln;
	for (int32 K = 0; K < UWerkzeug::Kacheln * UWerkzeug::Kacheln; K++)
	{
		const FString Name = FString::Printf(TEXT("SM_Gelaende_%02d"), K); UStaticMesh* Mesh = LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("/Game/Welt/%s.%s"), *Name, *Name)); if (!Mesh) continue;
		UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(this); C->SetMobility(EComponentMobility::Movable); C->SetStaticMesh(Mesh); C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		C->SetupAttachment(RootComponent); C->RegisterComponent(); C->SetWorldLocation(Ort(-Goetter::Welt::Halb + (K % UWerkzeug::Kacheln) * Breite, -Goetter::Welt::Halb + (K / UWerkzeug::Kacheln) * Breite, 0));
	}
	Meer->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Plane.Plane"))); Meer->SetWorldScale3D(FVector(16000, 16000, 1));
	if (UMaterialInterface* W = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Stoffe/M_Meer.M_Meer"))) Meer->SetMaterial(0, W);
	if (UMaterialInterface* W = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/EngineSky/VolumetricClouds/m_SimpleVolumetricCloud_Inst.m_SimpleVolumetricCloud_Inst"))) { WolkenMat = UMaterialInstanceDynamic::Create(W, this); Wolken->SetMaterial(WolkenMat); }
	Himmel();
}
void AInsel::Tick(float Dt)
{
	Super::Tick(Dt); Rest = FMath::Min(Rest + Dt, .25f); while (Rest >= .05f) { Simulation->Schritt(.05f); Rest -= .05f; }
	Himmel();
}
/** Sonne, Mond, Nebel und Himmel nach Tageszeit und Wetter. Helligkeiten in Lux, damit Nacht und Tag echt wirken. */
void AInsel::Himmel()
{
	const Goetter::Simulation& S = *Simulation; const float Stunde = (S.tag - .25f) * 360; // 0 = Sonnenaufgang im Osten
	const FRotator Lauf(-FMath::RadiansToDegrees(FMath::Asin(FMath::Sin(FMath::DegreesToRadians(Stunde)) * .86f)), 0, 0);
	const FVector Zur(.50f * FMath::Max(.2f, FMath::Abs(FMath::Sin(FMath::DegreesToRadians(Stunde)))) * -1, FMath::Cos(FMath::DegreesToRadians(Stunde)), -FMath::Tan(FMath::DegreesToRadians(Lauf.Pitch)) * 1.0f);
	const FVector ZurSonne = Zur.GetSafeNormal(); Sonne->SetWorldRotation((-ZurSonne).Rotation()); Mond->SetWorldRotation(FVector(.35, ZurSonne.Y * .8, -FMath::Max(.35, -ZurSonne.Z)).Rotation());
	const float Hoch = float(ZurSonne.Z), Truebe = FMath::Max3(S.wolken - .2f, S.regen, S.schneefall);
	Sonne->SetIntensity(FMath::SmoothStep(-.08f, .04f, Hoch) * 95000.f * (1 - .93f * FMath::Clamp(Truebe, 0.f, 1.f))); Mond->SetIntensity(FMath::SmoothStep(.02f, -.12f, Hoch) * .55f * (1 - .7f * FMath::Clamp(Truebe, 0.f, 1.f)));
	Nebel->SetFogDensity(.005f + .05f * S.nebel + .018f * S.regen + .022f * S.schneefall); Nebel->SetVolumetricFogExtinctionScale(1 + 3 * S.nebel);
}
