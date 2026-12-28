#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/PlayerController.h"
#include "LanternStory.h"
#include "Wanderer.generated.h"
class UClayRig; class USpringArmComponent; class UCameraComponent; class UPointLightComponent; class ABetweenlands; class ULanternStory; class SHud; class AThing; class AFolk; class ABeast; struct FNode; struct FShot; struct FChoice;

/** The Wanderkin: small, light on their feet, carrying a little light. */
UCLASS() class LANTERN_API AWanderer : public ACharacter
{
	GENERATED_BODY()
public:
	AWanderer(); virtual void BeginPlay() override; virtual void Tick(float Dt) override; virtual void Landed(const FHitResult& H) override;
	UPROPERTY() TObjectPtr<UClayRig> Rig; UPROPERTY() TObjectPtr<USpringArmComponent> Boom; UPROPERTY() TObjectPtr<UCameraComponent> Cam; UPROPERTY() TObjectPtr<UPointLightComponent> Lamp; UPROPERTY() TObjectPtr<ABetweenlands> Lands;
	void Dress(); void Move(FVector2D In, bool bRun, bool bJumpHeld, bool bGlowHeld, bool bCrouchHeld); void Hop(); void Pulse(); void Emote(int32 N); void Sit(bool b); void PutAt(const FVector& P, float Yaw); void Fold(const FString& Why); FString LastFold;
	float Opened() const { return Unfold; } bool Mine() const { return IsLocallyControlled(); } virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& O) const override; UPROPERTY(ReplicatedUsing = OnRep_Look) FLook NetLook; UPROPERTY(Replicated) uint8 NetFlags = 0; UPROPERTY(Replicated) uint8 NetGlow = 0; UPROPERTY(Replicated) float NetLight = 60; UFUNCTION() void OnRep_Look() { Dress(); }
	UFUNCTION(Server, Reliable) void ServerLook(const FLook& L); UFUNCTION(Server, Unreliable) void ServerShow(uint8 Flags, uint8 G, float Lt); UFUNCTION(Server, Reliable) void ServerAct(FName What, uint8 Kind); UFUNCTION(NetMulticast, Reliable) void EveryAct(FName What, uint8 Kind); void Act(FName What, uint8 Kind); void Others(float Dt); static AWanderer* Friend(const UObject* World); float ShowAge = 0; bool bToldFriend = false;
	float GlowRadius() const { return 380 + 260 * Glow; } bool HasLight() const; ULanternStory* S() const;
	UPROPERTY() TObjectPtr<UPrimitiveComponent> WallC; float Glow = 0; bool bCareful = false, bRunning = false, bSitting = false, bClimbing = false, bGliding = false, bWet = false, bLocked = false; float Lift = 0;
	static const TArray<TPair<FString, const TCHAR*>>& Skins(); static const TArray<TPair<FString, const TCHAR*>>& Cloth(); static const TArray<TPair<FString, FString>>& Hats(); static const TArray<TPair<FString, FString>>& Capes(); static const TArray<TPair<FString, const TCHAR*>>& Lights(); static const TArray<FName>& Emotes();
