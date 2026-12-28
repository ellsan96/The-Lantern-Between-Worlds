#include "Betweenlands.h"
#include "LanternStory.h"
#include "ClayRig.h"
#include "Things.h"
#include "LongWay.h"
#include "Folk.h"
#include "Wanderer.h"
#include "Components/AudioComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PostProcessComponent.h"
#include "Components/SkyLightComponent.h"
#include "Dom/JsonObject.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetMaterialLibrary.h"
#include "Materials/MaterialInterface.h"
#include "Materials/MaterialParameterCollection.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonSerializer.h"

ABetweenlands::ABetweenlands()
{
	PrimaryActorTick.bCanEverTick = true; RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root")); RootComponent->SetMobility(EComponentMobility::Movable);
	Sun = CreateDefaultSubobject<UDirectionalLightComponent>(TEXT("Sun")); Sun->SetupAttachment(RootComponent); Sun->SetMobility(EComponentMobility::Movable); Sun->LightSourceAngle = 2.2f; Sun->SetAtmosphereSunLight(false);
	Sky = CreateDefaultSubobject<USkyLightComponent>(TEXT("Sky")); Sky->SetupAttachment(RootComponent); Sky->SetMobility(EComponentMobility::Movable); Sky->bRealTimeCapture = true; Sky->bLowerHemisphereIsBlack = false;
	Fog = CreateDefaultSubobject<UExponentialHeightFogComponent>(TEXT("Fog")); Fog->SetupAttachment(RootComponent); Post = CreateDefaultSubobject<UPostProcessComponent>(TEXT("Post")); Post->SetupAttachment(RootComponent); Post->bUnbound = true;
	Dome = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Dome")); Dome->SetupAttachment(RootComponent); Dome->SetCollisionEnabled(ECollisionEnabled::NoCollision); Dome->SetCastShadow(false);
}
ABetweenlands* ABetweenlands::Get(const UObject* W) { for (TActorIterator<ABetweenlands> It(W->GetWorld()); It; ++It) return *It; return nullptr; }
ULanternStory* ABetweenlands::St() const { return ULanternStory::Get(this); }
void ABetweenlands::BeginPlay()
{
	Super::BeginPlay(); Mpc = LoadObject<UMaterialParameterCollection>(nullptr, TEXT("/Game/Materials/MPC_World.MPC_World"));
	Dome->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Sphere.Sphere"))); Dome->SetMaterial(0, LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Materials/M_Sky.M_Sky"))); Dome->SetWorldScale3D(FVector(1500));
	Fog->SetFogHeightFalloff(.06f); Fog->SetWorldLocation(FVector(0, 0, -600)); Fog->SetFogMaxOpacity(.92f); Fog->SetStartDistance(1200); Fog->SetFogCutoffDistance(60000);
	FPostProcessSettings& P = Post->Settings;
#define PP(N, V) P.bOverride_##N = true; P.N = V;
	PP(AutoExposureMethod, AEM_Manual) PP(AutoExposureApplyPhysicalCameraExposure, false) PP(AutoExposureBias, 0.f) PP(BloomIntensity, .55f) PP(VignetteIntensity, .28f) PP(AmbientOcclusionIntensity, .55f) PP(AmbientOcclusionRadius, 60.f) PP(FilmGrainIntensity, .04f) PP(ColorSaturation, FVector4(1.06, 1.06, 1.06, 1)) PP(DepthOfFieldFstop, 5.6f)
