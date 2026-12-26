#include "LongWay.h"
#include "Betweenlands.h"
#include "ClayRig.h"
#include "Folk.h"
#include "LanternStory.h"
#include "Things.h"
#include "Wanderer.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "EngineUtils.h"

static AWanderer* Hero(const UObject* W) { return Cast<AWanderer>(UGameplayStatics::GetPlayerPawn(W, 0)); }
/** Is anybody holding a bright lantern near here? */
static int32 Bright(const UObject* O, const FVector& P, float R) { int32 N = 0; for (TActorIterator<AWanderer> It(O->GetWorld()); It; ++It) N += It->Glow > .5f && FVector::Dist2D(It->GetActorLocation(), P) < R; return N; }
static const TCHAR* Helper[] = { TEXT("orla"), TEXT("bastian"), TEXT("fenna"), TEXT("moss") };
static const TCHAR* Trapped[] = { TEXT("orla"), TEXT("bastian"), TEXT("tilly"), TEXT("pip") };

// ------------------------------------------------------------ what moves
ACreep::ACreep() { PrimaryActorTick.bCanEverTick = true; Body = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Body")); RootComponent = Body; Body->SetCollisionEnabled(ECollisionEnabled::NoCollision); Phase = FMath::FRand() * 9; }
void ACreep::GoHome() { SetActorLocation(Home); Nap = 3; bMoving = false; }
void ACreep::Tick(float Dt)
{
	Super::Tick(Dt); ALongWay* Y = Lands ? Lands->Way : nullptr; AWanderer* W = Hero(this); if (!Y || !W) return; const int32 St = Y->Stage(); const bool bOn = Y->Fallen() && St == (bDoll ? 4 : 3); if (IsHidden() == bOn) SetActorHiddenInGame(!bOn); if (!bOn) return;
	const ALanternController* C = Cast<ALanternController>(W->GetController()); if (!C || C->Screen != EScreen::Play || W->bLocked) return; Nap -= Dt; Cry -= Dt; Phase += Dt; const FVector A = GetActorLocation(); if (!Y->Host()) { if (!Heard.IsZero()) { const FVector Q = FMath::VInterpTo(A, Heard, Dt, 8); bMoving = FVector::Dist2D(Q, A) > Dt * 25; if (bMoving) SetActorRotation(FRotator(0, (Heard - A).Rotation().Yaw, 0)); SetActorLocation(Q); } if (bMoving && Nap < 0 && FVector::Dist2D(A, W->GetActorLocation()) < (bDoll ? 125 : 150)) Y->Caught(this); return; }
	AWanderer* Me = W; if (AWanderer* F = AWanderer::Friend(this)) if (FVector::Dist2D(F->GetActorLocation(), A) < FVector::Dist2D(W->GetActorLocation(), A)) W = F; const FVector P = W->GetActorLocation(); FVector D = P - A; D.Z = 0; const float R = D.Size(); D = D.GetSafeNormal(); FVector To = P; float Sp = 0;
	if (bDoll)
	{
		if (Nap > 0) { SetActorRotation(FRotator(0, GetActorRotation().Yaw, 14 + 2 * FMath::Sin(Clay::Step(Phase, 6)))); bMoving = false; return; }
		const float Hear = W->bRunning || W->GetVelocity().Z > 60 ? 1100 : W->bCareful ? 170 : 420; if (R < Hear || (bMoving && R < 900)) { Sp = 215; bMoving = true; } else { bMoving = false; To = Home + FRotator(0, Phase * 22, 0).Vector() * 260; Sp = 70; }
		if (R < 125) { if (W == Me) Y->Caught(this); else Nap = 5; return; }
	}
	else
	{
		// Roots only move while nobody is looking, and light holds them where they are.
		const APlayerCameraManager* M = C->PlayerCameraManager; const FVector E = (A - P).GetSafeNormal2D(); bool bSeen = W == Me ? (E | M->GetCameraRotation().Vector().GetSafeNormal2D()) > .5f : ((A - Me->GetActorLocation()).GetSafeNormal2D() | M->GetCameraRotation().Vector().GetSafeNormal2D()) > .5f; if (const AWanderer* F = AWanderer::Friend(this)) bSeen |= ((A - F->GetActorLocation()).GetSafeNormal2D() | F->GetBaseAimRotation().Vector().GetSafeNormal2D()) > .5f; const bool bLit = Bright(this, A, 620) > 0;
		const bool bGo = !bSeen && !bLit && Nap < 0 && R < 2300; if (bGo && !bMoving && Cry < 0) { Cry = 4; Clay::PlayAt(this, TEXT("Scrape"), A, .8f, FMath::FRandRange(.6f, .8f)); } bMoving = bGo; if (bGo) Sp = ULanternStory::Get(this)->V(TEXT("vigil.kept")) >= 3 ? 140 : 180; if (R < 150 && bGo) { if (W == Me) Y->Caught(this); else Nap = 3; return; }
	}
	if (Sp <= 0) return; FVector V = To - A; V.Z = 0; if (V.Size() < 30) return; V.Normalize(); FVector N = A + V * Sp * (.6f + .8f * FMath::Square(FMath::Max(0.f, FMath::Sin(Phase * 3)))) * Dt; Clay::Ground(GetWorld(), N, 200, 900); SetActorLocation(N); FRotator Q = GetActorRotation(); Q.Yaw = FMath::FixedTurn(Q.Yaw, V.Rotation().Yaw, 160 * Dt); Q.Roll = bDoll ? 9 * FMath::Sin(Clay::Step(Phase, 8) * 7) : 0; SetActorRotation(Q);
}

// ------------------------------------------------------------ setting out
ALongWay::ALongWay() { PrimaryActorTick.bCanEverTick = true; }
ULanternStory* ALongWay::S() const { return ULanternStory::Get(this); }
ALanternController* ALongWay::C() const { return Cast<ALanternController>(GetWorld()->GetFirstPlayerController()); }
bool ALongWay::Fallen() const { return S()->V(TEXT("fallen")) && !S()->V(TEXT("restored")); }
int32 ALongWay::Stage() const { return S()->V(TEXT("quest.way")); }
AThing* ALongWay::Put(FName Group, int32 N, const FString& Id, const FString& Model, FVector P, float Yaw, float Sc, float Up)
{
	Clay::Ground(GetWorld(), P, 1500, 4000); P.Z += Up; const FTransform X(FRotator(0, Yaw, 0), P, FVector(Sc)); AThing* T = GetWorld()->SpawnActorDeferred<AThing>(AThing::StaticClass(), X, this, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
	T->Kind = EThing::Way; T->Group = Group; T->Number = N; T->Id = FName(*Id); T->Model = Model; T->Lands = Lands; T->FinishSpawning(X); Lands->Things.Add(T); Parts.Add(T); return T;
}
void ALongWay::BeginPlay()
{
	Super::BeginPlay(); auto At = [this](const TCHAR* Sp, float X = 0, float Y = 0) { FVector P = FVector::ZeroVector; S()->Spot(Sp, P); return P + FVector(X, Y, 0) * 100; };
	for (int32 i = 0; i < 5; ++i) { const FVector O = FRotator(0, i * 72 + 18, 0).Vector() * 620; FVector P = At(TEXT("sanctuary")) + O; Clay::Ground(GetWorld(), P, 120, 900); AThing* T = Put(TEXT("bowl"), i, FString::Printf(TEXT("bowl%d"), i), TEXT("Bowl"), P, i * 72, 1); P.Z += 0; T->Base = P; T->SetActorLocation(P); }
	const float Mo[4][2] = { { -9, 5 }, { 7, 9 }, { 10, -6 }, { -6, -10 } }; for (int32 i = 0; i < 4; ++i) Put(TEXT("mote"), i, FString::Printf(TEXT("mote%d"), i), TEXT("Ember"), At(TEXT("orchard"), Mo[i][0], Mo[i][1]), 0, .8f, 95);
	const TCHAR* Dr[] = { TEXT("bell"), TEXT("bakery"), TEXT("h0"), TEXT("h1") }; for (int32 i = 0; i < 4; ++i) { FVector P; float Y = 0; S()->Spot(Dr[i], P, &Y); Put(TEXT("door"), i, FString::Printf(TEXT("door%d"), i), TEXT("HollowHouse"), P + FRotator(0, Y, 0).Vector() * -60, Y + 180, .55f); }
	const float Th[3][2] = { { -114, 11 }, { -108, 40 }, { -89, 5 } }; for (int32 i = 0; i < 3; ++i) Put(TEXT("thread"), i, FString::Printf(TEXT("thread%d"), i), TEXT("Thread"), FVector(Th[i][0], -Th[i][1], 0) * 100, i * 50, 1, 90);
	for (int32 i = 0; i < 3; ++i) Put(TEXT("piece"), i, FString::Printf(TEXT("piece%d"), i), TEXT("Memory"), At(TEXT("stones")) + FRotator(0, i * 120 + 25, 0).Vector() * 1050, i * 50, .9f, 80);
	Put(TEXT("winch"), 0, TEXT("winch0"), TEXT("Winch"), FVector(3000, -1600, 0), 0, 1); Put(TEXT("winch"), 1, TEXT("winch1"), TEXT("Winch"), FVector(3000, -50, 0), 0, 1); Put(TEXT("last"), 0, TEXT("lastember"), TEXT("Ember"), At(TEXT("heart"), -1.9f, 0), 0, 1.2f, 120); Put(TEXT("give"), 0, TEXT("giveback"), TEXT("Bowl"), At(TEXT("sanctuary"), 0, 0), 0, 1.7f); Parts.Last()->Base = At(TEXT("sanctuary")); Parts.Last()->SetActorLocation(At(TEXT("sanctuary"))); Put(TEXT("stone"), 0, TEXT("memorial"), TEXT("Cairn"), At(TEXT("sanct_gate"), 2.2f, 0), 20, 1);
	auto Creep = [&](bool bDoll, FVector P, float Sc) { Clay::Ground(GetWorld(), P, 1500, 4000); ACreep* X = GetWorld()->SpawnActor<ACreep>(P, FRotator(0, FMath::FRand() * 360, 0)); X->bDoll = bDoll; X->Home = P; X->Lands = Lands; X->Body->SetStaticMesh(Clay::Mesh(bDoll ? TEXT("HollowToy") : TEXT("HollowRoot"))); X->SetActorScale3D(FVector(Sc)); X->SetActorHiddenInGame(true); Creeps.Add(X); };
	for (int32 i = 0; i < 10; ++i) { const float A = i * 137.5f, R = 1100 + 230 * i; Creep(false, FVector(-10000, -2400, 0) + FRotator(0, A, 0).Vector() * FMath::Min(R, 2700.f), .5f + .06f * (i % 4)); } for (int32 i = 0; i < 4; ++i) Creep(true, At(TEXT("stones")) + FRotator(0, i * 90 + 60, 0).Vector() * 800, 1.5f);
	Refresh();
}
bool ALongWay::Shown(const AThing* T) const
{
	const bool F = Fallen(); const int32 St = Stage(), V = S()->V(T->Id); if (T->Group == TEXT("bowl")) return true; if (T->Group == TEXT("mote")) return F && St == 1 && !V; if (T->Group == TEXT("door")) return F && St >= 1 && St <= 2; if (T->Group == TEXT("thread")) return F && St == 3 && !V; if (T->Group == TEXT("piece")) return F && St == 4 && !V;
	if (T->Group == TEXT("winch")) return F; if (T->Group == TEXT("last")) return F && St == 7; if (T->Group == TEXT("give")) return F && St == 8; if (T->Group == TEXT("stone")) return S()->V(TEXT("restored")) > 0; return false;
}
void ALongWay::Refresh()
{
	if (Parts.IsEmpty()) return; if (Lands->BridgeC) { const bool b = !Fallen() || Stage() >= 7; Lands->BridgeC->SetVisibility(b); Lands->BridgeC->SetCollisionEnabled(b ? ECollisionEnabled::QueryAndPhysics : ECollisionEnabled::NoCollision); }
	if (S()->V(TEXT("restored")) && !bGarden) Garden(); const int32 St = Stage(); if (Was != St) { Was = St; if (St == 8) for (AFolk* F : Lands->People) if (F->HasActorBegunPlay()) F->Place(); if (const AWanderer* W = Hero(this)) Check = W->GetActorLocation(); }
}
/** Flowers grow where the ember was carried, and stay. */
void ALongWay::Garden()
{
	bGarden = true; FVector A, B, H; S()->Spot(TEXT("heart"), A); S()->Spot(TEXT("sanct_gate"), B); S()->Spot(TEXT("hearth"), H); TArray<FVector> Q, Q2; Lands->Path(A, H, Q); Lands->Path(H, B, Q2); Q.Append(Q2); if (Q.Num() < 2) return; const TCHAR* N[] = { TEXT("Flower0"), TEXT("Flower1"), TEXT("Flower2"), TEXT("GlowBloom") }; TArray<FTransform> X[4]; FRandomStream R(11);
	for (int32 i = 1; i < Q.Num(); ++i) { const FVector D = Q[i] - Q[i - 1]; const float Ln = D.Size2D(); for (float d = 0; d < Ln; d += 85) { FVector P = Q[i - 1] + D * (d / Ln); const FVector Side = FVector(-D.Y, D.X, 0).GetSafeNormal(); P += Side * (R.FRand() < .5f ? -1 : 1) * R.FRandRange(130, 330); if (!Clay::Ground(GetWorld(), P, 1200, 3000)) continue; const int32 k = R.FRand() < .06f ? 3 : R.RandRange(0, 2); X[k].Add(FTransform(FRotator(0, R.FRandRange(0, 360), 0), P, FVector(k == 3 ? .8f : R.FRandRange(1.2f, 2.f)))); } }
	for (int32 k = 0; k < 4; ++k) { UInstancedStaticMeshComponent* M = NewObject<UInstancedStaticMeshComponent>(Lands); M->SetStaticMesh(Clay::Mesh(N[k])); M->SetupAttachment(Lands->GetRootComponent()); M->SetCollisionEnabled(ECollisionEnabled::NoCollision); M->SetCastShadow(false); M->SetCullDistances(9000, 12000); M->RegisterComponent(); M->AddInstances(X[k], false, true); }
}
int32 ALongWay::Got(FName G) const { int32 N = 0; for (const AThing* T : Parts) if (T->Group == G && S()->V(T->Id)) ++N; return N; }
bool ALongWay::Host() const { return GetNetMode() != NM_Client; }
void ALongWay::SetLevel(FName Id, float X) { if (const AThing* T = Lands->Thing(Id)) L.FindOrAdd(T->GetFName()) = X; }
void ALongWay::Step(int32 To) { S()->DoText(FString::Printf(TEXT("quest.way=%d"), To)); C()->TellAll({ S()->T(FString::Printf(TEXT("way.%d"), To)) }); Lands->UpdateStory(); if (const AWanderer* W = Hero(this)) Check = W->GetActorLocation(); C()->SaveNow(false); }

// ------------------------------------------------------------ hands
FString ALongWay::Prompt(const AThing* T) const
{
	if (!Shown(T)) return FString(); const AWanderer* W = Hero(this); const int32 St = Stage(); if (T->Group == TEXT("mote")) return W->Glow > .3f ? TEXT("Cup the spark in your hands") : FString(); if (T->Group == TEXT("thread")) return TEXT("Wind up the red thread"); if (T->Group == TEXT("piece")) return TEXT("Lift the memory, quietly"); if (T->Group == TEXT("winch")) return St == 6 && Level(T) <= 0 ? TEXT("Turn the winch") : FString();
	if (T->Group == TEXT("last")) return TEXT("Cup the last ember"); if (T->Group == TEXT("give")) return TEXT("Give it back, all of you"); if (T->Group == TEXT("stone")) return TEXT("Read the small stones"); if (T->Group == TEXT("bowl") && VigilT >= 0 && Level(T) < .7f) return TEXT("Give it your light"); return FString();
}
void ALongWay::Use(AThing* T, AWanderer* W)
{
	if (Prompt(T).IsEmpty()) return; const FVector P = T->GetActorLocation(); auto Take = [&](const TCHAR* Say, int32 Need, int32 Next) { S()->Set(T->Id, 1); Clay::Play(this, TEXT("Memory"), .8f); Lands->Burst(P, 24, 150); W->Rig->Gesture(TEXT("heart"), 1.6f); const int32 N = Got(T->Group); T->Refresh(); if (N >= Need) Step(Next); else C()->Toast(FString::Printf(TEXT("%s %d of %d."), Say, N, Need)); };
	if (T->Group == TEXT("mote")) { S()->S->Light = FMath::Min(100.f, S()->S->Light + 25); Take(TEXT("It is warm, like something from a pocket."), 4, 2); } else if (T->Group == TEXT("thread")) Take(TEXT("Red thread, tied by somebody who meant to come back."), 3, 4); else if (T->Group == TEXT("piece")) Take(TEXT("A child's drawing, still damp."), 3, 5);
	else if (T->Group == TEXT("bowl")) { L.FindOrAdd(T->GetFName()) = FMath::Min(1.f, Level(T) + .4f); C()->ShareLevel(T->Id, Level(T)); S()->S->Light = FMath::Max(0.f, S()->S->Light - 9); Clay::PlayAt(this, TEXT("Spark"), P); Lands->Burst(P + FVector(0, 0, 100), 12, 120); W->Rig->Gesture(TEXT("offer"), .7f); }
	else if (T->Group == TEXT("winch")) { L.FindOrAdd(T->GetFName()) = 9; C()->ShareLevel(T->Id, 9); Clay::PlayAt(this, TEXT("Click"), P); W->Rig->Gesture(TEXT("work"), .8f); const AFolk* F = Lands->Folk(TEXT("fenna")); if (F && F->CanTalk() && S()->V(TEXT("trust.fenna")) >= 2 && FVector::Dist(F->GetActorLocation(), P) < 3000) { for (AThing* X : Parts) if (X->Group == TEXT("winch") && X != T) { L.FindOrAdd(X->GetFName()) = 9; C()->ShareLevel(X->Id, 9); } if (!S()->V(TEXT("fenna.held"))) { S()->Set(TEXT("fenna.held"), 1); C()->Toast(TEXT("Fenna has the other one before you can ask. \"I counted to one,\" she says.")); } } else C()->Toast(TEXT("It will run back in a few breaths. The other one has to turn too.")); }
	else if (T->Group == TEXT("last")) { S()->S->Light = 100; Clay::Play(this, TEXT("Spark")); Lands->Burst(P, 40, 180); Warmed.Reset(); Step(8); }
	else if (T->Group == TEXT("give")) { S()->S->Light = 100; Lands->Burst(P + FVector(0, 0, 120), 80, 420); S()->DoText(TEXT("restored=1,quest.way=100,act=6,weather:petals,cine:ending")); Lands->UpdateStory(); TArray<FString> X; for (const TCHAR* N : { TEXT("orla"), TEXT("pip"), TEXT("bastian"), TEXT("fenna"), TEXT("moss"), TEXT("tilly"), TEXT("dov") }) if (S()->V(FName(*(FString(TEXT("trust.")) + N))) >= 4) X.Add(S()->T(FString(TEXT("gave.")) + N)); X.Add(S()->T(TEXT("gave.all"))); C()->Tell(X); for (AFolk* F : Lands->People) if (F->HasActorBegunPlay()) F->Place(); }
	else if (T->Group == TEXT("stone")) { TArray<FString> X = { S()->T(TEXT("stones.read")) }; const int32 K = S()->V(TEXT("vigil.kept")); X.Add(S()->T(K >= 3 ? TEXT("stones.kept") : TEXT("stones.lost"))); if (S()->V(TEXT("fenna.held"))) X.Add(S()->T(TEXT("stones.fenna"))); C()->Tell(X); }
}
void ALongWay::Pulse(AWanderer* W)
{
	const float T = GetWorld()->GetTimeSeconds(), G = T - LastBeat; LastBeat = T; const FVector P = W->GetActorLocation(); if (VigilT >= 0) for (AThing* X : Parts) if (X->Group == TEXT("bowl") && FVector::Dist2D(X->Base, P) < 500) { L.FindOrAdd(X->GetFName()) = FMath::Min(1.f, Level(X) + .22f); }
	if (!Fallen()) return; if (Stage() == 1) for (AThing* X : Parts) if (X->Group == TEXT("mote") && Shown(X) && FVector::Dist2D(X->Base, P) < 2600) { Lands->Burst(X->Base, 16, 260); Clay::PlayAt(this, TEXT("Bell2"), X->Base, .7f, 1.3f); }
	if (Stage() == 4) { bool bNear = false; for (ACreep* X : Creeps) if (X->bDoll && FVector::Dist(X->GetActorLocation(), P) < 1300) { bNear = true; X->Nap = G < 1.1f ? -1 : 12; X->bMoving = G < 1.1f; } if (bNear) C()->Toast(G < 1.1f ? TEXT("Too fast. Every crooked little head turns round.") : TEXT("They sit down, one after another. Somebody used to sing to them.")); }
}
void ALongWay::Lull(float Time) { if (Fallen() && Stage() == 4) { for (ACreep* X : Creeps) if (X->bDoll) X->Nap = Time; C()->Toast(TEXT("The stone hums. The dolls lean on each other and sleep.")); } }
void ALongWay::Caught(ACreep* Q)
{
	AWanderer* W = Hero(this); if (!Q->bDoll) { for (ACreep* X : Creeps) X->GoHome(); Clay::Play(this, TEXT("Fold")); W->Fold(TEXT("root")); return; }
	for (ACreep* X : Creeps) if (X->bDoll) X->Nap = 5; Q->SetActorLocation(Q->GetActorLocation() + (Q->GetActorLocation() - W->GetActorLocation()).GetSafeNormal2D() * 120); for (AThing* T : Parts) if (T->Group == TEXT("piece") && S()->V(T->Id)) { S()->Set(T->Id, 0); T->Refresh(); Clay::Play(this, TEXT("Wrong"), .6f); C()->Toast(TEXT("It takes the drawing out of your hands, gently, and carries it back to where it belongs.")); return; } C()->Toast(TEXT("It feels your face with one soft hand. You are not who it was hoping for."));
}
void ALongWay::Fall() { if (VigilT >= 0 || S()->V(TEXT("fallen"))) return; VigilT = 0; VigilLine = 0; for (AThing* T : Parts) if (T->Group == TEXT("bowl")) L.Add(T->GetFName(), 1); S()->Set(TEXT("vigil"), 1); for (AFolk* F : Lands->People) if (F->HasActorBegunPlay()) F->Place(); C()->Tell({ S()->T(TEXT("vigil.0")) }); }

// ------------------------------------------------------------ time passing
void ALongWay::Vigil(AWanderer* W, float Dt)
{
	VigilT += Dt; const float K = VigilT / VigilLong; Lands->HollowPush = .55f * K; const FVector P = W->GetActorLocation(); FVector Mid; S()->Spot(TEXT("sanctuary"), Mid); if (FVector::Dist2D(P, Mid) < 330) S()->S->Light = FMath::Min(100.f, S()->S->Light + 15 * Dt); int32 Kept = 0; bool bGust = false; const float At[] = { 22, 48, 74 }; if (VigilLine < 3 && VigilT > At[VigilLine]) { ++VigilLine; bGust = true; C()->Tell({ S()->T(FString::Printf(TEXT("vigil.%d"), VigilLine)) }); Clay::Play(this, TEXT("Moan"), .9f, .7f); }
	for (AThing* T : Parts) if (T->Group == TEXT("bowl")) { float& X = L.FindOrAdd(T->GetFName()); const bool bHelp = T->Number < 4 ? S()->V(FName(*(FString(TEXT("prep.")) + Helper[T->Number]))) > 0 : S()->V(TEXT("bell.rung")) > 0; const float Old = X; X -= (.018f + .05f * K) * (bHelp ? .5f : 1) * Dt + (bGust ? (bHelp ? .1f : .22f) : 0); X += .4f * Dt * Bright(this, T->Base, 330); X = FMath::Clamp(X, 0.f, 1.f); if (Old > 0 && X <= 0) Clay::PlayAt(this, TEXT("Fold"), T->Base, .5f, 1.4f); Kept += X > .1f; }
	if (!Host() || (VigilT < VigilLong && (Kept > 0 || VigilT < 20))) return; VigilT = -1; S()->Set(TEXT("vigil.kept"), Kept); S()->DoText(TEXT("vigil=0,fallen=1,act=5,quest.dark=100,cine:fall")); Lands->HollowPush = 0; Lands->UpdateStory();
}
void ALongWay::Way(AWanderer* W, float Dt)
{
	const int32 St = Stage(); const FVector P = W->GetActorLocation(); const float Sp = W->GetVelocity().Size2D(); float& Lt = S()->S->Light;
	// Stay fair: remember a quiet place to come back to.
	CheckAge += Dt; if (CheckAge > 2 && St != 8 && !W->bGliding && W->GetCharacterMovement()->IsMovingOnGround()) { CheckAge = 0; bool bSafe = true; if (St == 3) for (const ACreep* X : Creeps) if (!X->bDoll) bSafe &= FVector::Dist(X->GetActorLocation(), P) > 1500; if (bSafe) Check = P; }
	if (St != 8 && Lt < 22) Lt = FMath::Min(22.f, Lt + 3 * Dt);	// never without any light at all
	if (St == 1) { Hum -= Dt; const bool bCall = Hum < 0; if (bCall) Hum = 3.4f; for (AThing* T : Parts) if (T->Group == TEXT("mote") && Shown(T)) { const float D = FVector::Dist2D(P, T->Base); T->Shown = FMath::FInterpTo(T->Shown, W->Glow > .3f && D < W->GlowRadius() * 1.5f ? 1.f : 0.f, Dt, 5); T->SetActorScale3D(FVector(FMath::Max(.02f, .8f * T->Shown))); if (bCall && D < 2800) { Clay::PlayAt(this, TEXT("Bell2"), T->Base, .35f, 1.5f); Lands->Burst(T->Base + FVector(0, 0, 40), 3, 60); } } }
	if (St == 2)
	{
		int32 N = 0; for (AThing* T : Parts) if (T->Group == TEXT("door")) { float& X = L.FindOrAdd(T->GetFName()); const FName V(*(FString(TEXT("saved.")) + Trapped[T->Number])); if (S()->V(V)) X = 1; else if (const int32 Br = Bright(this, T->Base, 430)) { X += Dt / 3.4f * Br; if (FMath::Frac(X * 9) < Dt * 3) Lands->Burst(T->Base + FVector(0, 0, 60), 3, 90); if (X >= 1 && Host()) { X = 1; S()->Set(V, 1); Clay::Play(this, TEXT("Click"), .9f, .5f); Clay::Play(this, TEXT("Quest"), .6f); Lands->Burst(T->Base + FVector(0, 0, 120), 26, 200); C()->TellAll({ S()->T(FString(TEXT("saved.")) + Trapped[T->Number]) }); Lands->UpdateStory(); } } else X = FMath::Max(0.f, X - .06f * Dt); N += S()->V(V) > 0; }
		if (N >= 4 && Host()) Step(3); const bool bSoft = Lands->Region(P) == TEXT("village") && Sp < 30 && W->Glow < .3f && !W->bSitting; Sunk = FMath::FInterpConstantTo(Sunk, bSoft ? 1.f : 0.f, Dt, bSoft ? .3f : 2.5f); if (Sunk > .95f) Lt = FMath::Max(0.f, Lt - 3 * Dt); if (Sunk > .35f && !S()->V(TEXT("told.sink"))) { S()->Set(TEXT("told.sink"), 1); C()->Toast(TEXT("The ground is forgetting how to be ground. Keep moving, or keep your light up.")); }
	}
	else Sunk = 0; W->Rig->SetRelativeLocation(FVector(0, 0, -51.5f - 30 * Sunk));
	if (St == 5) { FVector H; S()->Spot(TEXT("hearth"), H); const AWanderer* Fr = AWanderer::Friend(this); if ((W->bSitting && FVector::Dist2D(P, H) < 700) || (Fr && Fr->bSitting && FVector::Dist2D(Fr->GetActorLocation(), H) < 700)) { Quiet += Dt; const float At[] = { 1, 7, 13 }; if (QuietLine < 3 && Quiet > At[QuietLine]) { ++QuietLine; C()->Tell({ S()->T(FString::Printf(TEXT("quiet.%d"), QuietLine)) }); } if (Quiet > 20 && Host()) { S()->DoText(TEXT("mem:sat_in_dark:orla+pip+bastian+fenna+moss+tilly+dov")); Step(6); } } }
	if (St == 6) { int32 On = 0; for (AThing* T : Parts) if (T->Group == TEXT("winch")) { float& X = L.FindOrAdd(T->GetFName()); if (X > 0) { X -= Dt; ++On; T->SetActorRotation(T->GetActorRotation() + FRotator(0, 90 * Dt, 0)); } } float& B = L.FindOrAdd(TEXT("bridge")); if (On == 2) { B += Dt; if (FMath::Frac(B * 2) < Dt * 2) Clay::Play(this, TEXT("Click"), .5f, .7f); if (B > 3 && Host()) { Clay::Play(this, TEXT("BigBell"), .5f); Step(7); } } Gust += Dt; const float G = FMath::Fmod(Gust, 7.f); if (G < 2.6f && FVector::Dist2D(P, FVector(3000, -800, 0)) < 1700 && !W->bCareful) W->AddMovementInput(FVector(-.5f, .85f, 0), .4f, true); }
	if (St == 8)
	{
		if (const AWanderer* Fr = AWanderer::Friend(this)) { const float Fd = FVector::Dist(Fr->GetActorLocation(), P); Lt += Dt * (Fd < 450 ? .9f : Fd > 1500 ? -1.6f : 0.f); }	// carried together, it lasts; apart, it shrinks
		Lt -= Dt * (W->bRunning ? 2.2f : W->GetCharacterMovement()->IsFalling() ? 2.6f : 0.f); for (const AFolk* F : Lands->People) if (F->CanTalk() && FVector::Dist(F->GetActorLocation(), P) < 520) { Lt = FMath::Min(100.f, Lt + 24 * Dt); Check = P; if (!Warmed.Contains(F->Id)) { Warmed.Add(F->Id); C()->Tell({ S()->T(TEXT("ember.") + F->Id.ToString()) }); Clay::Play(this, TEXT("Memory"), .4f); } }
		if (Lt <= .5f) { Lt = 60; W->Fold(TEXT("ember")); }
	}
}
void ALongWay::Tick(float Dt)
{
	Super::Tick(Dt); AWanderer* W = Hero(this); if (!W || !C() || Parts.IsEmpty()) return; const float T = Clay::Step(GetWorld()->GetTimeSeconds(), 12); const bool bF = Fallen(), bR = S()->V(TEXT("restored")) > 0;
	if (C()->Screen == EScreen::Play && !W->bLocked) { if (VigilT >= 0) Vigil(W, Dt); else if (bF) Way(W, Dt); }
	for (AThing* X : Parts)
	{
		float Want = 0; if (X->Group == TEXT("bowl")) { Want = VigilT >= 0 ? 11 * Level(X) : bF ? 0 : S()->V(TEXT("quest.dark")) == 2 || bR ? 12 : 0; X->Light->SetRelativeLocation(FVector(0, 0, 110)); X->Body->SetScalarParameterValueOnMaterials(TEXT("Glow"), .05f + Want * .14f); } else if (X->Group == TEXT("door")) { const float K = FMath::InterpEaseInOut(0.f, 1.f, Level(X), 2.f); X->SetActorLocation(X->Base - FVector(0, 0, 190 * (1 - K))); Want = 2 + 14 * K; X->Light->SetRelativeLocation(FVector(260, 0, 300)); } else if (X->Group == TEXT("mote")) Want = 9 * X->Shown; else if (X->Group == TEXT("last") || X->Group == TEXT("thread") || X->Group == TEXT("piece")) { Want = 6; X->SetActorLocationAndRotation(X->Base + FVector(0, 0, 7 * FMath::Sin(T * 1.8f + X->Number)), FRotator(0, T * 30, 0)); } else if (X->Group == TEXT("winch")) Want = Level(X) > 0 ? 9 : 2; else if (X->Group == TEXT("stone")) Want = 3;
		X->Light->SetIntensity(FMath::FInterpTo(X->Light->Intensity, X->IsHidden() ? 0.f : Want, Dt, 5)); X->Light->SetVisibility(X->Light->Intensity > .05f);
	}
}
float ALongWay::Level(const AThing* T) const { const float* X = L.Find(T->GetFName()); return X ? *X : 0; }
