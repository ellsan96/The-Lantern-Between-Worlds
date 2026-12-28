#pragma once
#include "CoreMinimal.h"
#include "GameFramework/SaveGame.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "LanternStory.generated.h"

/** One thing somebody remembers. NPCs only know what they saw or were told. */
USTRUCT() struct FMemoryRecord
{
	GENERATED_BODY()
	UPROPERTY() FName Id;
	UPROPERTY() TMap<FName, uint8> Knows;	// who -> 2 saw it, 1 was told
	UPROPERTY() int32 Day = 1;
	UPROPERTY() float Hour = 0;
	UPROPERTY() bool bRepaired = false;
};
/** A promise the player made. State: 0 open, 1 kept, 2 broken. */
USTRUCT() struct FPromiseRecord
{
	GENERATED_BODY()
	UPROPERTY() FName Id;
	UPROPERTY() int32 DueDay = 0;
	UPROPERTY() uint8 State = 0;
};
USTRUCT() struct FLook
{
	GENERATED_BODY()
	UPROPERTY() int32 Skin = 0; UPROPERTY() int32 Coat = 0; UPROPERTY() int32 Hat = 0; UPROPERTY() int32 HatColor = 2; UPROPERTY() int32 Cape = 0; UPROPERTY() int32 CapeColor = 1; UPROPERTY() int32 Light = 0; UPROPERTY() int32 Face = 0;
};
/** Everything that has to survive closing the game. Version grows whenever the layout changes; Migrate() brings old saves up to date. */
UCLASS() class ULanternSave : public USaveGame
{
	GENERATED_BODY()
public:
	static constexpr int32 Latest = 2;
	UPROPERTY() int32 Version = 1;
	UPROPERTY() int64 Stamp = 0;
	UPROPERTY() TMap<FName, int32> Vars;
	UPROPERTY() TArray<FMemoryRecord> Memories;
	UPROPERTY() TArray<FPromiseRecord> Promises;
	UPROPERTY() TArray<FString> Diary;
	UPROPERTY() int32 Day = 1;
	UPROPERTY() float Hour = 7.2f;
	UPROPERTY() FTransform Where;
	UPROPERTY() bool bHasPlace = false;
	UPROPERTY() FName Weather = TEXT("clear");
	UPROPERTY() float Light = 60;
	UPROPERTY() FLook Look;
	UPROPERTY() TMap<FName, FName> Orders;	// npc -> place they were asked to go to
};
UCLASS() class ULanternSettings : public USaveGame
{
	GENERATED_BODY()
public:
	UPROPERTY() float Sensitivity = 1; UPROPERTY() bool bInvertY = false; UPROPERTY() float Fov = 80; UPROPERTY() bool bRecenter = true; UPROPERTY() bool bReduceMotion = false;
	UPROPERTY() int32 TextSize = 1; UPROPERTY() float TextBack = .85f; UPROPERTY() bool bHints = true; UPROPERTY() bool bToggleGlow = false; UPROPERTY() bool bToggleGlide = false;
	UPROPERTY() float Master = .9f; UPROPERTY() float Music = .6f; UPROPERTY() float Effects = .9f; UPROPERTY() float Voices = .7f; UPROPERTY() int32 Quality = 2;
	UPROPERTY() TMap<FName, FKey> Keys;
};

struct FCond { FName Var; TCHAR Op = '>'; int32 Value = 0; bool bNot = false; };
struct FEffect { FName Var; TCHAR Op = '='; int32 Value = 1; FString Command; TArray<FString> Args; };
struct FLine { FName Who; FName Mood; FString Text; };	// Who empty: told by the storyteller
struct FChoice { FString Text, Tone; TArray<FCond> If; TArray<FEffect> Do; FName Next; };
struct FNode { FName Id, Npc; int32 Prio = -1; bool bOnce = false; TArray<FCond> If; TArray<FEffect> Do; TArray<FLine> Lines; TArray<FChoice> Choices; FName Next; };
struct FSchedule { float From = 0; FName Spot; FName Act; TArray<FCond> If; };
struct FPersona { FName Id; FString Name, About, Speech; int32 Voice = 0; float Pitch = 1; TArray<FSchedule> Day; TMap<FName, int32> Bonds; TArray<TPair<TArray<FCond>, FString>> Facts, Barks; };
struct FQuestStage { FString Text; FName Spot; };
struct FQuest { FName Id, Who; FString Title, Kind; TArray<FCond> Offer; TArray<FName> Needs; int32 Weight = 1; bool bRepeat = false; TMap<int32, FQuestStage> Stages; TMap<int32, FString> Ends; };
struct FMemoryDef { int32 Weight = 1; bool bPrivate = false; FString Text; };
struct FPromiseDef { FName Npc; int32 Days = 1; FString Text; };
struct FTrigger { FName Id, Spot; float Radius = 5; TArray<FCond> If; TArray<FEffect> Do; TArray<FString> Say; bool bRepeat = false; };
struct FErrand { FName From, To; FString Item, Why, Thanks; };
struct FShot { FVector From, Look; float Time = 4; FString Text; };

