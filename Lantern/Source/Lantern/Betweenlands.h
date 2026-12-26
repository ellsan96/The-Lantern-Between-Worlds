#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Betweenlands.generated.h"
class UInstancedStaticMeshComponent; class UStaticMeshComponent; class ULanternStory; class AThing; class AFolk; class ABeast; class AListener; class ALongWay; class AWanderer; class UAudioComponent;

struct FBit { FVector P, V; float Life = 0, Long = 1, Size = 1; };
/** The world itself: sets out everything Blender placed, and runs the sky, the weather and the Hollow. */
UCLASS() class LANTERN_API ABetweenlands : public AActor
{
	GENERATED_BODY()
public:
	ABetweenlands(); virtual void BeginPlay() override; virtual void Tick(float Dt) override;
	static ABetweenlands* Get(const UObject* W);
	void Burst(const FVector& At, int32 N = 14, float Speed = 160, bool bUp = true);
	void Ring(const FVector& At, float Radius);
	float Corruption(const FVector& P) const;	// 0 clean, 1 swallowed
	void SetSore(float Metres) { SoreGoal = Metres * 100; }
	FName Region(const FVector& P) const;
	AFolk* Folk(FName Id) const; AThing* Thing(FName Id) const;
	bool Path(const FVector& From, const FVector& To, TArray<FVector>& Out) const;	// along the village paths
	void UpdateStory();	// puts the world in the state the story says it is in
	void OnCommand(const FString& C, const TArray<FString>& A);
	void ApplySound();
	UPROPERTY() TArray<TObjectPtr<AFolk>> People; UPROPERTY() TArray<TObjectPtr<AThing>> Things; UPROPERTY() TArray<TObjectPtr<ABeast>> Beasts; UPROPERTY() TObjectPtr<AListener> Listener; UPROPERTY() TObjectPtr<ALongWay> Way; UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> BridgeC; float HollowPush = 0;
	float HollowAll = 0, HollowGoal = 0, SoreR = 2700, SoreGoal = 2700; FVector SoreAt; bool bFreezeTime = false; float TimeScale = 1; int32 Instances = 0; float Dark = 0; FName MusicForce;
	static constexpr float DaySeconds = 960;
private:
	UPROPERTY() TObjectPtr<class UDirectionalLightComponent> Sun; UPROPERTY() TObjectPtr<class USkyLightComponent> Sky; UPROPERTY() TObjectPtr<class UExponentialHeightFogComponent> Fog; UPROPERTY() TObjectPtr<class UPostProcessComponent> Post; UPROPERTY() TObjectPtr<UStaticMeshComponent> Dome; UPROPERTY() TObjectPtr<class UMaterialParameterCollection> Mpc;
	UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> BitsI; UPROPERTY() TMap<FName, TObjectPtr<UInstancedStaticMeshComponent>> WeatherI; UPROPERTY() TObjectPtr<UStaticMeshComponent> RingC; UPROPERTY() TObjectPtr<UStaticMeshComponent> Blades;
	UPROPERTY() TArray<TObjectPtr<UAudioComponent>> Music; UPROPERTY() TMap<FName, TObjectPtr<UAudioComponent>> Air; FName MusicNow;
	TArray<FBit> Bits; TArray<FVector> Fall; float RingAge = 9, RingR = 1, Slow = 0, WindNow = 1, RainNow = 0, FogNow = 0, WeatherAge = 0; FVector RingAt; TArray<FVector> NodeP; TArray<TArray<int32>> NodeTo;
	void SetOut(); void SkyTick(float Dt); void WeatherTick(float Dt); void SoundTick(float Dt); ULanternStory* St() const;
};
