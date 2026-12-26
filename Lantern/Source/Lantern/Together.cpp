// Visiting each other. Every machine builds the same world from the same files. The host keeps the story and tells guests what changed.
#include "Betweenlands.h"
#include "ClayRig.h"
#include "Folk.h"
#include "LanternStory.h"
#include "LanternUI.h"
#include "LongWay.h"
#include "Things.h"
#include "Wanderer.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Net/UnrealNetwork.h"
#include "SocketSubsystem.h"
#include "IPAddress.h"

// ------------------------------------------------------------ the other wanderer
void AWanderer::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const { Super::GetLifetimeReplicatedProps(OutLifetimeProps); DOREPLIFETIME(AWanderer, NetLook); DOREPLIFETIME_CONDITION(AWanderer, NetFlags, COND_SkipOwner); DOREPLIFETIME_CONDITION(AWanderer, NetGlow, COND_SkipOwner); DOREPLIFETIME_CONDITION(AWanderer, NetLight, COND_SkipOwner); }
void AWanderer::ServerLook_Implementation(const FLook& L) { NetLook = L; Dress(); }
void AWanderer::ServerShow_Implementation(uint8 F, uint8 G, float Lt) { NetFlags = F; NetGlow = G; NetLight = Lt; }
void AWanderer::Act(FName What, uint8 K) { if (GetNetMode() == NM_Standalone || !Mine()) return; if (HasAuthority()) EveryAct(What, K); else ServerAct(What, K); }
void AWanderer::ServerAct_Implementation(FName What, uint8 K) { EveryAct(What, K); }
void AWanderer::EveryAct_Implementation(FName What, uint8 K)
{
	if (Mine() || !Lands) return; Rig->Gesture(What, K ? .9f : 2); if (K != 1) return; const FVector P = GetActorLocation(); Unfold = 1; Clay::PlayAt(this, TEXT("Pulse"), P, .9f, 1.12f); Lands->Ring(P - FVector(0, 0, 40), 620); Lands->Burst(P + FVector(0, 0, 20), 10, 190); if (Lands->Way) Lands->Way->Pulse(this);
}
AWanderer* AWanderer::Friend(const UObject* O) { if (O->GetWorld()->GetNetMode() == NM_Standalone) return nullptr; for (TActorIterator<AWanderer> It(O->GetWorld()); It; ++It) if (!It->Mine()) return *It; return nullptr; }
/** Somebody else's wanderer: only looks, no choices. */
void AWanderer::Others(float Dt)
{
	if (!Lands || !S()) return; const FVector V = GetVelocity(); bCareful = NetFlags & 1; bRunning = NetFlags & 2; bSitting = NetFlags & 4; bClimbing = NetFlags & 8; bGliding = NetFlags & 16; const bool bL = NetFlags & 32, bAir = NetFlags & 64; Glow = FMath::FInterpTo(Glow, NetGlow / 255.f, Dt, 8); Unfold = FMath::Max(0.f, Unfold - Dt * 1.6f);
	Rig->Speed = bClimbing ? V.Size() : V.Size2D(); Rig->bAir = bAir; Rig->bGlide = bGliding; Rig->bCrouch = bCareful; Rig->bSit = bSitting; Rig->bClimb = bClimbing; if (Rig->bCarry != bL) { Rig->bCarry = bL; Dress(); }
	const float C = Lands->Corruption(GetActorLocation()), Br = bL ? .35f + .65f * FMath::Clamp(NetLight / 45, 0.f, 1.f) : 0; Lamp->SetIntensity(FMath::FInterpTo(Lamp->Intensity, Br * ((S()->Night() || C > .3f ? 5.5f : 1.2f) + Glow * 26 + Unfold * 22), Dt, 9)); Lamp->SetAttenuationRadius(700 + 600 * Glow); Lamp->SetVisibility(Br > 0); if (UStaticMeshComponent* P = Rig->Part(TEXT("Prop"))) P->SetScalarParameterValueOnMaterials(TEXT("Glow"), .7f + 1.8f * Br + 2.6f * Glow + 3 * Unfold);
}

// ------------------------------------------------------------ opening the door
FString ALanternController::DoorText() const
{
	bool b = false; const TSharedRef<FInternetAddr> A = ISocketSubsystem::Get(PLATFORM_SOCKETSUBSYSTEM)->GetLocalHostAddr(*GLog, b); return A->IsValid() ? A->ToString(false) : TEXT("unknown");
}
bool ALanternController::OpenDoor()
{
	if (bHosting) return true; UWorld* W = GetWorld(); if (W->GetNetMode() != NM_Standalone) return false; FURL U(nullptr, *W->URL.ToString(), TRAVEL_Absolute); U.Port = Port; U.AddOption(TEXT("listen")); if (!W->Listen(U)) { Toast(TEXT("The door is stuck. Another game may be using it.")); return false; }
	bHosting = true; if (AWanderer* P = this->W()) { P->SetReplicates(true); P->Dress(); } S()->ShareVar = [this](FName V, int32 N) { EachGuest([&](ALanternController* C) { C->ClientVar(V, N); }); }; S()->ShareCommand = [this](const FString& X) { EachGuest([&](ALanternController* C) { C->ClientCommand(X); }); }; return true;
}
void ALanternController::Visit(const FString& A) { FString X = A.TrimStartAndEnd(); if (X.IsEmpty()) return; if (!X.Contains(TEXT(":"))) X += FString::Printf(TEXT(":%d"), Port); Toast(TEXT("Knocking...")); Fade([this, X]() { ClientTravel(X, TRAVEL_Absolute); }, TEXT("You follow a light you do not know, over a hill that was not there yesterday."), 3); }
void ALanternController::EachGuest(TFunction<void(ALanternController*)> F, ALanternController* But) { for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It) if (ALanternController* C = Cast<ALanternController>(It->Get())) if (!C->IsLocalController() && C != But) F(C); }
void ALanternController::OnRep_Pawn() { Super::OnRep_Pawn(); if (bWaiting && W()) W()->Dress(); }
static ALanternController* HostOf(const UObject* O) { return Cast<ALanternController>(O->GetWorld()->GetFirstPlayerController()); }