private:
	FVector Safe, ClimbN; float SafeAge = 0, StepAcc = 0, PulseWait = 0, Coyote = 0, HopWish = 0, Unfold = 0, ClimbOff = 0; bool bHeld = false; void ClimbTick(FVector2D In, float Dt);
};
UENUM() enum class EScreen : uint8 { Title, Play, Talk, Journal, Pause, Settings, Wardrobe, Craft, Cine, Keys, Confirm, Friends };
/** Reads the hands of the player and decides what is on screen. */
UCLASS() class LANTERN_API ALanternController : public APlayerController
{
	GENERATED_BODY()
public:
	ALanternController(); virtual void BeginPlay() override; virtual void PlayerTick(float Dt) override; virtual void EndPlay(const EEndPlayReason::Type R) override; virtual bool InputKey(const FInputKeyEventArgs& A) override;
	EScreen Screen = EScreen::Title, Back = EScreen::Title; int32 Page = 0; void Open(EScreen E, int32 P = 0); void Close(); AWanderer* W() const; ULanternStory* S() const; ABetweenlands* Lands() const;
	// talking
	void Talk(FName Npc, AFolk* F = nullptr); void Goto(const FNode* N); void Advance(); void Pick(int32 i); void EndTalk(); const FNode* Node = nullptr; int32 Line = 0, Sel = 0; float Typed = 0; TArray<int32> Offered; UPROPERTY() TObjectPtr<AFolk> With; FName TalkTo; FString LineText() const; bool bAsk = false; int32 FeelShown = 0; float FeelAge = 9;
	// scenes, notes and fades
	void Cine(FName N); void NextShot(); void Toast(const FString& T, float Time = 4.5f); void Tell(const TArray<FString>& L); void Fade(TFunction<void()> Mid, const FString& Text = FString(), float Hold = .4f); TArray<FShot> Shots; int32 Shot = -1; float ShotAge = 0; FString ToastText, Told; float ToastLeft = 0, ToldLeft = 0, FadeA = 1, FadeHold = 0; int32 FadeDir = -1; FString FadeText; TArray<FString> TellQueue; FName CineNow; bool bStarted = false;
	// what the hands can reach
	UPROPERTY() TObjectPtr<AActor> Near; FString NearText; void Use(); void FindNear(); void StartNew(); void Continue(); void SaveNow(bool bSay); bool CanSave() const; void QuitToTitle();
	// keys
	bool Down(const TCHAR* A) const; bool Hit(const TCHAR* A) const; FKey Key(const TCHAR* A) const; FString KeyName(const TCHAR* A) const; static const TArray<TPair<FName, TPair<FKey, FKey>>>& Defaults(); FName Rebinding; bool bPad = false; void ApplySettings(); void CheckPlaces(float Dt); FString Goal() const; bool GoalSpot(FVector& P) const; bool Now(FString& X, FVector& P) const; bool Guide(const struct FQuest& Q, int32 St, FString& How, FVector& P) const; bool Asks(FName Who) const; TSharedPtr<SHud> Hud; FString HintText; float HintIdle = 0; void OnCommand(const FString& C, const TArray<FString>& A); void OnFeeling(FName Who, int32 D); bool Craft(int32 i);
	// visiting: the host keeps the story, guests hear about every change
	UFUNCTION(Server, Reliable) void ServerVar(FName V, int32 N); UFUNCTION(Client, Reliable) void ClientVar(FName V, int32 N); UFUNCTION(Server, Reliable) void ServerCommand(const FString& X); UFUNCTION(Client, Reliable) void ClientCommand(const FString& X); UFUNCTION(Server, Reliable) void ServerReady(); UFUNCTION(Client, Reliable) void ClientVars(const TArray<FName>& V, const TArray<int32>& N); UFUNCTION(Client, Reliable) void ClientStart(int32 Day, float Hour, FName Weather, FVector Where); UFUNCTION(Client, Unreliable) void ClientTime(float Hour, float Sore, float Vigil, const TArray<FVector_NetQuantize>& Creeps); UFUNCTION(Server, Reliable) void ServerTell(const TArray<FString>& L); UFUNCTION(Client, Reliable) void ClientTell(const TArray<FString>& L); UFUNCTION(Server, Reliable) void ServerLevel(FName T, float X); UFUNCTION(Client, Reliable) void ClientLevel(FName T, float X);
	void TellAll(const TArray<FString>& L); void ShareLevel(FName T, float X); bool OpenDoor(); void Visit(const FString& Address); FString DoorText() const; bool bHosting = false, bWaiting = false; float TimeAge = 0; FString VisitTo; static constexpr int32 Port = 7793; void EachGuest(TFunction<void(ALanternController*)> F, ALanternController* But = nullptr); virtual void OnRep_Pawn() override; struct FRecipe { FString Item, Name, Text; TMap<FString, int32> Needs; }; static const TArray<FRecipe>& Recipes();
private:
	UPROPERTY() TObjectPtr<class ACameraActor> CineCam; TFunction<void()> FadeMid; float TriggerAge = 0, AutoSave = 0, TimeInPlace = 0, LookAge = 0; bool bGlowOn = false, bGlideOn = false; TSet<FName> Inside; void FrameTalk(); void Mode();
};
UCLASS() class LANTERN_API ALanternGameMode : public AGameModeBase { GENERATED_BODY() public: ALanternGameMode(); virtual void StartPlay() override; };
