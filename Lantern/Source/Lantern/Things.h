#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Things.generated.h"
class AWanderer; class ABetweenlands; class UStaticMeshComponent; class UPointLightComponent; class ULanternStory;

UENUM() enum class EThing : uint8 { Pickup, Bud, Lamp, Stone, Vane, Step, Memory, Spark, Bed, Mural, Bell, Heart, Clapper, Updraft, Hearth, Decor, Gate, Ember, Stall, Wardrobe, Way };
/** Anything in the world that answers to a hand, to light or to sound. */
UCLASS() class LANTERN_API AThing : public AActor
{
	GENERATED_BODY()
public:
	AThing(); virtual void BeginPlay() override; virtual void Tick(float Dt) override;
	FString Prompt() const;			// empty: nothing to do here now
	void Use(AWanderer* W); void Lit(AWanderer* W);	// Lit: light was given by a pulse
	void Refresh(); bool Active() const; float Reach() const { return Kind == EThing::Stall || Kind == EThing::Hearth || Kind == EThing::Mural || Kind == EThing::Ember ? 260 : Kind == EThing::Heart || Group == TEXT("give") ? 330 : Kind == EThing::Way ? 230 : 175; }
	void Ring(bool bByPlayer);
	EThing Kind = EThing::Pickup; FName Id, Group; FString Model; int32 Number = 0; UPROPERTY() TObjectPtr<ABetweenlands> Lands; UPROPERTY() TObjectPtr<UStaticMeshComponent> Body; UPROPERTY() TObjectPtr<UPointLightComponent> Light;
	void Unturn(); float Shown = 0, Hold = 0, Turn = 0; FVector Base; static FString ItemName(const FString& M);
private:
	ULanternStory* S() const; int32 Var(const TCHAR* P = TEXT("")) const; void SetVar(int32 V, const TCHAR* P = TEXT("")); float Bob = 0, Glowing = 0, Clock = 0; int32 Heard = 0, Wrongs = 0, Playing = -1; float PlayClock = 0; FRotator Start; void SetOn(bool b);
	void StonesPlay(); void StonesHear(int32 N);
};
