#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "LongWay.generated.h"
class AThing; class AWanderer; class ABetweenlands; class ULanternStory; class UStaticMeshComponent; class ALanternController;

/** A thing of the Hollow that moves. Root: only while nobody looks. Doll: guards a memory, and can be sung to sleep. */
UCLASS() class LANTERN_API ACreep : public AActor
{
	GENERATED_BODY()
public:
	ACreep(); virtual void Tick(float Dt) override; bool bDoll = false; FVector Home; float Nap = 0; bool bMoving = false; FVector Heard = FVector::ZeroVector; UPROPERTY() TObjectPtr<UStaticMeshComponent> Body; UPROPERTY() TObjectPtr<ABetweenlands> Lands; void GoHome();
private:
	float Phase = 0, Cry = 0;
};
/** The last chapters: the vigil at the Sanctuary, the fall, the five trials of the way back, and the ember. */
UCLASS() class LANTERN_API ALongWay : public AActor
{
	GENERATED_BODY()
public:
	ALongWay(); virtual void BeginPlay() override; virtual void Tick(float Dt) override;
	FString Prompt(const AThing* T) const; void Use(AThing* T, AWanderer* W); bool Shown(const AThing* T) const; void Refresh(); void Pulse(AWanderer* W); void Lull(float Time); void Fall(); void Caught(ACreep* C);
	bool Fallen() const; int32 Stage() const; FVector Check; float VigilT = -1; static constexpr float VigilLong = 100; float Level(const AThing* T) const; void SetLevel(FName Id, float X); bool Host() const;
	UPROPERTY() TObjectPtr<ABetweenlands> Lands; UPROPERTY() TArray<TObjectPtr<AThing>> Parts; UPROPERTY() TArray<TObjectPtr<ACreep>> Creeps;
private:
	TMap<FName, float> L; float Quiet = 0, Sunk = 0, Gust = 0, Hum = 0, LastBeat = -99, CheckAge = 0; int32 QuietLine = 0, VigilLine = 0, Was = -1; bool bGarden = false; TSet<FName> Warmed;
	ULanternStory* S() const; ALanternController* C() const; void Step(int32 To); AThing* Put(FName Group, int32 N, const FString& Id, const FString& Model, FVector P, float Yaw, float Scale, float Up = 0); int32 Got(FName Group) const; void Vigil(AWanderer* W, float Dt); void Way(AWanderer* W, float Dt); void Garden();
};
