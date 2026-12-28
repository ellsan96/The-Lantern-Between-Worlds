#include "Things.h"
#include "LongWay.h"
#include "Betweenlands.h"
#include "ClayRig.h"
#include "Folk.h"
#include "LanternStory.h"
#include "Wanderer.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"

static const TArray<int32> Melody = { 0, 2, 1, 3, 2 };
AThing::AThing() { PrimaryActorTick.bCanEverTick = true; Body = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Body")); RootComponent = Body; Body->SetMobility(EComponentMobility::Movable); Light = CreateDefaultSubobject<UPointLightComponent>(TEXT("Light")); Light->SetupAttachment(Body); Light->SetIntensityUnits(ELightUnits::Candelas); Light->SetIntensity(0); Light->SetCastShadows(false); Light->SetLightColor(FLinearColor(1, .78f, .42f)); Light->SetAttenuationRadius(700); Light->MaxDrawDistance = 6500; Light->MaxDistanceFadeRange = 1200; Light->bUseTemperature = false; }
ULanternStory* AThing::S() const { return ULanternStory::Get(this); }
int32 AThing::Var(const TCHAR* P) const { return S()->V(FName(*(FString(P) + Id.ToString()))); }
void AThing::SetVar(int32 V, const TCHAR* P) { S()->Set(FName(*(FString(P) + Id.ToString())), V); }
FString AThing::ItemName(const FString& M) { static const TMap<FString, FString> N = { { TEXT("Shell"), TEXT("a tide shell") }, { TEXT("Berry"), TEXT("dusk berries") }, { TEXT("Wax"), TEXT("lantern wax") }, { TEXT("Felt_"), TEXT("a tuft of felt") } }; const FString* X = N.Find(M); return X ? *X : M; }
void AThing::BeginPlay()
{
	Super::BeginPlay(); Base = GetActorLocation(); Start = GetActorRotation(); if (!Model.IsEmpty()) Body->SetStaticMesh(Clay::Mesh(Model)); const bool bSolid = Kind == EThing::Stone || Kind == EThing::Step || Kind == EThing::Heart || Kind == EThing::Vane || Group == TEXT("bowl") || Group == TEXT("winch") || Group == TEXT("stone"); if (bSolid) Body->SetCollisionProfileName(TEXT("BlockAll")); else Body->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	if (Kind == EThing::Lamp) Light->SetRelativeLocation(FVector(62, 0, 195)); if (Kind == EThing::Bud) Light->SetRelativeLocation(FVector(0, 0, 100)); if (Kind == EThing::Heart) Light->SetRelativeLocation(FVector(0, 0, 260)); if (Kind == EThing::Hearth) Light->SetRelativeLocation(FVector(0, 0, 70)); if (Kind == EThing::Lamp) if (AActor* L = Lands) { (void)L; }
	Bob = FMath::FRand() * 6; Unturn(); Refresh(); if (Kind == EThing::Step) { Shown = 0; SetActorScale3D(FVector(.01f)); SetActorEnableCollision(false); }
}
bool AThing::Active() const
{
	switch (Kind) { case EThing::Pickup: return S()->S->Day >= Var(); case EThing::Memory: return !Var() && (Number == 5 ? S()->V(TEXT("stones.solved")) : Number == 6 ? S()->V(TEXT("heart.lit")) : 1); case EThing::Spark: return !S()->V(TEXT("has.light")); case EThing::Clapper: return S()->V(TEXT("quest.bell")) >= 1 && S()->V(TEXT("quest.bell")) < 100 && !S()->V(TEXT("bell.clue")); case EThing::Ember: return !S()->V(TEXT("fallen")) || S()->V(TEXT("restored")); case EThing::Gate: case EThing::Bell: return false; case EThing::Way: return Lands->Way && Lands->Way->Shown(this); default: return true; }
}
void AThing::SetOn(bool b) { SetActorHiddenInGame(!b); if (Kind == EThing::Pickup || Kind == EThing::Memory || Kind == EThing::Spark) SetActorEnableCollision(false); }
/** The tin fish start every journey looking the wrong way, each a different one. */
void AThing::Unturn() { Turn = 0; FVector T; if (Kind == EThing::Vane && S()->Spot(TEXT("mem_islet"), T)) Turn = (T - Base).Rotation().Yaw + 90 + 45 * (Id.ToString().Right(1)[0] - TEXT('0')); }
void AThing::Refresh()
{
	SetOn(Active()); if (Kind == EThing::Bud) Body->SetStaticMesh(Clay::Mesh(Var() ? TEXT("GlowBloom") : TEXT("GlowBud"))); if (Kind == EThing::Vane && S()->V(TEXT("updraft"))) { FVector T; S()->Spot(TEXT("mem_islet"), T); Turn = (T - Base).Rotation().Yaw; }
	if (Kind == EThing::Decor) { static const TCHAR* D[] = { TEXT(""), TEXT("FlowerPot"), TEXT("Stool"), TEXT("Barrel"), TEXT("Basket"), TEXT("Chime"), TEXT("Shroom2") }; const int32 V = Var(TEXT("home.")); Body->SetStaticMesh(V ? Clay::Mesh(D[V % UE_ARRAY_COUNT(D)]) : nullptr); }
}
FString AThing::Prompt() const
{
	if (!Active() || IsHidden()) return FString();
	switch (Kind)
	{
	case EThing::Pickup: return TEXT("Gather ") + ItemName(Model); case EThing::Bud: return Var() ? FString() : S()->V(TEXT("has.light")) ? FString(TEXT("Give it a little light")) : FString(); case EThing::Lamp: return Var(TEXT("off.")) ? TEXT("Light the lamp") : FString(); case EThing::Stone: return TEXT("Touch the stone"); case EThing::Vane: return S()->V(TEXT("updraft")) ? FString() : TEXT("Turn the tin fish"); case EThing::Memory: return TEXT("Listen to the memory"); case EThing::Spark: return TEXT("Pick up the lantern");
	case EThing::Bed: return TEXT("Sleep until morning"); case EThing::Mural: return TEXT("Look at the old wall"); case EThing::Heart: return S()->V(TEXT("heart.lit")) || S()->V(TEXT("act")) < 2 ? FString() : TEXT("Offer your light to the old lamp"); case EThing::Clapper: return TEXT("Look closer"); case EThing::Hearth: return TEXT("Warm your hands and rest"); case EThing::Decor: return TEXT("Change what stands here"); case EThing::Ember: return TEXT("Stand before the light"); case EThing::Stall: return TEXT("Make something"); case EThing::Wardrobe: return TEXT("Look through your clothes"); case EThing::Way: return Lands->Way->Prompt(this); default: return FString();
	}
}
void AThing::Use(AWanderer* W)
{
	ALanternController* C = Cast<ALanternController>(W->GetController()); if (!C || !Active()) return; const FVector P = GetActorLocation();
	switch (Kind)
	{
	case EThing::Pickup: { FString I = Model.ToLower(); I.RemoveFromEnd(TEXT("_")); SetVar(S()->S->Day + 3); S()->Add(FName(*(TEXT("item.") + I)), 1); Clay::Play(this, TEXT("Pick")); Lands->Burst(P + FVector(0, 0, 25), 8, 90); C->Toast(TEXT("Gathered ") + ItemName(Model)); Refresh(); break; }
	case EThing::Bud: case EThing::Lamp: W->Rig->Gesture(TEXT("offer"), 1.2f); Lit(W); break;
	case EThing::Stone: Ring(true); break;
	case EThing::Vane: { Turn += 45; Clay::PlayAt(this, TEXT("Click"), P); FVector T; S()->Spot(TEXT("mem_islet"), T); auto Right = [&](const AThing* V) { return FMath::Abs(FMath::FindDeltaAngleDegrees(V->Turn, (T - V->Base).Rotation().Yaw)) < 28; }; bool b = true; for (AThing* X : Lands->Things) if (X && X->Kind == EThing::Vane) b &= Right(X); if (Right(this)) { Clay::Play(this, TEXT("Bell2"), .4f); Lands->Burst(P + FVector(0, 0, 90), 8, 80); } if (b) { S()->Set(TEXT("updraft"), 1); Clay::Play(this, TEXT("Quest")); C->Tell({ TEXT("Three tin fish face the same way, and the hill breathes out. Beside the mill, the air begins to climb.") }); S()->Note(TEXT("The three tin fish wanted to look at the floating islet. Now warm air rises next to the mill.")); } break; }
	case EThing::Memory: SetVar(1); Clay::Play(this, TEXT("Memory")); Lands->Burst(P, 30, 150); W->Rig->Gesture(TEXT("heart"), 3); C->Tell({ S()->T(FString::Printf(TEXT("frag.%d"), Number)) }); S()->Note(TEXT("A memory that is not mine: ") + S()->T(FString::Printf(TEXT("frag.%d.short"), Number))); if (S()->V(TEXT("frags")) == 6) S()->DoText(TEXT("truth.whole=1")); Refresh(); break;
	case EThing::Spark: S()->Set(TEXT("has.light"), 1); S()->S->Light = 70; Clay::Play(this, TEXT("Spark")); Lands->Burst(P, 26, 170); W->Rig->Gesture(TEXT("cheer"), 1.6f); W->Dress(); Refresh(); C->Tell({ TEXT("The lantern is no bigger than a pear. Somebody mended its handle with red thread, twice."), FString::Printf(TEXT("Hold %s and it brightens. Tap %s and it calls out, very softly."), *C->KeyName(TEXT("Glow")), *C->KeyName(TEXT("Pulse"))) }); break;
	case EThing::Bed: { ULanternStory* St = S(); C->Fade([St, C, W]() { St->DoText(TEXT("time:7")); St->S->Light = 100; C->SaveNow(false); }, TEXT("You sleep. Somewhere, a windmill keeps count.")); break; }
	case EThing::Mural: C->Tell({ S()->V(TEXT("has.light")) && W->Glow > .4f ? S()->T(TEXT("mural.lit")) : S()->T(TEXT("mural")) }); if (W->Glow > .4f) S()->DoText(TEXT("saw.mural=1")); break;
	case EThing::Heart: if (!S()->V(TEXT("listener.calm"))) C->Toast(TEXT("Something is still listening. It will not let the light be put down here.")); else if (S()->S->Light < 40) C->Toast(TEXT("Your lantern is too tired for this. Rest by a waking flower first.")); else { S()->S->Light = 15; S()->DoText(TEXT("cine:heart,heart.lit=1,act=3,quest.sore=100")); Lands->Burst(P + FVector(0, 0, 240), 70, 420); } break;
	case EThing::Clapper: S()->DoText(TEXT("bell.clue=1")); C->Tell({ TEXT("No clapper. But something heavy was dragged through the wet sand here, by someone with very small boots."), TEXT("Caught on a reed: a curl of pink wool.") }); S()->Note(TEXT("Small boots by the river, and pink wool on a reed. Whoever took the clapper wears a scarf.")); Refresh(); break;
	case EThing::Hearth: W->Sit(!W->bSitting); if (W->bSitting) { C->SaveNow(true); } break;
	case EThing::Decor: SetVar((Var(TEXT("home.")) + 1) % 7, TEXT("home.")); if (Var(TEXT("home.")) == 5 && !S()->V(TEXT("item.chime"))) SetVar(6, TEXT("home.")); Refresh(); Clay::Play(this, TEXT("Pick"), .7f); break;
	case EThing::Ember: C->Talk(TEXT("light")); break; case EThing::Stall: C->Open(EScreen::Craft); break; case EThing::Wardrobe: C->Open(EScreen::Wardrobe); break; case EThing::Way: Lands->Way->Use(this, W); break; default: break;
	}
}
void AThing::Lit(AWanderer* W)
{
	if (!W->HasLight()) return; const FVector P = GetActorLocation(); ALanternController* C = Cast<ALanternController>(W->GetController());
	if (Kind == EThing::Bud && !Var()) { SetVar(1); Clay::PlayAt(this, TEXT("Spark"), P); Lands->Burst(P + FVector(0, 0, 90), 18, 130); S()->Add(TEXT("buds.woken"), 1); S()->S->Light = FMath::Min(100.f, S()->S->Light + 12); Refresh(); if (Lands->Listener) Lands->Listener->Distract(P); }
	else if (Kind == EThing::Bud && Lands->Listener && Lands->Corruption(P) > .2f) Lands->Listener->Distract(P);
	else if (Kind == EThing::Lamp && Var(TEXT("off."))) { SetVar(0, TEXT("off.")); S()->Add(TEXT("lamps.lit"), 1); S()->S->Light = FMath::Max(8.f, S()->S->Light - 6); Clay::PlayAt(this, TEXT("Spark"), P); Lands->Burst(P + FVector(0, 0, 200), 16, 120); if (C) C->Toast(FString::Printf(TEXT("%d of 8 lamps are awake"), S()->V(TEXT("lamps.lit")))); if (S()->V(TEXT("lamps.lit")) >= 8 && S()->V(TEXT("quest.lamps")) == 1) S()->DoText(TEXT("quest.lamps=2")); }
	else if (Kind == EThing::Stone && Id == TEXT("stone0") && Playing < 0) StonesPlay(); else if (Kind == EThing::Mural && C && !S()->V(TEXT("saw.mural"))) Use(W);
}
void AThing::Ring(bool bByPlayer) { if (bByPlayer && Lands->Way) Lands->Way->Lull(20); const int32 N = Id.ToString().Right(1)[0] - '0'; Clay::PlayAt(this, FString::Printf(TEXT("Bell%d"), N), GetActorLocation(), 1); Glowing = 1; Lands->Burst(GetActorLocation() + FVector(0, 0, 110), 6, 90); if (bByPlayer && !S()->V(TEXT("stones.solved"))) if (AThing* T = Lands->Thing(TEXT("stone0"))) T->StonesHear(N); }
void AThing::StonesPlay() { Playing = 0; PlayClock = .7f; Heard = 0; }
void AThing::StonesHear(int32 N)
{
	if (Playing >= 0) return; ALanternController* C = Cast<ALanternController>(GetWorld()->GetFirstPlayerController()); if (!S()->V(TEXT("stones.heard"))) { S()->Set(TEXT("stones.heard"), 1); C->Toast(TEXT("The others lean in, as if waiting for the rest of a song.")); PlayClock = 1.2f; Playing = 0; Heard = 0; return; }
	if (Melody[Heard] == N) { if (++Heard >= Melody.Num()) { S()->DoText(TEXT("stones.solved=1,melody.stones=1")); Clay::Play(this, TEXT("Quest")); C->Tell({ TEXT("Five notes, in the right order. The stones hum it back once, then settle, like old friends who finally remembered the name of a song.") }); S()->Note(TEXT("Learned a five-note song from the standing stones.")); if (AThing* M = Lands->Thing(TEXT("frag.5"))) M->Refresh(); } }
	else { Heard = 0; ++Wrongs; Clay::Play(this, TEXT("Wrong"), .5f); if (Wrongs % 3 == 0 && S()->Settings->bHints) C->Toast(FString::Printf(TEXT("Tap %s near the first stone and they will sing it again. Watch which one moves."), *C->KeyName(TEXT("Pulse")))); }
}
void AThing::Tick(float Dt)
{
	Super::Tick(Dt); Clock += Dt; if (!S() || Kind == EThing::Way) return; const AWanderer* W = Cast<AWanderer>(UGameplayStatics::GetPlayerPawn(this, 0)); if (!W) return; const float T = Clay::Step(Clock + Bob, 12), D = FVector::Dist(W->GetActorLocation(), Base); const bool bNight = S()->Night(); float Want = 0;
	switch (Kind)
	{
	case EThing::Bud: Want = Var() ? (bNight || Lands->Dark > .3f ? 6 : 1.4f) : 0; if (Var() && D < 330) S()->S->Light = FMath::Min(100.f, S()->S->Light + 9 * Dt); if (!Var() && W->Glow > .7f && D < W->GlowRadius() * .55f) { Hold += Dt; if (Hold > .7f) Lit(const_cast<AWanderer*>(W)); } else Hold = 0; SetActorScale3D(FVector(1.15f) * (1 + .03f * FMath::Sin(T * 2))); break;
	case EThing::Lamp: Want = Var(TEXT("off.")) ? 0 : bNight ? 14 : S()->S->Hour > 18.5f ? 8 : 0; break;
	case EThing::Hearth: Want = (bNight ? 24 : 7) * (1 + .1f * FMath::Sin(T * 9) + .06f * FMath::Sin(T * 23)); if (D < 420) S()->S->Light = FMath::Min(100.f, S()->S->Light + 12 * Dt); break;
	case EThing::Pickup: if (D < 3000) SetActorLocation(Base + FVector(0, 0, 3 + 2 * FMath::Sin(T * 2.2f))); break;
	case EThing::Memory: case EThing::Spark: case EThing::Ember: if (Kind == EThing::Ember) Base.Z = FMath::Max(Base.Z, 0.f); SetActorLocationAndRotation(Base + FVector(0, 0, 9 * FMath::Sin(T * 1.7f)), FRotator(0, T * 32, 0)); Want = Kind == EThing::Ember ? 60 : 7; if (Kind == EThing::Ember) Light->SetAttenuationRadius(2400); if (Kind == EThing::Memory && FMath::Frac(Clock * .7f) < Dt * .7f && D < 2500) Lands->Burst(GetActorLocation(), 2, 40); break;
	case EThing::Vane: { FRotator R = GetActorRotation(); const float G = Turn + 4 * FMath::Sin(T * 1.7f); R.Yaw = FMath::FixedTurn(R.Yaw, G, 220 * Dt); R.Pitch = R.Roll = 0; SetActorRotation(R); break; }
	case EThing::Stone: { Glowing = FMath::Max(0.f, Glowing - Dt * 1.3f); SetActorRotation(Start + FRotator(0, 0, FMath::Sin(T * 16) * 5 * Glowing)); SetActorLocation(Base + FVector(0, 0, 16 * Glowing)); Want = 12 * Glowing; if (Playing >= 0) { PlayClock -= Dt; if (PlayClock <= 0) { if (AThing* X = Lands->Thing(FName(*FString::Printf(TEXT("stone%d"), Melody[Playing])))) X->Ring(false); PlayClock = .72f; if (++Playing >= Melody.Num()) { Playing = -1; S()->Set(TEXT("stones.heard"), 1); } } } break; }
	case EThing::Step: { if (W->Glow > .5f && D < 900) Hold = 16; Hold -= Dt; const float G = Hold > 0 ? 1 : 0; const float Old = Shown; Shown = FMath::FInterpConstantTo(Shown, G, Dt, G > 0 ? 2.2f : .8f); if (Shown != Old) { SetActorScale3D(FVector(1.05f * FMath::Max(.01f, FMath::InterpEaseOut(0.f, 1.f, Shown, 2.5f)))); SetActorEnableCollision(Shown > .55f); if (Old < .02f) { Lands->Burst(Base, 8, 70); Clay::PlayAt(this, TEXT("Bell0"), Base, .25f, 1 + .06f * (Id.ToString().Right(1)[0] - '0')); } } SetActorHiddenInGame(Shown < .02f); Want = Shown * 3; break; }
	case EThing::Heart: Want = S()->V(TEXT("heart.lit")) ? 70 + 8 * FMath::Sin(T * 2) : 0; Light->SetAttenuationRadius(2600); break;
	case EThing::Updraft: if (S()->V(TEXT("updraft"))) { if (FMath::Frac(Clock * 5) < Dt * 5) Lands->Burst(Base + FVector(FMath::FRandRange(-200.f, 200.f), FMath::FRandRange(-200.f, 200.f), FMath::FRandRange(0.f, 900.f)), 2, 120); const FVector P = W->GetActorLocation(); if (FVector::Dist2D(P, Base) < 280 && P.Z > Base.Z - 200 && P.Z < Base.Z + 2700) const_cast<AWanderer*>(W)->Lift = .25f; } break;
	default: break;
	}
	Light->SetIntensity(FMath::FInterpTo(Light->Intensity, Want, Dt, 4)); Light->SetVisibility(Light->Intensity > .05f);
}
