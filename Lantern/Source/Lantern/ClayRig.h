#pragma once
#include "CoreMinimal.h"
#include "Components/SceneComponent.h"
#include "ClayRig.generated.h"
class UStaticMeshComponent; class UStaticMesh; class UMaterialInstanceDynamic; class USoundBase;

namespace Clay
{
	LANTERN_API UStaticMesh* Mesh(const FString& Name);
	LANTERN_API USoundBase* Sound(const FString& Name);
	LANTERN_API void Play(const UObject* World, const FString& Name, float Volume = 1, float Pitch = 1);
	LANTERN_API void PlayAt(const UObject* World, const FString& Name, const FVector& At, float Volume = 1, float Pitch = 1);
	LANTERN_API FLinearColor Hex(const TCHAR* H);	// colour as the clay material expects it
	/** Only what people walk on: never the top of a lamp, a bench or a head. */
	LANTERN_API bool Floor(const UWorld* W, FVector& P, float Up = 300, float Down = 3000);
	LANTERN_API bool Ground(const UWorld* W, FVector& P, float Up = 300, float Down = 3000);
	inline float Step(float T, float Rate) { return Rate > 0 ? FMath::FloorToFloat(T * Rate) / Rate : T; }
	extern LANTERN_API float VoiceVolume, EffectVolume;
}
/** A puppet: separate clay parts, posed again a few times a second the way a stop-motion animator would. */
UCLASS() class LANTERN_API UClayRig : public USceneComponent
{
	GENERATED_BODY()
public:
	UClayRig();
	virtual void TickComponent(float Dt, ELevelTick Type, FActorComponentTickFunction* F) override;
	void Build(const FString& Name);
	void Swap(FName Part, const FString& MeshName);	// empty hides the part
	void Tint(FName Part, FLinearColor C, int32 Slot = -1);
	void Param(FName P, float V);
	void Mood(FName M) { if (M != MoodNow) { MoodNow = M; bFace = true; } }
	void Gesture(FName G, float Time = 1.6f) { Act = G; ActLeft = ActLong = Time; }
	void Say(float Time) { TalkLeft = Time; }
	UStaticMeshComponent* Part(FName N) const { const int32 i = Names.IndexOfByKey(N); return i < 0 ? nullptr : Meshes[i].Get(); }
	void Hide(bool b);

	float Rate = 12;		// poses per second; 0 is smooth
	float Speed = 0;		// cm/s
	bool bAir = false, bGlide = false, bSit = false, bSleep = false, bCrouch = false, bClimb = false, bCarry = false;
	float Lean = 0;
	FVector LookAt = FVector::ZeroVector; bool bLook = false;
	float Height = 1, Age = 0;
	FName MoodNow = TEXT("calm"); FString RigName;
private:
	struct FPart { FName N, Par; FVector P; float S = 1; bool bFlip = false; };
	TArray<FPart> Parts; TArray<FName> Names; UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Meshes; UPROPERTY() TArray<TObjectPtr<USceneComponent>> Joints;
	FName Act; float ActLeft = 0, ActLong = 1, TalkLeft = 0, Walk = 0, Blink = 2, Shown = -1, Squash = 0; bool bFace = true, bWasAir = false; FString MouthNow; FRotator Head = FRotator::ZeroRotator;
	void Pose(float T);
	static TSharedPtr<class FJsonObject> Rigs;
};