#undef PP
	SetOut(); St()->Spot(TEXT("heart"), SoreAt); St()->OnCommand.AddUObject(this, &ABetweenlands::OnCommand);
	for (int32 i = 0; i < 2; ++i) { UAudioComponent* A = NewObject<UAudioComponent>(this); A->bAutoActivate = false; A->bAllowSpatialization = false; A->RegisterComponent(); Music.Add(A); }
	for (const TCHAR* N : { TEXT("Wind"), TEXT("Water"), TEXT("Crickets"), TEXT("Birds"), TEXT("HollowAir"), TEXT("Glide") }) { UAudioComponent* A = NewObject<UAudioComponent>(this); A->bAutoActivate = false; A->bAllowSpatialization = false; A->SetSound(Clay::Sound(N)); A->SetVolumeMultiplier(.001f); A->RegisterComponent(); A->Play(); Air.Add(N, A); }
	ApplySound(); UpdateStory(); SoreR = SoreGoal; HollowAll = HollowGoal; SkyTick(0);
}
/** Reads what Blender placed and puts it out as instances, then wakes everything that can be touched or talked to. */
void ABetweenlands::SetOut()
{
	FString J; TSharedPtr<FJsonObject> O; FFileHelper::LoadFileToString(J, *(FPaths::ProjectContentDir() / TEXT("Data/layout.json"))); if (!FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(J), O) || !O) return; auto At = [](const TArray<TSharedPtr<FJsonValue>>& A) { return FVector(A[0]->AsNumber(), -A[1]->AsNumber(), A[2]->AsNumber()) * 100; };
	auto Single = [&](const TCHAR* N) { UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(this); C->SetStaticMesh(Clay::Mesh(N)); C->SetupAttachment(RootComponent); C->SetCollisionProfileName(TEXT("BlockAll")); C->RegisterComponent(); return C; }; { UStaticMeshComponent* Gr = Single(TEXT("Terrain")); Gr->ComponentTags.Add(TEXT("Floor")); Gr->SetScalarParameterValueOnMaterials(TEXT("Bump"), .2f); Gr->SetScalarParameterValueOnMaterials(TEXT("Tile"), 1.5f); } UStaticMeshComponent* Wt = Single(TEXT("Stream")); Wt->SetCollisionEnabled(ECollisionEnabled::NoCollision); Wt->SetCastShadow(false);
	static const TSet<FString> Soft = { TEXT("Grass0"), TEXT("Grass1"), TEXT("GrassWood"), TEXT("Reed"), TEXT("Flower0"), TEXT("Flower1"), TEXT("Flower2"), TEXT("Pebbles"), TEXT("Shroom2"), TEXT("Bunting"), TEXT("Cloud0"), TEXT("Isle"), TEXT("Bush"), TEXT("BigTulip"), TEXT("BigDaisy"), TEXT("BigBell"), TEXT("FlowerPot"), TEXT("Bell"), TEXT("HollowToy") }; static const TSet<FString> Small = { TEXT("Grass0"), TEXT("Grass1"), TEXT("GrassWood"), TEXT("Flower0"), TEXT("Flower1"), TEXT("Flower2"), TEXT("Pebbles") };
	for (const auto& K : O->GetObjectField(TEXT("props"))->Values)
	{
		const FString Name(*K.Key); const auto& L = K.Value->AsArray(); if (Name == TEXT("Blades")) { const auto& A = L[0]->AsArray(); Blades = Single(TEXT("Blades")); Blades->SetMobility(EComponentMobility::Movable); Blades->SetCollisionEnabled(ECollisionEnabled::NoCollision); Blades->SetWorldTransform(FTransform(FRotator(0, -A[3]->AsNumber(), 0), At(A), FVector(A[4]->AsNumber()))); continue; }
		UStaticMesh* M = Clay::Mesh(Name); if (!M) { UE_LOG(LogTemp, Error, TEXT("no model called %s"), *Name); continue; }
		UInstancedStaticMeshComponent* C = NewObject<UInstancedStaticMeshComponent>(this); C->SetStaticMesh(M); C->SetupAttachment(RootComponent); const bool bSoft = Soft.Contains(Name), bSmall = Small.Contains(Name); if (bSoft) C->SetCollisionEnabled(ECollisionEnabled::NoCollision); else C->SetCollisionProfileName(TEXT("BlockAll"));
		static const TSet<FString> Floors = { TEXT("Nook"), TEXT("Bridge"), TEXT("Islet"), TEXT("Mesa"), TEXT("Sanctuary") }; if (Floors.Contains(Name)) C->ComponentTags.Add(TEXT("Floor")); if (Name == TEXT("MossWall")) C->ComponentTags.Add(TEXT("Climb")); if (bSmall) { C->SetCastShadow(false); C->bAffectDistanceFieldLighting = false; C->bAffectDynamicIndirectLighting = false; C->SetCullDistances(5500, 7500); C->WorldPositionOffsetDisableDistance = 3500; } else C->WorldPositionOffsetDisableDistance = 9000; if (Name == TEXT("Cloud0")) C->SetCastShadow(false);
		TArray<FTransform> X; X.Reserve(L.Num()); for (const auto& V : L) { const auto& A = V->AsArray(); X.Add(FTransform(FRotator(0, -A[3]->AsNumber(), 0), At(A), FVector(A[4]->AsNumber()))); } C->RegisterComponent(); C->AddInstances(X, false, true); Instances += X.Num(); if (Name == TEXT("Bridge")) BridgeC = C;
	}
	TMap<FString, int32> Ix; for (const auto& K : O->GetObjectField(TEXT("nodes"))->Values) { const auto& A = K.Value->AsArray(); FVector P(A[0]->AsNumber() * 100, -A[1]->AsNumber() * 100, 1500); Clay::Ground(GetWorld(), P, 2500, 6000); Ix.Add(FString(*K.Key), NodeP.Add(P)); } NodeTo.SetNum(NodeP.Num()); for (const auto& E : O->GetArrayField(TEXT("edges"))) { const auto& A = E->AsArray(); const int32 a = Ix[A[0]->AsString()], b = Ix[A[1]->AsString()]; NodeTo[a].Add(b); NodeTo[b].Add(a); }
	auto Put = [&](EThing Kd, FName Id, const FVector& P, float Yaw = 0, const FString& M = FString(), float S = 1) { AThing* T = GetWorld()->SpawnActorDeferred<AThing>(AThing::StaticClass(), FTransform(FRotator(0, Yaw, 0), P, FVector(S)), this, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn); T->Kind = Kd; T->Id = Id; T->Model = M; T->Lands = this; T->FinishSpawning(FTransform(FRotator(0, Yaw, 0), P, FVector(S))); Things.Add(T); return T; };
	int32 n = 0; TMap<FString, int32> Cnt; for (const auto& V : O->GetArrayField(TEXT("items"))) { const auto& A = V->AsArray(); const FString M = A[0]->AsString(); Put(EThing::Pickup, FName(*FString::Printf(TEXT("pick.%d"), n++)), FVector(A[1]->AsNumber(), -A[2]->AsNumber(), A[3]->AsNumber()) * 100, n * 70, M, 1.3f); ++Cnt.FindOrAdd(M.ToLower().Replace(TEXT("_"), TEXT(""))); } for (const auto& C : Cnt) if (!St()->S->Vars.Contains(FName(*(TEXT("world.") + C.Key)))) St()->S->Vars.Add(FName(*(TEXT("world.") + C.Key)), C.Value);
	n = 0; for (const auto& V : O->GetArrayField(TEXT("buds"))) Put(EThing::Bud, FName(*FString::Printf(TEXT("bud.%d"), n++)), At(V->AsArray()), n * 40, TEXT("GlowBud"), 1.15f);
	auto Sp = [&](const FString& N, EThing Kd, const FString& M = FString(), float S = 1, float Up = 0) -> AThing* { FVector P; float Y; if (!St()->Spot(FName(*N), P, &Y)) return nullptr; return Put(Kd, FName(*N), P + FVector(0, 0, Up), Y, M, S); };
	for (int32 i = 0; i < 12; ++i) Sp(FString::Printf(TEXT("lamp%d"), i), EThing::Lamp); for (int32 i = 0; i < 4; ++i) Sp(FString::Printf(TEXT("stone%d"), i), EThing::Stone, FString::Printf(TEXT("Stone%d"), i)); for (int32 i = 0; i < 3; ++i) Sp(FString::Printf(TEXT("vane%d"), i), EThing::Vane, TEXT("Vane"), 1.2f); for (int32 i = 0; i < 9; ++i) Sp(FString::Printf(TEXT("step%d"), i), EThing::Step, TEXT("ShroomStep"), 1.05f);
	const TCHAR* Mem[] = { TEXT("mem_bell"), TEXT("mem_mesa"), TEXT("mem_canopy"), TEXT("mem_islet"), TEXT("stones"), TEXT("heart") }; for (int32 i = 0; i < 6; ++i) if (AThing* T = Sp(Mem[i], EThing::Memory, TEXT("Memory"), 1.25f, i == 5 ? 330 : 95)) { T->Id = FName(*FString::Printf(TEXT("frag.%d"), i + 1)); T->Number = i + 1; }
	Sp(TEXT("spark"), EThing::Spark, TEXT("Lantern"), 2.2f, 95); Sp(TEXT("bed"), EThing::Bed); Sp(TEXT("mural"), EThing::Mural); Sp(TEXT("heart"), EThing::Heart, TEXT("HeartLamp"), 1); Sp(TEXT("clapper"), EThing::Clapper, TEXT("Felt_"), 1.1f, 6); Sp(TEXT("updraft"), EThing::Updraft); Sp(TEXT("hearth"), EThing::Hearth); for (int32 i = 0; i < 4; ++i) Sp(FString::Printf(TEXT("decor%d"), i), EThing::Decor); Sp(TEXT("shelf"), EThing::Wardrobe); Sp(TEXT("sanctuary"), EThing::Ember, TEXT("Ember"), 1.6f, 205); { FVector P(860, -720, 0); Clay::Ground(GetWorld(), P, 1500); Put(EThing::Stall, TEXT("stall"), P); }
	for (FName Id : St()->PeopleOrder) { AFolk* F = GetWorld()->SpawnActorDeferred<AFolk>(AFolk::StaticClass(), FTransform::Identity, this, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn); F->Id = Id; F->Lands = this; F->FinishSpawning(FTransform::Identity); People.Add(F); }
	auto Beast = [&](const TCHAR* K, const TCHAR* Where, int32 Num, float R) { FVector C; if (!St()->Spot(Where, C)) return; for (int32 i = 0; i < Num; ++i) { const float A = i * 2.4f, Q = R * FMath::Sqrt((i + .5f) / Num); FVector P = C + FVector(FMath::Cos(A) * Q, FMath::Sin(A) * Q, 0); Clay::Ground(GetWorld(), P, 1200); ABeast* B = GetWorld()->SpawnActorDeferred<ABeast>(ABeast::StaticClass(), FTransform(FRotator(0, i * 97, 0), P), this, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn); B->Kind = K; B->Home = C; B->Range = R; B->Lands = this; B->FinishSpawning(FTransform(FRotator(0, i * 97, 0), P)); Beasts.Add(B); } };
	Beast(TEXT("Lop"), TEXT("pasture"), 5, 1100); Beast(TEXT("Lop"), TEXT("orchard"), 2, 900); Beast(TEXT("Moth"), TEXT("mothhome"), 9, 1900); Beast(TEXT("Moth"), TEXT("start"), 2, 700); Beast(TEXT("Crab"), TEXT("pond"), 4, 500); Beast(TEXT("Puff"), TEXT("mem_bell"), 1, 500); Beast(TEXT("Puff"), TEXT("overlook"), 2, 900); Beast(TEXT("Ringlet"), TEXT("pond"), 5, 900); Beast(TEXT("Seed"), TEXT("mill"), 3, 1100);
	{ FVector P; St()->Spot(TEXT("seedling"), P); ABeast* B = GetWorld()->SpawnActorDeferred<ABeast>(ABeast::StaticClass(), FTransform(P), this, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn); B->Kind = TEXT("Seed"); B->Id = TEXT("tumble"); B->Home = P; B->Range = 260; B->Lands = this; B->FinishSpawning(FTransform(P)); Beasts.Add(B); }
	{ FVector P; St()->Spot(TEXT("pasture"), P); ABeast* B = GetWorld()->SpawnActorDeferred<ABeast>(ABeast::StaticClass(), FTransform(P), this, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn); B->Kind = TEXT("Lop"); B->Id = TEXT("button"); B->Home = P; B->Range = 500; B->Lands = this; B->FinishSpawning(FTransform(P)); Beasts.Add(B); }
	{ FVector P; St()->Spot(TEXT("gnarl"), P); Listener = GetWorld()->SpawnActorDeferred<AListener>(AListener::StaticClass(), FTransform(P), this, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn); Listener->Lands = this; Listener->FinishSpawning(FTransform(P)); }
	auto Many = [&](const TCHAR* N, int32 Num) { UInstancedStaticMeshComponent* C = NewObject<UInstancedStaticMeshComponent>(this); C->SetStaticMesh(Clay::Mesh(N)); C->SetMobility(EComponentMobility::Movable); C->SetupAttachment(RootComponent); C->SetCollisionEnabled(ECollisionEnabled::NoCollision); C->SetCastShadow(false); C->bAffectDynamicIndirectLighting = false; C->RegisterComponent(); TArray<FTransform> X; X.Init(FTransform(FQuat::Identity, FVector(0, 0, -20000), FVector(.01f)), Num); C->AddInstances(X, false, true); return C; };
	BitsI = Many(TEXT("Dot"), 220); Bits.SetNum(220); for (const TCHAR* N : { TEXT("Drop"), TEXT("PetalBit"), TEXT("Ash") }) WeatherI.Add(N, Many(N, 260)); WeatherI.Add(TEXT("Dot"), Many(TEXT("Dot"), 260)); Fall.SetNum(260); for (FVector& F : Fall) F = FVector(FMath::FRandRange(-1400.f, 1400.f), FMath::FRandRange(-1400.f, 1400.f), FMath::FRandRange(-300.f, 900.f));
	RingC = Single(TEXT("Halo")); RingC->SetMobility(EComponentMobility::Movable); RingC->SetCollisionEnabled(ECollisionEnabled::NoCollision); RingC->SetCastShadow(false); RingC->SetVisibility(false);
	Way = GetWorld()->SpawnActorDeferred<ALongWay>(ALongWay::StaticClass(), FTransform::Identity, this, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn); Way->Lands = this; Way->FinishSpawning(FTransform::Identity);
}
AFolk* ABetweenlands::Folk(FName Id) const { for (AFolk* F : People) if (F->Id == Id) return F; return nullptr; }
AThing* ABetweenlands::Thing(FName Id) const { for (AThing* T : Things) if (T && T->Id == Id) return T; return nullptr; }
FName ABetweenlands::Region(const FVector& P) const { const FVector2D Q(P.X / 100, -P.Y / 100); if (Q.Size() < 31) return TEXT("village"); if (FVector2D::Distance(Q, FVector2D(98, 78)) < 32) return TEXT("sore"); if (FVector2D::Distance(Q, FVector2D(-100, 24)) < 46) return TEXT("woods"); if (FVector2D::Distance(Q, FVector2D(0, 132)) < 26) return TEXT("sanctuary"); return TEXT("meadow"); }
float ABetweenlands::Corruption(const FVector& P) const { return FMath::Max(HollowAll, FMath::Clamp((SoreR - FVector::Dist2D(P, SoreAt)) / 350, 0.f, 1.f)); }
void ABetweenlands::Burst(const FVector& At, int32 N, float Sp, bool bUp) { for (FBit& B : Bits) { if (N <= 0) break; if (B.Life > 0) continue; B.P = At; B.V = FMath::VRand() * Sp * FMath::FRandRange(.4f, 1.f); if (bUp) B.V.Z = FMath::Abs(B.V.Z) + Sp * .5f; B.Life = B.Long = FMath::FRandRange(.6f, 1.5f); B.Size = FMath::FRandRange(.5f, 1.3f); --N; } }
void ABetweenlands::Ring(const FVector& At, float R) { RingAt = At; RingR = R; RingAge = 0; }
bool ABetweenlands::Path(const FVector& A, const FVector& B, TArray<FVector>& Out) const
{
	Out.Reset(); auto Near = [&](const FVector& P) { int32 k = 0; for (int32 i = 1; i < NodeP.Num(); ++i) if (FVector::DistSquared2D(P, NodeP[i]) < FVector::DistSquared2D(P, NodeP[k])) k = i; return k; }; if (NodeP.IsEmpty() || FVector::Dist2D(A, B) < 700) { Out.Add(B); return true; }
	const int32 s = Near(A), e = Near(B); TArray<float> D; D.Init(1e9f, NodeP.Num()); TArray<int32> Fr; Fr.Init(-1, NodeP.Num()); TArray<bool> Dn; Dn.Init(false, NodeP.Num()); D[s] = 0; for (int32 k = 0; k < NodeP.Num(); ++k) { int32 u = -1; for (int32 i = 0; i < NodeP.Num(); ++i) if (!Dn[i] && (u < 0 || D[i] < D[u])) u = i; if (u < 0 || D[u] > 1e8f) break; Dn[u] = true; for (int32 v : NodeTo[u]) { const float Q = D[u] + FVector::Dist2D(NodeP[u], NodeP[v]); if (Q < D[v]) { D[v] = Q; Fr[v] = u; } } }
	TArray<FVector> R; for (int32 k = e; k >= 0; k = Fr[k]) R.Add(NodeP[k]); for (int32 i = R.Num() - 1; i >= 0; --i) Out.Add(R[i]); if (Out.Num() > 1 && FVector::Dist2D(A, Out[1]) < FVector::Dist2D(Out[0], Out[1])) Out.RemoveAt(0); Out.Add(B); return D[e] < 1e8f;
}
void ABetweenlands::UpdateStory()
{
	ULanternStory* S = St(); SoreGoal = S->V(TEXT("heart.lit")) ? 0 : S->V(TEXT("act")) >= 3 ? 3300 : 2700; HollowGoal = S->V(TEXT("fallen")) && !S->V(TEXT("restored")) ? 1 : 0; if (Way) Way->Refresh(); for (AThing* T : Things) if (T) T->Refresh(); for (AFolk* F : People) F->bPlan = true;
}
void ABetweenlands::OnCommand(const FString& C, const TArray<FString>& A)
{
	auto Arg = [&](int32 i) { return A.IsValidIndex(i) ? A[i] : FString(); };
	if (C == TEXT("sfx")) Clay::Play(this, Arg(0)); else if (C == TEXT("bigbell")) { Clay::Play(this, TEXT("BigBell"), 1); for (AFolk* F : People) F->Rig->Gesture(TEXT("listen"), 3); if (Listener) Listener->HearBell(); }
	else if (C == TEXT("go") || C == TEXT("free")) { if (AFolk* F = Folk(FName(*Arg(0)))) F->bPlan = true; } else if (C == TEXT("gesture")) { if (AFolk* F = Folk(FName(*Arg(0)))) F->Rig->Gesture(FName(*Arg(1)), 2.2f); }
	else if (C == TEXT("time")) for (AFolk* F : People) F->Place(); else if (C == TEXT("fall")) Way->Fall(); else if (C == TEXT("listener")) { if (Listener) Listener->Refresh(); }
	else if (C == TEXT("follow") || C == TEXT("stay")) { for (ABeast* B : Beasts) if (B->Id == FName(*Arg(0))) B->bFollow = C == TEXT("follow"); if (AFolk* F = Folk(FName(*Arg(0)))) F->bFollow = C == TEXT("follow"); }
	UpdateStory();
}
void ABetweenlands::Tick(float Dt)
{
	Super::Tick(Dt); Dt = FMath::Min(Dt, .1f); ULanternStory* S = St(); if (!S || !S->S) return;
	if (!bFreezeTime) { const AWanderer* Me = GetNetMode() == NM_Standalone ? Cast<AWanderer>(UGameplayStatics::GetPlayerPawn(this, 0)) : nullptr; S->S->Hour += Dt * 24 / DaySeconds * TimeScale * (Me && Me->bSitting && HollowGoal < .5f ? 18 : 1);	/* the hours pass quickly by the fire */ if (S->S->Hour >= 24) { S->S->Hour -= 24; S->NewDay(); } }
	SoreR = FMath::FInterpConstantTo(SoreR, SoreGoal, Dt, 420); HollowAll = FMath::FInterpConstantTo(HollowAll, FMath::Max(HollowGoal, HollowPush), Dt, .16f); SkyTick(Dt); WeatherTick(Dt); SoundTick(Dt);
	const float T = GetWorld()->GetTimeSeconds(); if (Blades) { FRotator R = Blades->GetComponentRotation(); R.Roll = Clay::Step(T, 12) * 26 * WindNow; Blades->SetWorldRotation(R); }
	TArray<FTransform> X; X.Reserve(Bits.Num()); for (FBit& B : Bits) { if (B.Life > 0) { B.Life -= Dt; B.V *= 1 - 1.6f * Dt; B.V.Z += 22 * Dt; B.P += B.V * Dt; X.Add(FTransform(FQuat::Identity, B.P, FVector(B.Size * FMath::Sin(PI * FMath::Clamp(B.Life / B.Long, 0.f, 1.f)) + .01f))); } else X.Add(FTransform(FQuat::Identity, FVector(0, 0, -20000), FVector(.01f))); } if (BitsI) BitsI->BatchUpdateInstancesTransforms(0, X, true, true, true);
	if (RingC) { RingAge += Dt * 1.5f; RingC->SetVisibility(RingAge < 1); if (RingAge < 1) RingC->SetWorldTransform(FTransform(FQuat::Identity, RingAt + FVector(0, 0, 12), FVector(RingR / 100 * FMath::InterpEaseOut(0.f, 1.f, RingAge, 2.f), RingR / 100 * FMath::InterpEaseOut(0.f, 1.f, RingAge, 2.f), 3.5f * (1 - RingAge) + .1f))); }
}
struct FHour { float H; const TCHAR* Top; const TCHAR* Low; const TCHAR* Sun; float I, SkyI; const TCHAR* Fog; };
static const FHour Hours[] = { { 0, TEXT("22315e"), TEXT("4d5f95"), TEXT("aebfff"), 1.5f, 1.35f, TEXT("46558a") }, { 5, TEXT("33467c"), TEXT("9a87b4"), TEXT("b9b6f5"), 1.2f, 1.25f, TEXT("7d78a8") }, { 6.4f, TEXT("86a8dc"), TEXT("ffcfae"), TEXT("ffc08f"), 2.8f, 1.1f, TEXT("f2c5b8") }, { 8.5f, TEXT("5fa9e6"), TEXT("f6dfcf"), TEXT("ffe3bb"), 4.6f, 1.0f, TEXT("e6d6d6") }, { 13, TEXT("4fa6ea"), TEXT("c4e2f2"), TEXT("fff0d6"), 5.2f, 1.0f, TEXT("c9dce8") }, { 17, TEXT("6aa3e0"), TEXT("f8d6b4"), TEXT("ffd49c"), 4.4f, 1.0f, TEXT("f7dcc4") }, { 19.3f, TEXT("8d86c9"), TEXT("ffb08e"), TEXT("ff9c6c"), 2.7f, 1.1f, TEXT("eca99a") }, { 20.8f, TEXT("40508f"), TEXT("a88fc0"), TEXT("b3aef0"), 1.2f, 1.25f, TEXT("7a78ab") }, { 24, TEXT("22315e"), TEXT("4d5f95"), TEXT("aebfff"), 1.5f, 1.35f, TEXT("46558a") } };
void ABetweenlands::SkyTick(float Dt)
{
	ULanternStory* S = St(); const float H = S->S->Hour; int32 i = 0; while (i < UE_ARRAY_COUNT(Hours) - 2 && Hours[i + 1].H < H) ++i; const FHour &A = Hours[i], &B = Hours[i + 1]; const float K = FMath::SmoothStep(0.f, 1.f, (H - A.H) / (B.H - A.H)); auto Mix = [K](const TCHAR* X, const TCHAR* Y) { return FMath::Lerp(Clay::Hex(X), Clay::Hex(Y), K); };
	const AWanderer* W = Cast<AWanderer>(UGameplayStatics::GetPlayerPawn(this, 0)); const float C = W ? Corruption(W->GetActorLocation()) : 0; Dark = FMath::FInterpTo(Dark, C, Dt, 1.5f); const bool bNight = H < 5.6f || H > 20.2f; const float Day = bNight ? FMath::Frac((H + 3.8f) / 9.4f) : (H - 5.6f) / 14.6f, El = FMath::Sin(PI * FMath::Clamp(Day, .04f, .96f)) * 58 + 7, Az = FMath::Lerp(-70.f, 80.f, Day) + 30; const FVector Dir = FRotator(El, Az + 90, 0).Vector();
	// Light changes a few times a minute, like lamps moved between two frames of film.
	Slow -= Dt; const FLinearColor Top = Mix(A.Top, B.Top), Low = Mix(A.Low, B.Low), Sn = Mix(A.Sun, B.Sun), Fg = FMath::Lerp(Mix(A.Fog, B.Fog), Clay::Hex(TEXT("5d4b57")), FMath::Max(HollowAll * .9f, Dark * .75f)); const float Gloom = 1 - .30f * RainNow - .35f * FogNow; const float Nt = FMath::Clamp(H < 12 ? (6.3f - H) / 1.2f : (H - 19.6f) / 1.2f, 0.f, 1.f);
	if (Slow <= 0 || Dt == 0) { Slow = .1f; Sun->SetWorldRotation((-Dir).Rotation()); Sun->SetIntensity(FMath::Lerp(A.I, B.I, K) * Gloom * (1 - .62f * HollowAll) * (1 - .3f * Dark)); Sun->SetLightColor(FMath::Lerp(Sn, FLinearColor(.75f, .68f, .62f), HollowAll * .8f)); Sky->SetIntensity(FMath::Lerp(A.SkyI, B.SkyI, K) * (1 - .35f * Dark) * (1 - .2f * RainNow)); }
	Fog->SetFogInscatteringColor(Fg * (bNight ? .55f : .8f)); Fog->SetFogDensity(.012f + .05f * FogNow + .012f * RainNow + .045f * Dark + .02f * HollowAll); Post->Settings.ColorSaturation = FVector4(1, 1, 1, 1) * FMath::Lerp(1.16f, .62f, FMath::Max(Dark * .8f, HollowAll)); Post->Settings.ColorSaturation.W = 1; Post->Settings.VignetteIntensity = .28f + .45f * Dark; Post->Settings.AutoExposureBias = -.62f + .95f * Nt;
	if (!Mpc) return; auto Sc = [&](const TCHAR* N, float V) { UKismetMaterialLibrary::SetScalarParameterValue(this, Mpc, N, V); }; auto Ve = [&](const TCHAR* N, FLinearColor V) { UKismetMaterialLibrary::SetVectorParameterValue(this, Mpc, N, V); }; const float T = GetWorld()->GetTimeSeconds();
	Sc(TEXT("StepTime"), T); Sc(TEXT("HollowAll"), HollowAll); Sc(TEXT("Night"), Nt); Sc(TEXT("GlowMul"), 1 + 1.1f * Nt); Sc(TEXT("Wind"), WindNow); Sc(TEXT("Rain"), RainNow); Ve(TEXT("SkyTop"), FMath::Lerp(Top, Fg * .8f, FogNow * .6f + RainNow * .35f)); Ve(TEXT("SkyLow"), FMath::Lerp(Low, Fg, FogNow * .7f + RainNow * .4f)); Ve(TEXT("SunDir"), FLinearColor(Dir.X, Dir.Y, Dir.Z, 0)); Ve(TEXT("SunCol"), Sn); Ve(TEXT("Sore0"), FLinearColor(SoreAt.X, SoreAt.Y, SoreAt.Z, SoreR)); if (W) { const FVector P = W->GetActorLocation(); Ve(TEXT("Player"), FLinearColor(P.X, P.Y, P.Z, W->Glow > .5f ? W->GlowRadius() : 0)); }
}
void ABetweenlands::WeatherTick(float Dt)
{
	ULanternStory* S = St(); const APlayerController* PC = GetWorld()->GetFirstPlayerController(); if (!PC || !PC->PlayerCameraManager) return; const FVector Cam = PC->PlayerCameraManager->GetCameraLocation(); FName W = S->S->Weather; if (HollowAll > .5f || Dark > .5f) W = TEXT("hollow"); auto To = [Dt](float& X, float V) { X = FMath::FInterpTo(X, V, Dt, .5f); }; To(RainNow, W == TEXT("rain")); To(FogNow, W == TEXT("fog") ? 1 : 0); To(WindNow, W == TEXT("petals") ? 1.7f : W == TEXT("rain") ? 1.4f : W == TEXT("hollow") ? .35f : 1);
	const bool bNight = S->Night(); const FName Use = W == TEXT("rain") ? TEXT("Drop") : W == TEXT("petals") ? TEXT("PetalBit") : W == TEXT("hollow") ? TEXT("Ash") : TEXT("Dot"); const float Many = W == TEXT("rain") || W == TEXT("petals") ? 1 : W == TEXT("hollow") ? .7f : W == TEXT("pollen") ? .6f : bNight ? .3f : .12f; WeatherAge += Dt; if (WeatherAge < 1 / 15.f) return; const float D = WeatherAge, T = GetWorld()->GetTimeSeconds(); WeatherAge = 0;
	for (auto& K : WeatherI) { if (K.Key != Use) { if (K.Value->IsVisible()) K.Value->SetVisibility(false); continue; } K.Value->SetVisibility(true); TArray<FTransform> X; X.Reserve(Fall.Num());
		for (int32 i = 0; i < Fall.Num(); ++i) { FVector& P = Fall[i]; const float q = i * .77f; if (Use == TEXT("Drop")) P += FVector(-60, 40, -900) * D; else if (Use == TEXT("PetalBit")) P += FVector(-150 + 60 * FMath::Sin(T + q), 90 + 50 * FMath::Cos(T * .8f + q), -75) * D; else if (Use == TEXT("Ash")) P += FVector(14 * FMath::Sin(q), 12 * FMath::Cos(q), 26 * (i % 3 ? 1 : -1)) * D; else P += FVector(26 * FMath::Sin(T * .6f + q), 26 * FMath::Cos(T * .5f + q * 1.3f), 9 * FMath::Sin(T * .9f + q * 2)) * D;
			FVector R = P - Cam; for (int32 a = 0; a < 2; ++a) R[a] = FMath::Fmod(FMath::Fmod(R[a] + 1400, 2800.f) + 2800, 2800.f) - 1400; R.Z = FMath::Fmod(FMath::Fmod(R.Z + 400, 1300.f) + 1300, 1300.f) - 400; P = Cam + R; const bool bOn = i < Fall.Num() * Many && R.SizeSquared() > 90 * 90; const float Sc = !bOn ? .001f : Use == TEXT("Dot") ? .22f + .12f * FMath::Sin(T * 2 + q) : 1; X.Add(FTransform(Use == TEXT("Drop") ? FRotator(4, 0, -4) : FRotator(FMath::Sin(T * 2 + q) * 60, q * 50, FMath::Cos(T * 1.6f + q) * 60), P, FVector(Sc))); }
		K.Value->BatchUpdateInstancesTransforms(0, X, true, true, true); }
}
void ABetweenlands::ApplySound() { Clay::EffectVolume = St()->Settings->Effects * St()->Settings->Master; Clay::VoiceVolume = St()->Settings->Voices * St()->Settings->Master; }
void ABetweenlands::SoundTick(float Dt)
{
	ULanternStory* S = St(); const AWanderer* W = Cast<AWanderer>(UGameplayStatics::GetPlayerPawn(this, 0)); if (!W) return; const FVector P = W->GetActorLocation(); const FName R = Region(P); FName Want = !MusicForce.IsNone() ? MusicForce : S->V(TEXT("restored")) ? FName(TEXT("home")) : HollowAll > .5f ? FName(TEXT("fall")) : Dark > .5f ? FName(TEXT("hollow")) : S->Night() ? FName(TEXT("night")) : R == TEXT("village") ? FName(TEXT("village")) : R == TEXT("woods") ? FName(TEXT("woods")) : R == TEXT("sanctuary") ? FName(TEXT("home")) : FName(TEXT("meadow"));
	if (Want != MusicNow && Music.Num() == 2) { MusicNow = Want; Music.Swap(0, 1); Music[1]->FadeOut(4, 0); Music[0]->Stop(); Music[0]->SetSound(Clay::Sound(TEXT("Music_") + Want.ToString())); Music[0]->FadeIn(4, 1); } const float M = S->Settings->Music * S->Settings->Master; for (UAudioComponent* A : Music) A->SetVolumeMultiplier(FMath::Max(.001f, M * .8f));
	auto Vol = [&](const TCHAR* N, float V) { if (UAudioComponent* A = Air.FindRef(N)) A->SetVolumeMultiplier(FMath::Max(.001f, FMath::FInterpTo(A->VolumeMultiplier, V * Clay::EffectVolume, Dt, 2.5f))); }; const bool N = S->Night(); float Wt = 1e9f; for (const TCHAR* X : { TEXT("pond"), TEXT("bridge"), TEXT("riverbank"), TEXT("bridge_w") }) { FVector Q; if (S->Spot(X, Q)) Wt = FMath::Min(Wt, FVector::Dist2D(P, Q)); }
	Vol(TEXT("Wind"), .35f * WindNow * (1 - Dark) + (P.Z > 1500 ? .3f : 0)); Vol(TEXT("Water"), FMath::Clamp(1 - (Wt - 300) / 1500, 0.f, 1.f) * .8f + RainNow * .6f); Vol(TEXT("Crickets"), N ? .5f * (1 - Dark) : 0); Vol(TEXT("Birds"), N ? 0 : .5f * (1 - Dark) * (1 - RainNow)); Vol(TEXT("HollowAir"), Dark); Vol(TEXT("Glide"), W->Rig->bGlide ? .8f : 0);
}
