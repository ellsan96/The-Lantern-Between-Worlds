#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "InputCoreTypes.h"
#include "LanternTest.generated.h"
/** Plays the game by itself (-LanternTest) and writes what worked into Saved/LanternTest. */
UCLASS() class LANTERN_API ALanternTest : public AActor
{
	GENERATED_BODY()
public:
	ALanternTest(); virtual void Tick(float Dt) override; virtual void BeginPlay() override;
private:
	struct FStep { FString Name; float Wait; TFunction<void()> Do; TFunction<bool()> Until; }; TArray<FStep> Steps; int32 At = 0; float Left = 3; int32 Good = 0, Bad = 0; FVector Keep; float KeepZ = 0; int32 Frames = 0; float Secs = 0, Worst = 0;
	FString Trail; FRandomStream Dice; int32 Turns = 0, Loads = 0, Stuck = 0, Lonely = 0, Endless = 0, Since = 0, Part = 0, Tries = 0; void Player(); void Turn(); void Follow(); void Finish(); FString Same, Last; int32 SameN = 0, Miss = 0; bool Reload(); void Chat(FName Who);
	void Check(bool b, const FString& W); void Say(const FString& X); void Shot(const FString& N); void Go(const TCHAR* Spot, float Yaw = 0, float Pitch = -12, FVector Off = FVector::ZeroVector); void Add(const FString& N, float W, TFunction<void()> F) { Steps.Add({ N, W, MoveTemp(F), nullptr }); } void When(const FString& N, TFunction<bool()> U, float W, TFunction<void()> F) { Steps.Add({ N, W, MoveTemp(F), MoveTemp(U) }); } void Film(); void FilmTick(float Dt); int32 Roll = -1, Pic = -1, Taken = 0; UPROPERTY() TObjectPtr<class ACameraActor> Eye; TSet<FKey> Held; TMap<FKey, int32> HeldFor; int32 Dropped = 0; void Together(); void Stand(); FString Lost; FString Dir = TEXT("LanternTest"); FString Role; float Waited = 0; class ALanternController* C() const; class AWanderer* W() const; class ULanternStory* S() const; class ABetweenlands* L() const; bool TalkRun(const TCHAR* Npc, const TArray<FString>& Picks); void Key(const FKey& K, bool bDown); class AThing* Thing(const TCHAR* Id) const; class ABeast* Beast(const TCHAR* Id) const;
};