// ---- a guest arrives: everything the story knows, then the door opens
void ALanternController::ServerReady_Implementation()
{
	ULanternStory* St = S(); TArray<FName> V; TArray<int32> N; auto Send = [&]() { if (V.Num()) ClientVars(V, N); V.Reset(); N.Reset(); }; for (const auto& K : St->S->Vars) if (!ULanternStory::Own(K.Key)) { V.Add(K.Key); N.Add(K.Value); if (V.Num() >= 60) Send(); } Send();
	for (const FMemoryRecord& M : St->S->Memories) { FString Saw, Heard; for (const auto& K : M.Knows) (K.Value >= 2 ? Saw : Heard) += (K.Value >= 2 ? (Saw.IsEmpty() ? TEXT("") : TEXT("+")) : (Heard.IsEmpty() ? TEXT("") : TEXT("+"))) + K.Key.ToString(); if (!Saw.IsEmpty()) ClientCommand(FString::Printf(TEXT("mem:%s:%s"), *M.Id.ToString(), *Saw)); if (!Heard.IsEmpty()) ClientCommand(FString::Printf(TEXT("mem:%s:%s:told"), *M.Id.ToString(), *Heard)); }
	for (const FPromiseRecord& P : St->S->Promises) if (P.State == 0) ClientCommand(TEXT("promise:") + P.Id.ToString()); ALanternController* H = HostOf(this); const FVector At = H && H->W() ? H->W()->GetActorLocation() + H->W()->GetActorRightVector() * 110 + FVector(0, 0, 30) : FVector(0, 11700, 1500); ClientStart(St->S->Day, St->S->Hour, St->S->Weather, At); if (H) H->Toast(TEXT("Somebody with a lantern is coming down the path to meet you."), 6);
}
void ALanternController::ClientVars_Implementation(const TArray<FName>& V, const TArray<int32>& N) { for (int32 i = 0; i < V.Num(); ++i) S()->S->Vars.Add(V[i], N[i]); }
void ALanternController::ClientStart_Implementation(int32 Day, float Hour, FName Weather, FVector Where)
{
	ULanternStory* St = S(); St->S->Day = Day; St->S->Hour = Hour; St->S->Weather = Weather; St->S->Vars.Add(TEXT("opening"), 1); St->S->Light = 80; bWaiting = false; bStarted = true; St->ShareVar = [this](FName V, int32 N) { ServerVar(V, N); }; St->ShareCommand = [this](const FString& X) { ServerCommand(X); };
	Lands()->UpdateStory(); Lands()->SoreR = Lands()->SoreGoal; Lands()->HollowAll = Lands()->HollowGoal; if (Lands()->Listener) Lands()->Listener->Refresh(); for (AFolk* F : Lands()->People) F->Place(); if (W()) { W()->bLocked = false; W()->PutAt(Where, 0); W()->Dress(); } Told.Reset(); TellQueue.Reset(); Open(EScreen::Play); Tell({ TEXT("Somebody left a door open for you. You may stay as long as you like. Your own journey is waiting where you left it.") });
}

// ---- small news
void ALanternController::ServerVar_Implementation(FName V, int32 N) { S()->Hear(V, N); Lands()->UpdateStory(); }
void ALanternController::ClientVar_Implementation(FName V, int32 N) { if (bWaiting) { S()->S->Vars.Add(V, N); return; } S()->Hear(V, N); Lands()->UpdateStory(); }
void ALanternController::ServerCommand_Implementation(const FString& X) { S()->HearCommand(X); }
void ALanternController::ClientCommand_Implementation(const FString& X) { S()->HearCommand(X); }
void ALanternController::TellAll(const TArray<FString>& L) { Tell(L); if (GetNetMode() == NM_Client) ServerTell(L); else if (bHosting) EachGuest([&](ALanternController* C) { C->ClientTell(L); }); }
void ALanternController::ServerTell_Implementation(const TArray<FString>& L) { if (ALanternController* H = HostOf(this)) { H->Tell(L); H->EachGuest([&](ALanternController* C) { C->ClientTell(L); }, this); } }
void ALanternController::ClientTell_Implementation(const TArray<FString>& L) { Tell(L); }
void ALanternController::ShareLevel(FName T, float X) { if (GetNetMode() == NM_Client) ServerLevel(T, X); else if (bHosting) EachGuest([&](ALanternController* C) { C->ClientLevel(T, X); }); }
void ALanternController::ServerLevel_Implementation(FName T, float X) { Lands()->Way->SetLevel(T, X); if (ALanternController* H = HostOf(this)) H->EachGuest([&](ALanternController* C) { C->ClientLevel(T, X); }, this); }
void ALanternController::ClientLevel_Implementation(FName T, float X) { Lands()->Way->SetLevel(T, X); }
void ALanternController::ClientTime_Implementation(float Hour, float Sore, float Vigil, const TArray<FVector_NetQuantize>& Q)
{
	if (bWaiting || !Lands()) return; if (FMath::Abs(S()->S->Hour - Hour) > .05f) S()->S->Hour = Hour; ALongWay* Y = Lands()->Way; if (Vigil >= 0 && Y->VigilT >= 0) Y->VigilT = Vigil; for (int32 i = 0; i < Q.Num() && i < Y->Creeps.Num(); ++i) Y->Creeps[i]->Heard = Q[i];
}