DECLARE_MULTICAST_DELEGATE_TwoParams(FOnCommand, const FString&, const TArray<FString>&);
DECLARE_MULTICAST_DELEGATE_TwoParams(FOnFeeling, FName, int32);

/** The memory of the world: story text, relationships, promises, quests and saving. Knows nothing about actors or screens. */
UCLASS() class LANTERN_API ULanternStory : public UGameInstanceSubsystem
{
	GENERATED_BODY()
public:
	virtual void Initialize(FSubsystemCollectionBase& C) override;
	static ULanternStory* Get(const UObject* World);
	UPROPERTY() TObjectPtr<ULanternSave> S;
	UPROPERTY() TObjectPtr<ULanternSettings> Settings;
	UPROPERTY() TMap<FString, TObjectPtr<UObject>> Kept;	// pictures and sounds the screens use

	// ---- content
	TMap<FName, FNode> Nodes; TMap<FName, FPersona> People; TArray<FName> PeopleOrder; TArray<FQuest> Quests; TMap<FName, FMemoryDef> MemoryDefs; TMap<FName, FPromiseDef> PromiseDefs;
	TArray<FTrigger> Triggers; TArray<FErrand> Errands; TMap<FName, TArray<FShot>> Cines; TMap<FName, FString> Texts; TMap<FName, FVector4> Spots; TArray<FString> Problems;
	const FQuest* Quest(FName Id) const { return Quests.FindByPredicate([Id](const FQuest& Q) { return Q.Id == Id; }); }
	FString T(const FString& Key) const { const FString* X = Texts.Find(FName(*Key)); return X ? *X : FString(); }
	FString Fill(const FString& X) const;	// replaces {to}, {item}...
	bool Spot(FName Id, FVector& P, float* Yaw = nullptr) const;

	// ---- state
	int32 V(FName Var) const;
	void Set(FName Var, int32 Value);
	void Add(FName Var, int32 By) { Set(Var, V(Var) + By); }
	bool Test(const TArray<FCond>& C) const;
	int32 Do(const TArray<FEffect>& E);	// returns how the talking NPC took it: above 0 warmly, below 0 badly
	void DoText(const FString& E) { TArray<FEffect> X; ParseEffects(E, X, TEXT("code")); Do(X); }
	void Remember(FName Id, const TArray<FName>& Who, uint8 How = 2);
	uint8 Knows(FName Npc, FName Memory) const;
	void Promise(FName Id); void Keep(FName Id); void Break(FName Id); int32 PromiseState(FName Id) const;	// -1 never made
	void Note(const FString& X);
	FString Feeling(FName Npc) const;	// in words, never in numbers
	const FNode* Opening(FName Npc) const;
	bool Night() const { return S->Hour >= 20.5f || S->Hour < 5.5f; }

	// ---- the quest director
	/** bTop: keep what is already being asked and only fill the empty places. */
	void Direct(bool bTop = false);
	bool Valid(const FQuest& Q, FString* Why = nullptr) const;
	int32 Generate(FName Kind);
	void NewDay();
	void Gossip();
	void CheckContent();

	// ---- saving: two files take turns, so a crash while writing never costs both
	bool HasSave() const; bool Save(); bool Load(); void NewGame(); void SaveSettings(); void Migrate(ULanternSave* X) const;
	FString Slot = TEXT("Lantern");
	FOnCommand OnCommand; FOnFeeling OnFeeling; FSimpleMulticastDelegate OnChanged; FName Talking; TFunction<void(FName, int32)> ShareVar; TFunction<void(const FString&)> ShareCommand; bool bGuest = false, bHushed = false; void Hear(FName Var, int32 Value); void HearCommand(const FString& X); static bool Own(FName Var);

	static void ParseConds(const FString& X, TArray<FCond>& Out, const FString& Where); static void ParseEffects(const FString& X, TArray<FEffect>& Out, const FString& Where);
private:
	void LoadContent(); void LoadPeople(const FString& File); void LoadStory(const FString& File); static TArray<FString>* Trouble;
};
