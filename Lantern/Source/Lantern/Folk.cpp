#include "Folk.h"
#include "Betweenlands.h"
#include "ClayRig.h"
#include "LanternStory.h"
#include "Wanderer.h"
#include "Components/CapsuleComponent.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"

static AWanderer* Me(const UObject* W) { return Cast<AWanderer>(UGameplayStatics::GetPlayerPawn(W, 0)); }
// ------------------------------------------------------------ people
AFolk::AFolk() { PrimaryActorTick.bCanEverTick = true; Cap = CreateDefaultSubobject<UCapsuleComponent>(TEXT("Cap")); RootComponent = Cap; Cap->InitCapsuleSize(26, 60); Cap->SetCollisionProfileName(TEXT("Pawn")); Cap->SetCollisionResponseToChannel(ECC_WorldStatic, ECR_Ignore); Cap->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore); Rig = CreateDefaultSubobject<UClayRig>(TEXT("Rig")); Rig->SetupAttachment(Cap); Rig->SetRelativeLocation(FVector(0, 0, -60)); }
ULanternStory* AFolk::S() const { return ULanternStory::Get(this); }
const FPersona* AFolk::P() const { return S()->People.Find(Id); }
void AFolk::BeginPlay() { Super::BeginPlay(); FString N = Id.ToString(); N[0] = FChar::ToUpper(N[0]); if (P()->Day.IsEmpty()) { SetActorHiddenInGame(true); SetActorEnableCollision(false); SetActorTickEnabled(false); return; } Rig->Build(N); Rig->Param(TEXT("CanHollow"), .08f); BarkIn = FMath::FRandRange(3.f, 14.f); Place(); }
/** The nearest place to P where a person fits without standing inside something. */
static FVector Free(const UWorld* W, const FVector& P)
{
	for (int32 r = 0; r < 5; ++r) for (int32 k = 0; k < (r ? 8 : 1); ++k) { FVector Q = P + FRotator(0, k * 45, 0).Vector() * (r * 55); if (!Clay::Floor(W, Q, 250) || FMath::Abs(Q.Z - P.Z) > 160) continue; if (!W->OverlapBlockingTestByChannel(Q + FVector(0, 0, 78), FQuat::Identity, ECC_WorldStatic, FCollisionShape::MakeCapsule(30, 52))) return Q; }
	FVector Q = P; Clay::Floor(W, Q, 250); return Q;
}
bool AFolk::CanTalk() const { return !bInside && !IsHidden() && !P()->Day.IsEmpty(); }
void AFolk::Plan()
{
	bPlan = false; const FPersona* Q = P(); if (Q->Day.IsEmpty()) return; const float H = S()->S->Hour; const FSchedule* Best = nullptr; const bool bDark = S()->V(TEXT("fallen")) || S()->V(TEXT("vigil")); if (bDark) for (const FSchedule& D : Q->Day) if (D.If.ContainsByPredicate([](const FCond& X) { return !X.bNot && (X.Var == TEXT("fallen") || X.Var == TEXT("vigil")); }) && S()->Test(D.If)) Best = &D; if (!Best) for (const FSchedule& D : Q->Day) if (S()->Test(D.If) && D.From <= H && (!Best || D.From > Best->From || (D.From == Best->From && D.If.Num() > Best->If.Num()))) Best = &D; if (!Best) for (const FSchedule& D : Q->Day) if (S()->Test(D.If) && (!Best || D.From > Best->From)) Best = &D; if (!Best) { bInside = true; Rig->Hide(true); SetActorEnableCollision(false); return; }
	FName G = Best->Spot, A = Best->Act; if (const FName* O = S()->S->Orders.Find(Id)) { G = *O; A = TEXT("stand"); } if (G == Goal && A == Act) return; Goal = G; Act = A; FVector X; float Y = 0; if (!S()->Spot(G, X, &Y)) return;
	// A few people at one place make a loose circle instead of a pile.
	const bool bIn = A == TEXT("sleep") || A == TEXT("inside"); if (!bIn && (G == TEXT("hearth") || G == TEXT("sanctuary") || G == TEXT("nook") || G == TEXT("pasture") || G == TEXT("mural") || A == TEXT("eat") || A == TEXT("wander") || A == TEXT("play"))) { const float An = (S()->PeopleOrder.IndexOfByKey(Id) * 360.f / FMath::Max(1, S()->PeopleOrder.Num())) + 20, R = G == TEXT("sanctuary") ? 470 : G == TEXT("hearth") ? 235 : 150; X += FRotator(0, An, 0).Vector() * R; Y = An + 180; }
	{ TGuardValue<FName> Keep(Act, Act); const bool bSolid = GetActorEnableCollision(); SetActorEnableCollision(false); if (bIn) Clay::Floor(GetWorld(), X, 250); else X = Free(GetWorld(), X); if (bSolid) SetActorEnableCollision(true); } Seat = X; SeatYaw = Y; Rig->bSit = Rig->bSleep = false; if (bInside) { bInside = false; Rig->Hide(false); SetActorEnableCollision(true); } Lands->Path(GetActorLocation(), Seat, Way);
}
void AFolk::Place() { Goal = NAME_None; Plan(); Way.Reset(); if (Goal.IsNone()) return; if (Act == TEXT("sleep")) { bInside = true; Rig->Hide(true); SetActorEnableCollision(false); } SetActorLocationAndRotation(Seat + FVector(0, 0, 60), FRotator(0, SeatYaw, 0)); }
void AFolk::Walk(float Dt)
{
	const FVector L = GetActorLocation(); const AWanderer* W = Me(this); if (bFollow && W) { const float D = FVector::Dist2D(L, W->GetActorLocation()); Way.Reset(); if (D > 260) Way.Add(W->GetActorLocation()); }
	if (Way.IsEmpty()) { Rig->Speed = 0; return; } FVector D = Way[0] - L; D.Z = 0; const float R = D.Size(); if (R < (Way.Num() > 1 ? 70 : 12)) { Way.RemoveAt(0); return; } D /= R; const float Sp = (Id == TEXT("pip") ? 165 : Id == TEXT("bastian") ? 105 : 125) * (S()->S->Weather == TEXT("rain") ? 1.35f : 1);
	if (W && !bFollow) { const FVector To = W->GetActorLocation() - L; if (To.Size2D() < 95 && (To.GetSafeNormal2D() | D) > .4f) { Stuck += Dt; Rig->Speed = 0; if (Stuck > 1.5f) { D = FVector(-D.Y, D.X, 0); } else return; } else Stuck = FMath::Max(0.f, Stuck - Dt * .5f); }
	FVector N = L + D * Sp * Dt; N.Z -= 60; Clay::Floor(GetWorld(), N, 160, 900); N.Z += 60; N.Z = FMath::FInterpTo(L.Z, N.Z, Dt, 30); SetActorLocation(N); FRotator Rt = GetActorRotation(); Rt.Yaw = FMath::FixedTurn(Rt.Yaw, D.Rotation().Yaw, 300 * Dt); SetActorRotation(Rt); Rig->Speed = Sp;
}
void AFolk::Voice() { const FPersona* Q = P(); Clay::PlayAt(this, FString::Printf(TEXT("Voice%d%d"), Q->Voice, FMath::RandHelper(3)), GetActorLocation(), Clay::VoiceVolume / FMath::Max(.05f, Clay::EffectVolume), Q->Pitch * FMath::FRandRange(.92f, 1.1f)); }
void AFolk::Bark(const FString& X, float T) { BarkText = X; BarkLeft = T; Rig->Say(FMath::Min(T, 1.8f)); Voice(); }
void AFolk::Tick(float Dt)
{
	Super::Tick(Dt); AWanderer* W = Me(this); if (!W || !S()) return; BarkLeft -= Dt; const float D = FVector::Dist(W->GetActorLocation(), GetActorLocation()); const FString I = Id.ToString(); auto V = [&](const TCHAR* X) { return S()->V(FName(*(FString(X) + TEXT(".") + I))); };
	if (bTalking) { Rig->Speed = 0; Rig->bLook = true; Rig->LookAt = W->GetActorLocation() + FVector(0, 0, 20); if (!Rig->bSit) { FRotator R = GetActorRotation(); R.Yaw = FMath::FixedTurn(R.Yaw, (W->GetActorLocation() - GetActorLocation()).Rotation().Yaw, 260 * Dt); SetActorRotation(R); } return; }
	static float Hour = 0; if (bPlan || FMath::Abs(S()->S->Hour - Hour) > .2f || FMath::FRand() < Dt * .5f) { Hour = S()->S->Hour; Plan(); } Walk(Dt);
	if (Way.IsEmpty() && !bFollow && !bInside)
	{
		FRotator R = GetActorRotation(); R.Yaw = FMath::FixedTurn(R.Yaw, SeatYaw, 200 * Dt); SetActorRotation(R);
		if (Act == TEXT("sleep") || Act == TEXT("inside")) { bInside = true; Rig->Hide(true); SetActorEnableCollision(false); return; } Rig->bSit = Act == TEXT("sit") || Act == TEXT("eat"); if (Act == TEXT("work") && FMath::FRand() < Dt * .6f) Rig->Gesture(TEXT("work"), 2.4f); if (Act == TEXT("play") && FMath::FRand() < Dt * .3f) Rig->Gesture(FMath::RandBool() ? TEXT("cheer") : TEXT("spin"), 1.3f);
		// Neighbours talk to each other, whether or not anybody is watching.
		ChatIn -= Dt; if (ChatIn < 0) { ChatIn = FMath::FRandRange(3.f, 7.f); for (AFolk* F : Lands->People) if (F != this && !F->bInside && !F->IsHidden() && F->Way.IsEmpty() && FVector::Dist(F->GetActorLocation(), GetActorLocation()) < 420) { const int32* B = P()->Bonds.Find(F->Id); if (B && *B < 0) { if (D > 400) Rig->Mood(TEXT("frown")); continue; } Rig->Say(1.4f); Rig->LookAt = F->GetActorLocation(); F->Rig->Gesture(TEXT("nod"), 1.2f); if (D < 900) Voice(); break; } }
	}
	if (bInside) return; const bool bHurt = V(TEXT("resentment")) >= 4; Rig->bLook = D < 480; if (Rig->bLook) Rig->LookAt = W->GetActorLocation() + FVector(0, 0, 20); if (D > 900) return; Rig->Mood(Lands->HollowAll > .5f ? TEXT("sad") : bHurt ? TEXT("frown") : V(TEXT("affection")) >= 2 ? TEXT("smile") : S()->S->Weather == TEXT("rain") ? TEXT("tired") : TEXT("calm"));
	if (D < 420 && Greeted != S()->S->Day && Rig->Speed < 1) { Greeted = S()->S->Day; if (bHurt) Rig->Gesture(TEXT("away"), 2.4f); else if (V(TEXT("affection")) >= 2) Rig->Gesture(TEXT("wave"), 1.8f); else if (V(TEXT("familiarity")) > 0) Rig->Gesture(TEXT("nod"), 1.1f); }
	BarkIn -= Dt; if (BarkIn < 0 && D < 520) { BarkIn = FMath::FRandRange(16.f, 34.f); TArray<const FString*> Ok; for (const auto& B : P()->Barks) if (S()->Test(B.Key)) { Ok.Add(&B.Value); if (B.Key.Num()) Ok.Add(&B.Value); } if (Ok.Num()) Bark(S()->Fill(*Ok[FMath::RandHelper(Ok.Num())])); }
}
// ------------------------------------------------------------ beasts
ABeast::ABeast() { PrimaryActorTick.bCanEverTick = true; Rig = CreateDefaultSubobject<UClayRig>(TEXT("Rig")); RootComponent = Rig; }
ULanternStory* ABeast::S() const { return ULanternStory::Get(this); }
void ABeast::BeginPlay() { Super::BeginPlay(); Rig->Build(Kind.ToString()); Rig->Rate = Kind == TEXT("Moth") || Kind == TEXT("Ringlet") ? 15 : 10; To = GetActorLocation(); Phase = FMath::FRand() * 100; if (Id == TEXT("button")) Rig->Tint(TEXT("Body"), FLinearColor(.95f, .66f, .55f)); }
bool ABeast::Here() const { if (Id == TEXT("tumble")) return true; if (Id == TEXT("button")) return S()->V(TEXT("quest.lost")) >= 1; return true; }
FString ABeast::Prompt() const { if (!Here() || Kind == TEXT("Moth") || Kind == TEXT("Ringlet") || (Kind == TEXT("Puff") && Scare > 0)) return FString(); if (Id == TEXT("tumble") && !S()->V(TEXT("tumble.home"))) return bFollow ? FString() : S()->V(TEXT("has.light")) ? TEXT("Hold out your light") : TEXT("Say hello"); if (Id == TEXT("button") && S()->V(TEXT("quest.lost")) == 1 && !bFollow) return TEXT("Hum, and hold out a hand"); return Kind == TEXT("Lop") ? TEXT("Pet the lop") : Kind == TEXT("Crab") ? TEXT("Tap its stone, politely") : Kind == TEXT("Puff") ? TEXT("Sit with it a moment") : TEXT("Say hello"); }
void ABeast::Use(AWanderer* W)
{
	ALanternController* C = Cast<ALanternController>(W->GetController()); if (Prompt().IsEmpty()) return; W->Rig->Gesture(TEXT("comfort"), 1.6f); Rig->Mood(TEXT("laugh")); Wait = 3; Clay::PlayAt(this, Kind == TEXT("Lop") ? TEXT("Lop") : TEXT("Seed"), GetActorLocation(), 1, FMath::FRandRange(.9f, 1.15f)); S()->Add(FName(*(TEXT("pet.") + Kind.ToString())), 1); if (!S()->V(FName(*(TEXT("beast.") + Kind.ToString())))) { S()->Set(FName(*(TEXT("beast.") + Kind.ToString())), 1); C->Toast(TEXT("A new page in the creature notes")); }
	if (Id == TEXT("tumble") && !S()->V(TEXT("tumble.home"))) { if (!S()->V(TEXT("has.light"))) { C->Toast(TEXT("It shivers. It is looking for something bright.")); return; } bFollow = true; S()->DoText(TEXT("tumble.follow=1,quest.home=2")); C->Tell({ TEXT("The little seed leans against your shoe and stops shaking. It has decided about you.") }); }
	if (Id == TEXT("button") && S()->V(TEXT("quest.lost")) == 1) { if (W->bRunning || W->Glow > .5f) { Scare = 3; C->Toast(TEXT("Too bright, too quick. Lower your light and go gently.")); return; } bFollow = true; S()->DoText(TEXT("quest.lost=2")); C->Toast(TEXT("Button bumps your knee and falls in behind you.")); }
}
void ABeast::Lit(AWanderer* W) { if (Id == TEXT("tumble") && !bFollow && !S()->V(TEXT("tumble.home")) && FVector::Dist(W->GetActorLocation(), GetActorLocation()) < 420) Use(W); else if (Kind == TEXT("Seed") || Kind == TEXT("Crab")) Rig->Gesture(TEXT("cheer"), 1.4f); }
void ABeast::Go(const FVector& T, float Sp, float Dt)
{
	const FVector L = GetActorLocation(); FVector D = T - L; const bool bAir = Kind == TEXT("Moth") || Kind == TEXT("Ringlet"); if (!bAir) D.Z = 0; const float R = D.Size(); if (R < 14) { Rig->Speed = 0; return; } D /= R; FVector N = L + D * FMath::Min(Sp * Dt, R); if (!bAir) Clay::Ground(GetWorld(), N, 90, 500); if (FVector::Dist2D(N, FVector::ZeroVector) > 13800 && !bFollow) { To = Home; return; } SetActorLocation(N); FRotator Rt = GetActorRotation(); Rt.Yaw = FMath::FixedTurn(Rt.Yaw, D.Rotation().Yaw + (Kind == TEXT("Crab") ? 90 : 0), 340 * Dt); Rt.Pitch = Rt.Roll = 0; SetActorRotation(Rt); Rig->Speed = Sp;
}
void ABeast::Tick(float Dt)
{
	Super::Tick(Dt); AWanderer* W = Me(this); if (!W || !S()) return; const bool bHere = Here(); if (IsHidden() == bHere) SetActorHiddenInGame(!bHere); if (!bHere) return; const FVector L = GetActorLocation(), P = W->GetActorLocation(); const float D = FVector::Dist(L, P); if (D > 7000 && !bFollow) return; Phase += Dt; Wait -= Dt; Scare -= Dt; Rig->bLook = D < 600; Rig->LookAt = P;
	if (D < 350 && S()->V(TEXT("opening")) && !S()->V(FName(*(TEXT("beast.") + Kind.ToString()))) && (Kind == TEXT("Moth") || Kind == TEXT("Ringlet"))) { Watch += Dt; if (Watch > 2) { S()->Set(FName(*(TEXT("beast.") + Kind.ToString())), 1); if (ALanternController* C = Cast<ALanternController>(W->GetController())) C->Toast(TEXT("A new page in the creature notes")); } }
	Special(W, D); if (bFollow) { Rig->bSleep = false; if (D > 170) Go(P, FMath::Clamp(D * 1.3f, 120.f, 520.f), Dt); else Rig->Speed = 0; if (D > 3500) { FVector N = P - W->GetActorForwardVector() * 150; Clay::Ground(GetWorld(), N); SetActorLocation(N); } return; }
	if (Kind == TEXT("Moth")) { const bool bCome = W->Glow > .4f && D < 1300 && W->HasLight(); const FVector C = bCome ? P + FVector(0, 0, 70) : Home + FVector(FMath::Sin(Phase * .13f + Range) * Range * .7f, FMath::Cos(Phase * .11f + Phase * .01f) * Range * .7f, 0); FVector G = C + FVector(FMath::Sin(Phase * 1.3f), FMath::Cos(Phase * 1.1f), .5f * FMath::Sin(Phase * 1.9f)) * (bCome ? 110 : 260); if (!bCome) { FVector Q = G; Clay::Ground(GetWorld(), Q, 1500); G.Z = Q.Z + 190 + 70 * FMath::Sin(Phase); } Go(G, bCome ? 300 : 210, Dt); return; }
	if (Kind == TEXT("Ringlet")) { const float A = Phase * .35f + Range; const FVector C(6000, 7200, 100); Go(C + FVector(FMath::Cos(A) * (500 + 200 * FMath::Sin(Phase * .21f)), FMath::Sin(A) * 640, -6 + FMath::Max(0.f, FMath::Sin(Phase * .9f) - .8f) * 260), 160, Dt); if (FMath::FRand() < Dt * .12f && D < 1600) Clay::PlayAt(this, FString::Printf(TEXT("Bell%d"), FMath::RandHelper(4)), L, .3f, 2); return; }
	const bool bNight = S()->Night(); Rig->bSleep = bNight && Scare < 0 && Wait < 0 && Kind != TEXT("Crab"); if (Rig->bSleep && !(D < 300 && !W->bCareful)) { Rig->Speed = 0; return; }
	if (Kind == TEXT("Puff")) { const float Sq = Scare > 0 ? .25f : 1; SetActorScale3D(FMath::VInterpTo(GetActorScale3D(), FVector(1, 1, Sq), Dt, 7)); if (D < 520 && !W->bCareful && !W->bSitting && W->GetVelocity().Size() > 60) { if (Scare < 0) Clay::PlayAt(this, TEXT("Seed"), L, .5f, 1.6f); Scare = 4; } if (Scare > 0) { Rig->Speed = 0; return; } }
	if ((Kind == TEXT("Lop") || Kind == TEXT("Crab")) && D < 330 && W->bRunning && Id.IsNone()) { Scare = 1.6f; To = L + (L - P).GetSafeNormal2D() * 500; Rig->Mood(TEXT("wide")); } if (Scare > 0) { Go(To, 260, Dt); return; } if (Kind == TEXT("Lop") && W->Glow > .2f && W->HasLight() && D < 700 && D > 160 && !W->bRunning) { Go(P, 90, Dt); Rig->Mood(TEXT("curious")); return; }
	if (Wait > 0) { Rig->Speed = 0; return; } if (FVector::Dist2D(L, To) < 30) { Rig->Mood(TEXT("calm")); Wait = FMath::FRandRange(2.f, 9.f); if (Kind == TEXT("Lop") && FMath::FRand() < .7f) Rig->Gesture(TEXT("graze"), Wait); if (FMath::FRand() < .12f && D < 1500) Clay::PlayAt(this, Kind == TEXT("Lop") ? TEXT("Lop") : TEXT("Seed"), L, .6f); To = Home + FVector(FMath::FRandRange(-1.f, 1.f), FMath::FRandRange(-1.f, 1.f), 0) * Range * .7f; if (Kind == TEXT("Seed") && Id.IsNone() && FMath::RandBool()) To = L + FVector(FMath::FRandRange(-300.f, 300.f), FMath::FRandRange(-300.f, 300.f), 0); } else Go(To, Kind == TEXT("Seed") ? 150 : Kind == TEXT("Crab") ? 45 : Kind == TEXT("Puff") ? 40 : 62, Dt);
}
void ABeast::Special(AWanderer* W, float D)
{
	ALanternController* C = Cast<ALanternController>(W->GetController()); FVector X; if (!C) return;
	if (Id == TEXT("tumble")) { if (S()->V(TEXT("tumble.follow")) && !S()->V(TEXT("tumble.home"))) bFollow = true; if (S()->V(TEXT("tumble.home"))) { if (Home.X != 0 && S()->Spot(TEXT("nest"), X) && FVector::Dist2D(Home, X) > 50) { Home = X; Range = 350; To = X; if (D > 1500) SetActorLocation(X); } } if (bFollow && S()->Spot(TEXT("nest"), X) && FVector::Dist2D(GetActorLocation(), X) < 560) { bFollow = false; Home = To = X; Range = 350; Wait = 0; Rig->Gesture(TEXT("cheer"), 2.5f); Rig->Mood(TEXT("laugh")); Clay::Play(this, TEXT("Seed")); Lands->Burst(X + FVector(0, 0, 60), 30, 160); S()->DoText(TEXT("tumble.home=1,quest.home=100")); C->Tell({ TEXT("Under the great daisy a dozen seeds roll out to meet it, all talking at once. Tumble looks back at you, one time, to be sure you saw.") }); } }
	if (Id == TEXT("button")) { const int32 Q = S()->V(TEXT("quest.lost")); if (Q == 1 && !bFollow) { static int32 At = -1; const int32 Pl = S()->V(TEXT("lost.place")); if (Watch != Pl + 100) { Watch = Pl + 100; static const TCHAR* Sp[] = { TEXT("orchard"), TEXT("orchard"), TEXT("stones"), TEXT("riverbank"), TEXT("mill"), TEXT("overlook") }; if (S()->Spot(Sp[FMath::Clamp(Pl, 0, 5)], X)) { X += FVector(350, 260, 0); Clay::Ground(GetWorld(), X, 1500); SetActorLocation(X); Home = To = X; Range = 160; } } (void)At; if (D < 2600 && FMath::FRand() < GetWorld()->GetDeltaSeconds() * .22f) Clay::PlayAt(this, TEXT("Lop"), GetActorLocation(), 1.6f, 1.25f); } if (Q == 2) { bFollow = true; if (S()->Spot(TEXT("pasture"), X) && FVector::Dist2D(GetActorLocation(), X) < 700) { bFollow = false; Home = To = X; Range = 500; S()->DoText(TEXT("quest.lost=3")); C->Toast(TEXT("Button is back among the others. Dov should hear about it.")); } } if (Q == 0 || Q >= 100) Watch = 0; }
}
// ------------------------------------------------------------ the Listener
AListener::AListener() { PrimaryActorTick.bCanEverTick = true; Rig = CreateDefaultSubobject<UClayRig>(TEXT("Rig")); RootComponent = Rig; }
ULanternStory* AListener::S() const { return ULanternStory::Get(this); }
bool AListener::Calm() const { return S()->V(TEXT("listener.calm")) > 0; }
bool AListener::Here() const { return S()->V(TEXT("listener.gone")) == 0 && S()->V(TEXT("act")) >= 2; }
void AListener::BeginPlay() { Super::BeginPlay(); Rig->Build(TEXT("Gnarl")); Rig->Rate = 7; Rig->Param(TEXT("CanHollow"), .35f); To = GetActorLocation(); Refresh(); }
void AListener::Refresh() { SetActorHiddenInGame(!Here()); if (Calm()) { FVector P; if (S()->V(TEXT("heart.lit")) && S()->Spot(TEXT("sore_edge"), P)) { P += FVector(-300, 260, 0); Clay::Ground(GetWorld(), P, 900); SetActorLocationAndRotation(P, FRotator(0, 140, 0)); Rig->Param(TEXT("CanHollow"), 0); Rig->Tint(TEXT("Body"), FLinearColor(1.7f, 1.6f, 1.75f)); Rig->Tint(TEXT("Head"), FLinearColor(1.7f, 1.6f, 1.75f)); } Rig->bSit = true; Rig->Mood(TEXT("peace")); } }
FString AListener::Prompt() const { return Here() && Calm() ? TEXT("Sit with the Listener") : FString(); }
void AListener::Use(AWanderer* W) { W->Sit(true); Rig->Gesture(TEXT("listen"), 3); Clay::PlayAt(this, TEXT("Moan"), GetActorLocation(), .4f, 1.5f); if (ALanternController* C = Cast<ALanternController>(W->GetController())) C->Tell({ S()->V(TEXT("bell.rung")) ? S()->T(TEXT("listener.sit.bell")) : S()->T(TEXT("listener.sit")) }); }
void AListener::HearBell() { S()->Set(TEXT("bell.rung"), 1); if (!Calm()) { Hush = 12; Rig->Gesture(TEXT("listen"), 8); } }
void AListener::Distract(const FVector& At) { if (Calm() || FVector::Dist(At, GetActorLocation()) > 3200) return; To = At; Lure = 13; bChasing = false; }
void AListener::Pulse(AWanderer* W)
{
	if (!Here() || Calm() || FVector::Dist(W->GetActorLocation(), GetActorLocation()) > 1500) return; const float T = GetWorld()->GetTimeSeconds(), G = T - LastBeat; LastBeat = T; ALanternController* C = Cast<ALanternController>(W->GetController());
	if (G < 1.15f) { Beats = 0; Hush = 0; bChasing = true; Clay::PlayAt(this, TEXT("Scrape"), GetActorLocation()); if (C) C->Toast(TEXT("Too quick. It flinches as if something had been thrown at it.")); return; }
	if (G > 6.5f) Beats = 0; ++Beats; Hush = 5.5f; bChasing = false; Rig->Gesture(TEXT("listen"), 4.5f); Rig->Speed = 0; const int32 Need = S()->V(TEXT("bell.rung")) ? 2 : 3; if (Beats < Need) { if (C) C->Toast(Beats == 1 ? TEXT("It stops. Its long ears lift. It is waiting for the next one.") : TEXT("Slowly, like a bell across water. It is listening.")); return; }
	S()->DoText(TEXT("listener.calm=1")); Clay::Play(this, TEXT("Memory")); Lands->Burst(GetActorLocation() + FVector(0, 0, 160), 40, 160); Rig->bSit = true; Rig->Mood(TEXT("peace")); Rig->Speed = 0; if (C) C->Tell({ TEXT("It folds down, joint by joint, and puts its great ugly head against the ground beside you."), TEXT("It was never hunting. It was listening for a bell, all this time, and yours was the first sound that came back.") }); S()->Note(TEXT("The Listener is not a monster. It has been waiting for a bell that never rang."));
}
void AListener::Tick(float Dt)
{
	Super::Tick(Dt); AWanderer* W = Me(this); if (!W || !S()) return; if (IsHidden() == Here()) SetActorHiddenInGame(!Here()); if (!Here()) return; { FVector Den; if (!Calm() && S()->Spot(TEXT("gnarl"), Den) && FVector::Dist2D(Den, GetActorLocation()) > 4200) { Clay::Ground(GetWorld(), Den, 400); SetActorLocation(Den); To = Den; bChasing = false; Lure = 0; } } const FVector L = GetActorLocation(), P = W->GetActorLocation(); const float D = FVector::Dist(L, P); Rig->bLook = D < 1400; Rig->LookAt = P; if (Calm() || D > 6500) { Rig->Speed = 0; return; }
	ALanternController* C = Cast<ALanternController>(W->GetController()); if (C && C->Screen != EScreen::Play) { Rig->Speed = 0; return; } Hush -= Dt; Lure -= Dt; Wait -= Dt; Noise -= Dt; if (Noise < 0 && D < 2600) { Noise = FMath::FRandRange(4.f, 9.f); Clay::PlayAt(this, FMath::RandBool() ? TEXT("Scrape") : TEXT("Moan"), L, 1, FMath::FRandRange(.8f, 1.1f)); } if (Hush > 0) { Rig->Speed = 0; return; }
	const bool bInSore = Lands->Corruption(P) > .15f; const float Sense = W->Glow > .3f && W->HasLight() ? 1700 : W->bRunning ? 1000 : W->bCareful ? 180 : W->GetVelocity().Size2D() > 40 ? 560 : 260; bChasing = bInSore && Lure <= 0 && (D < Sense || (bChasing && D < Sense * 1.4f)); float Sp = 95;
	if (bChasing) { To = P; Sp = 265; } else if (Lure > 0) Sp = 210; else if (FVector::Dist2D(L, To) < 90 && Wait < 0) { static const TCHAR* R[] = { TEXT("sore_a"), TEXT("sore_c"), TEXT("gnarl"), TEXT("sore_b") }; Leg = (Leg + 1) % 4; S()->Spot(R[Leg], To); Wait = FMath::FRandRange(1.5f, 4.f); }
	if (Wait > 0 && !bChasing && Lure <= 0) { Rig->Speed = 0; return; } FVector V = To - L; V.Z = 0; if (V.Size() < 120 && !bChasing) { Rig->Speed = 0; if (Lure > 0) Rig->Gesture(TEXT("reach"), 1); return; } V.Normalize();
	// It moves in fits and starts.
	const float T = GetWorld()->GetTimeSeconds(), J = .55f + .75f * FMath::Square(FMath::Max(0.f, FMath::Sin(T * 2.6f))); FVector N = L + V * Sp * J * Dt; Clay::Ground(GetWorld(), N, 120, 800); SetActorLocation(N); FRotator R = GetActorRotation(); R.Yaw = FMath::FixedTurn(R.Yaw, V.Rotation().Yaw, (bChasing ? 150 : 80) * Dt); SetActorRotation(R); Rig->Speed = Sp * J * 1.2f; if (bChasing && D < 165) { Rig->Gesture(TEXT("reach"), 1.4f); Clay::Play(this, TEXT("Fold")); W->Fold(TEXT("listener")); Wait = 4; bChasing = false; S()->Spot(TEXT("gnarl"), To); }
}
