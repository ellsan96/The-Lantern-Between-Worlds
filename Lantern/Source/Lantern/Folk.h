#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Folk.generated.h"
class UClayRig; class UCapsuleComponent; class ABetweenlands; class AWanderer; class ULanternStory; struct FPersona;

/** Somebody who lives here: keeps a day of their own, walks the paths, notices the player, talks with neighbours. */
UCLASS() class LANTERN_API AFolk : public AActor
{
	GENERATED_BODY()
public:
	AFolk(); virtual void BeginPlay() override; virtual void Tick(float Dt) override;
	FName Id; UPROPERTY() TObjectPtr<UClayRig> Rig; UPROPERTY() TObjectPtr<UCapsuleComponent> Cap; UPROPERTY() TObjectPtr<ABetweenlands> Lands;
	bool bPlan = true, bTalking = false, bFollow = false, bInside = false; void Place(); bool CanTalk() const; const FPersona* P() const; FName Act = TEXT("stand"), Goal; void Bark(const FString& X, float T = 4); FString BarkText; float BarkLeft = 0; void Voice(); bool Arrived() const { return Way.IsEmpty(); }
private:
	TArray<FVector> Way; FVector Seat; float SeatYaw = 0, BarkIn = 6, ChatIn = 3, Stuck = 0; int32 Greeted = -1; void Plan(); void Walk(float Dt); ULanternStory* S() const;
};
/** Small lives: grazers, rolling seeds, moths, crabs, cloudlings, ringlets. */
UCLASS() class LANTERN_API ABeast : public AActor
{
	GENERATED_BODY()
public:
	ABeast(); virtual void BeginPlay() override; virtual void Tick(float Dt) override;
	FName Kind, Id; FVector Home; float Range = 600; bool bFollow = false; UPROPERTY() TObjectPtr<UClayRig> Rig; UPROPERTY() TObjectPtr<ABetweenlands> Lands; FString Prompt() const; void Use(AWanderer* W); void Lit(AWanderer* W); bool Here() const;
private:
	FVector To, Vel = FVector::ZeroVector; float Wait = 0, Watch = 0, Phase = 0, Scare = 0; ULanternStory* S() const; void Go(const FVector& T, float Sp, float Dt); void Special(AWanderer* W, float D);
};
/** What the Hollow made out of something that was waiting for a bell. Not an enemy: it hunts light because it is afraid. */
UCLASS() class LANTERN_API AListener : public AActor
{
	GENERATED_BODY()
public:
	AListener(); virtual void BeginPlay() override; virtual void Tick(float Dt) override; void Refresh(); void Pulse(AWanderer* W); void HearBell(); void Distract(const FVector& At); bool Calm() const; bool Here() const; FString Prompt() const; void Use(AWanderer* W);
	UPROPERTY() TObjectPtr<UClayRig> Rig; UPROPERTY() TObjectPtr<ABetweenlands> Lands; int32 Beats = 0; float Hush = 0;
private:
	FVector To; float LastBeat = -99, Lure = 0, Noise = 4, Wait = 0; int32 Leg = 0; bool bChasing = false; ULanternStory* S() const;
};
