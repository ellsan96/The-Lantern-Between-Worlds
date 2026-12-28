#include "LanternTest.h"
#include "Betweenlands.h"
#include "Folk.h"
#include "ClayRig.h"
#include "LanternStory.h"
#include "Things.h"
#include "LongWay.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Wanderer.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformMisc.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/CommandLine.h"
#include "Dom/JsonObject.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "InputKeyEventArgs.h"
#include "UnrealClient.h"
#if WITH_EDITOR
#include "ShaderCompiler.h"
#endif
ALanternTest::ALanternTest() { PrimaryActorTick.bCanEverTick = true; }
ALanternController* ALanternTest::C() const { return Cast<ALanternController>(GetWorld()->GetFirstPlayerController()); } AWanderer* ALanternTest::W() const { return C()->W(); } ULanternStory* ALanternTest::S() const { return ULanternStory::Get(this); } ABetweenlands* ALanternTest::L() const { return ABetweenlands::Get(this); }
void ALanternTest::Say(const FString& X) { UE_LOG(LogTemp, Display, TEXT("TEST %s"), *X); FFileHelper::SaveStringToFile(X + LINE_TERMINATOR, *(FPaths::ProjectSavedDir() / Dir / TEXT("result.txt")), FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM, &IFileManager::Get(), FILEWRITE_Append); }
void ALanternTest::Check(bool b, const FString& X) { b ? ++Good : ++Bad; Say((b ? TEXT("PASS ") : TEXT("FAIL ")) + X); }
void ALanternTest::Shot(const FString& N) { FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir() / Dir / N + TEXT(".png"), true, false); }
void ALanternTest::Go(const TCHAR* Sp, float Yaw, float Pitch, FVector Off) { FVector P; if (!S()->Spot(Sp, P)) { Check(false, FString(TEXT("place ")) + Sp); return; } W()->PutAt(P + Off, Yaw); C()->SetControlRotation(FRotator(Pitch, Yaw, 0)); }
/** Talks like a player would: reads every line, then picks the answer that contains the wanted words. */
bool ALanternTest::TalkRun(const TCHAR* Npc, const TArray<FString>& Picks)
{
	AFolk* F = L()->Folk(Npc); C()->Talk(Npc, F); int32 k = 0; for (int32 i = 0; i < 400 && C()->Screen == EScreen::Talk; ++i) { if (C()->bAsk) { int32 Ch = -1; for (int32 q = 0; q < C()->Offered.Num(); ++q) if (Picks.IsValidIndex(k) && C()->Node->Choices[C()->Offered[q]].Text.Contains(Picks[k])) Ch = q; if (Picks.IsValidIndex(k) && Ch < 0) { FString A; for (int32 q : C()->Offered) A += TEXT(" / ") + C()->Node->Choices[q].Text; Say(FString::Printf(TEXT("INFO %s at %s has no answer with '%s':%s"), Npc, *C()->Node->Id.ToString(), *Picks[k], *A)); C()->EndTalk(); return false; } ++k; C()->Pick(Ch < 0 ? C()->Offered.Num() - 1 : Ch); } else C()->Advance(); } if (C()->Screen == EScreen::Talk) { C()->EndTalk(); return false; } return k >= Picks.Num();
}
void ALanternTest::Key(const FKey& K, bool b) {if (b) Held.Add(K); else Held.Remove(K);  C()->InputKey(FInputKeyEventArgs::CreateSimulated(K, b ? IE_Pressed : IE_Released, b ? 1.f : 0.f)); }
AThing* ALanternTest::Thing(const TCHAR* I) const { return L()->Thing(I); }
ABeast* ALanternTest::Beast(const TCHAR* I) const { for (ABeast* B : L()->Beasts) if (B->Id == I) return B; return nullptr; }
void ALanternTest::BeginPlay()
{
	Super::BeginPlay(); if (FParse::Param(FCommandLine::Get(), TEXT("LanternTrailer"))) { S()->Slot = TEXT("LanternTest"); Film(); return; } if (FParse::Value(FCommandLine::Get(), TEXT("Together="), Role)) { Together(); return; } IFileManager::Get().Delete(*(FPaths::ProjectSavedDir() / TEXT("LanternTest/result.txt"))); S()->Slot = TEXT("LanternTest"); for (const TCHAR* E : { TEXT("LanternTest_A"), TEXT("LanternTest_B") }) UGameplayStatics::DeleteGameInSlot(E, 0); const bool bLook = FParse::Param(FCommandLine::Get(), TEXT("LanternLook"));
	Add(TEXT("content"), .1f, [this]() { for (const FString& P : S()->Problems) Say(TEXT("CONTENT ") + P); Check(S()->Problems.IsEmpty(), FString::Printf(TEXT("story files: %d conversations, %d quests, %d places that notice you, %d problems"), S()->Nodes.Num(), S()->Quests.Num(), S()->Triggers.Num(), S()->Problems.Num())); Say(FString::Printf(TEXT("INFO %d props, %d things, %d people, %d beasts"), L()->Instances, L()->Things.Num(), L()->People.Num(), L()->Beasts.Num())); Shot(TEXT("01_title")); });
	Add(TEXT("new"), 2.5f, [this]() { C()->StartNew(); }); Add(TEXT("wardrobe"), 1, [this]() { Check(C()->Screen == EScreen::Wardrobe, TEXT("a new journey opens the wardrobe")); Shot(TEXT("02_wardrobe")); }); Add(TEXT("skip"), 1.5f, [this]() { S()->Set(TEXT("opening"), 1); C()->Close(); Check(C()->Screen == EScreen::Play, TEXT("play starts")); }); Add(TEXT("stand0"), 1, []() {}); Add(TEXT("stand"), .1f, [this]() { Stand(); }); Add(TEXT("first"), .5f, [this]() { Shot(TEXT("03_first")); });
	if (bLook)
	{
		struct FV { const TCHAR* N; const TCHAR* Sp; float Y, P, H; FVector O; }; static const FV V[] = { { TEXT("river1"), TEXT("bridge"), -68, -16, 14, FVector(1150, -5600, 0) }, { TEXT("river2"), TEXT("bridge"), -70, -18, 14, FVector(1900, -8100, 0) }, { TEXT("river3"), TEXT("bridge"), -90, -14, 14, FVector(300, -900, 0) }, { TEXT("river4"), TEXT("bridge"), 100, -14, 14, FVector(-500, 700, 0) }, { TEXT("river5"), TEXT("bridge"), 45, -14, 14, FVector(4300, 9200, 0) }, { TEXT("start"), TEXT("start"), -90, -8, 8.5f, FVector(0, 0, 0) }, { TEXT("meadow"), TEXT("lamp6"), -80, -10, 10, FVector(300, 600, 0) }, { TEXT("village"), TEXT("lamp5"), -90, -8, 11, FVector(300, 200, 0) }, { TEXT("plaza"), TEXT("hearth"), 200, -12, 15, FVector(500, 300, 0) }, { TEXT("bell"), TEXT("bell"), 215, -4, 9, FVector(250, 250, 0) }, { TEXT("nook"), TEXT("nook"), 145, -8, 10, FVector(200, -100, 0) }, { TEXT("dusk"), TEXT("lamp5"), -90, -6, 19.3f, FVector(300, 200, 0) }, { TEXT("night"), TEXT("hearth"), 200, -10, 22.5f, FVector(500, 300, 0) }, { TEXT("woods"), TEXT("mothhome"), 180, -4, 21.5f, FVector(900, 0, 0) }, { TEXT("woodsday"), TEXT("mothhome"), 180, -4, 12, FVector(900, 0, 0) }, { TEXT("pond"), TEXT("pond"), 40, -14, 14, FVector(-300, 0, 0) }, { TEXT("mill"), TEXT("mill"), 200, 4, 16, FVector(700, 0, 0) }, { TEXT("bridge"), TEXT("bridge_w"), -8, -10, 9, FVector(-500, 200, 0) }, { TEXT("sore"), TEXT("sore_edge"), -45, -7, 15, FVector(200, -200, 0) }, { TEXT("sanctuary"), TEXT("sanct_gate"), -90, 4, 18, FVector(0, 600, 0) }, { TEXT("inside"), TEXT("bed"), 60, -16, 12, FVector(0, 0, 0) } };
		for (const FV& X : V) { Add(X.N, 2.2f, [this, X]() { S()->S->Hour = X.H; L()->bFreezeTime = true; for (AFolk* F : L()->People) F->Place(); S()->S->Vars.Add(TEXT("has.light"), 1); W()->Dress(); Go(X.Sp, X.Y, X.P, X.O); }); Add(X.N, .5f, [this, X]() { Shot(FString(TEXT("look_")) + X.N); }); }
		struct FC { const TCHAR* N; float X, Y, Yaw, Far; }; static const FC K[] = { { TEXT("door_bell"), -16, 11, -39, 8.5f }, { TEXT("door_bakery"), 16, 9, -145, 8.5f }, { TEXT("door_house"), 4, 20, -100, 8.5f }, { TEXT("side_house"), 4, 20, -60, 8 }, { TEXT("side_bell"), -16, 11, 15, 8.5f }, { TEXT("flags"), 0, 0, -95, 13 }, { TEXT("flags2"), 0, 0, 20, 12 } };
		for (const FC& X : K) { Add(X.N, 2, [this, X]() { S()->S->Hour = 11; for (AFolk* F : L()->People) F->Place(); const float A = FMath::DegreesToRadians(X.Yaw); W()->PutAt(FVector((X.X + FMath::Cos(A) * X.Far) * 100, -(X.Y + FMath::Sin(A) * X.Far) * 100, 500), 180 - X.Yaw); C()->SetControlRotation(FRotator(-5, 180 - X.Yaw, 0)); }); Add(X.N, .5f, [this, X]() { Shot(FString(TEXT("look_")) + X.N); }); }
		for (int32 i = 0; i < 6; ++i) { Add(TEXT("cape"), .9f, [this, i]() { if (i == 0) { Go(TEXT("lamp6"), -80, -10, FVector(300, 600, 0)); S()->S->Look.Cape = 0; W()->Dress(); } if (i == 3) { S()->S->Look.Cape = 1; W()->Dress(); } Key(EKeys::W, i % 3 != 0); Key(EKeys::LeftShift, i % 3 == 2); if (i % 3 == 0) C()->SetControlRotation(FRotator(-8, C()->GetControlRotation().Yaw + 40, 0)); }); Add(TEXT("cape"), .05f, [this, i]() { Shot(FString::Printf(TEXT("look_cape%d"), i)); }); }
		Add(TEXT("capeend"), .1f, [this]() { Key(EKeys::W, false); Key(EKeys::LeftShift, false); });
		for (int32 i = 0; i < 9; ++i) { Add(TEXT("who"), 1.4f, [this, i]() { if (!L()->People.IsValidIndex(i)) return; AFolk* F = L()->People[i]; const FVector P = F->GetActorLocation() + F->GetActorForwardVector() * 330; W()->PutAt(P, (F->GetActorLocation() - P).Rotation().Yaw + 14); C()->SetControlRotation(FRotator(-9, (F->GetActorLocation() - P).Rotation().Yaw + 14, 0)); }); Add(TEXT("who"), .3f, [this, i]() { Shot(FString::Printf(TEXT("look_who%d"), i)); }); }
		Add(TEXT("fallen"), 9, [this]() { S()->DoText(TEXT("fallen=1")); L()->UpdateStory(); S()->S->Hour = 15; Go(TEXT("lamp5"), -90, -8, FVector(300, 200, 0)); }); Add(TEXT("fallen2"), .5f, [this]() { Shot(TEXT("look_fallen")); });
	}
	else if (FParse::Param(FCommandLine::Get(), TEXT("LanternStory"))) Player();
	else
	{
#include "LanternTestSteps.inl"
	}
	if (!bLook) Add(TEXT("always"), .1f, [this]() { Check(Lost.IsEmpty(), TEXT("there was always something to do") + Lost); });
	Add(TEXT("end"), .5f, [this]() { Say(FString::Printf(TEXT("INFO held keys lost to another window: %d times"), Dropped)); Say(FString::Printf(TEXT("INFO average %.1f frames per second, longest frame %.0f ms"), Frames / FMath::Max(.01f, Secs), Worst * 1000)); Say(FString::Printf(TEXT("DONE %d passed, %d failed"), Good, Bad)); }); Add(TEXT("quit"), 1, []() { FPlatformMisc::RequestExit(false); });
}
void ALanternTest::Tick(float Dt)
{
	Super::Tick(Dt); if (C()) for (const FKey& K : Held.Array()) if (!C()->IsInputKeyDown(K)) { if (HeldFor.FindOrAdd(K) > 1) ++Dropped; HeldFor.Add(K, 0); C()->InputKey(FInputKeyEventArgs::CreateSimulated(K, IE_Pressed, 1.f)); } else ++HeldFor.FindOrAdd(K); if (Roll >= 0) { FilmTick(Dt); return; }
#if WITH_EDITOR
	if (GShaderCompilingManager && GShaderCompilingManager->IsCompiling() && At < 2) { Left = 2; return; }
#endif
	if (At > 3) { ++Frames; Secs += Dt; Worst = FMath::Max(Worst, Dt); } Left -= Dt; if (Left > 0 || At >= Steps.Num()) return; if (Steps[At].Until && !Steps[At].Until()) { Waited += Dt; if (Waited < 45) return; Check(false, Steps[At].Name + TEXT(" (waited 45 seconds)")); } Waited = 0; const FStep X = Steps[At++]; Left = X.Wait; X.Do(); if (At > 6 && C() && C()->Screen == EScreen::Play && !S()->V(TEXT("restored")) && C()->Goal().IsEmpty() && Lost.Len() < 300) Lost += TEXT(" nothing at ") + X.Name;
}

/** Is the ground where it looks like it is, and does everybody stand on it? */
void ALanternTest::Stand()
{
	FString J; TSharedPtr<FJsonObject> O; FFileHelper::LoadFileToString(J, *(FPaths::ProjectContentDir() / TEXT("Data/layout.json"))); FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(J), O); float Most = 0, Sum = 0; int32 N = 0; for (const TCHAR* M : { TEXT("Grass0"), TEXT("Flower0"), TEXT("LampPost"), TEXT("Fence") }) { const auto& L = O->GetObjectField(TEXT("props"))->GetArrayField(M); for (int32 i = 0; i < L.Num(); i += FMath::Max(1, L.Num() / 400)) { const auto& A = L[i]->AsArray(); FVector P(A[0]->AsNumber() * 100, -A[1]->AsNumber() * 100, A[2]->AsNumber() * 100); const float Z = P.Z; if (!Clay::Floor(GetWorld(), P, 200, 400)) continue; const float D = FMath::Abs(P.Z - Z); Sum += D; Most = FMath::Max(Most, D); ++N; } }
	Check(N > 500 && Most < 14, FString::Printf(TEXT("the ground is where it looks: %d places, %.1f cm off on average, %.1f at most"), N, Sum / FMath::Max(1, N), Most));
	const float Was = S()->S->Hour; FString Bad_; int32 Seen = 0; for (float H : { 7.f, 9.f, 10.5f, 11.5f, 13.f, 15.f, 18.f, 20.f }) { S()->S->Hour = H; for (AFolk* F : L()->People) { F->Place(); if (!F->CanTalk()) continue; ++Seen; const FVector A = F->GetActorLocation(); FVector P = A - FVector(0, 0, 60); Clay::Floor(GetWorld(), P, 150); FCollisionQueryParams Q; Q.AddIgnoredActor(F); Q.AddIgnoredActor(W()); const bool bIn = GetWorld()->OverlapBlockingTestByChannel(A + FVector(0, 0, 18), FQuat::Identity, ECC_WorldStatic, FCollisionShape::MakeCapsule(26, 44), Q); if (FMath::Abs(P.Z + 60 - A.Z) > 4 || bIn) Bad_ += FString::Printf(TEXT(" %s at %s at %.0f o'clock (%.0f cm%s)"), *F->Id.ToString(), *F->Goal.ToString(), H, A.Z - 60 - P.Z, bIn ? TEXT(", inside something") : TEXT("")); } } S()->S->Hour = Was; for (AFolk* F : L()->People) F->Place();
	Check(Bad_.IsEmpty(), FString::Printf(TEXT("everybody stands on the ground, not in things: %d looked at.%s"), Seen, *Bad_)); Check(!L()->Listener->Here() && L()->Listener->IsHidden(), TEXT("the dark creature is not in the world yet")); const FVector P = W()->GetActorLocation(); FVector G = P; Clay::Floor(GetWorld(), G, 60); Check(FMath::Abs(P.Z - 48 - G.Z) < 6, FString::Printf(TEXT("the player's feet are %.1f cm from the ground"), P.Z - 48 - G.Z)); FVector X; Check(!C()->Goal().IsEmpty() && C()->GoalSpot(X), TEXT("first thing to do: ") + C()->Goal());
}
/** Two copies of the game on one machine. Shared story values named t.* tell each side when to go on. */
void ALanternTest::Together()
{
	static int32 Phase = 0; const bool bHost = Role == TEXT("host"); Dir = TEXT("LanternTogether") / Role; const FString Slot = TEXT("LanternTogether_") + Role; S()->Slot = Slot;
	if (Phase == 0) { IFileManager::Get().Delete(*(FPaths::ProjectSavedDir() / Dir / TEXT("result.txt"))); for (const TCHAR* E : { TEXT("_A"), TEXT("_B") }) UGameplayStatics::DeleteGameInSlot(Slot + E, 0); }
	auto Friend = [this]() { return AWanderer::Friend(this); }; auto V = [this](const TCHAR* X) { return S()->V(X); };
	auto Begin = [this]() { Add(TEXT("new"), 2.5f, [this]() { C()->StartNew(); }); Add(TEXT("skip"), 1.5f, [this]() { S()->Set(TEXT("opening"), 1); S()->Set(TEXT("has.light"), 1); C()->Close(); }); };
	if (bHost)
	{
		Begin(); Add(TEXT("open"), 1, [this]() { S()->DoText(TEXT("trust.orla+3")); Go(TEXT("hearth"), 0, -12, FVector(300, 0, 0)); S()->S->Hour = 15; W()->Dress(); C()->SaveNow(false); Check(C()->OpenDoor(), TEXT("the door opens at ") + C()->DoorText()); });
		When(TEXT("a guest arrives"), [V, Friend]() { return V(TEXT("t.here")) && Friend(); }, 1.5f, [this, Friend]() { Check(Friend() && FVector::Dist(Friend()->GetActorLocation(), W()->GetActorLocation()) < 600, TEXT("the guest stands next to the host")); C()->SetControlRotation((Friend()->GetActorLocation() - W()->GetActorLocation()).Rotation()); });
		Add(TEXT("look"), .5f, [this, Friend]() { Shot(TEXT("1_guest")); Check(Friend()->NetLook.Coat == 3 && Friend()->NetLook.Hat == 2, TEXT("the guest wears their own clothes")); S()->Set(TEXT("t.glow"), 1); });
		When(TEXT("the guest's lantern shines"), [Friend]() { return Friend() && Friend()->Glow > .6f; }, .5f, [this]() { Check(true, TEXT("the guest's lantern shines")); W()->Pulse(); W()->Emote(0); S()->Set(TEXT("t.walk"), 1); Keep = AWanderer::Friend(this)->GetActorLocation(); });
		When(TEXT("the guest walks"), [this, Friend]() { return Friend() && FVector::Dist2D(Friend()->GetActorLocation(), Keep) > 250; }, .5f, [this]() { Check(true, TEXT("the guest walks and the host sees it")); });
		When(TEXT("what the guest does counts for the host"), [V]() { return V(TEXT("trust.pip")) >= 2 && V(TEXT("quest.bell")) == 1; }, .5f, [this]() { Check(true, TEXT("what the guest does counts for the host")); S()->DoText(TEXT("fallen=1,quest.way=6,trust.fenna=0")); L()->UpdateStory(); AThing* A = Thing(TEXT("winch0")); W()->PutAt(A->Base + FVector(-120, 0, 60), 0); });
		When(TEXT("the guest is at the other winch"), [V]() { return V(TEXT("t.winch")) > 0; }, .5f, [this]() { Thing(TEXT("winch0"))->Use(W()); });
		When(TEXT("two people lift the bridge"), [V]() { return V(TEXT("quest.way")) == 7; }, 1, [this]() { Check(true, TEXT("two people lift the bridge")); Shot(TEXT("2_bridge")); S()->Set(TEXT("t.bye"), 1); });
		When(TEXT("the guest goes home"), [Friend]() { return !Friend(); }, 1, [this]() { Check(C()->Screen == EScreen::Play && S()->V(TEXT("trust.pip")) >= 2, TEXT("the host plays on after the guest goes home, and keeps what they did")); });
	}
	else if (GetNetMode() == NM_Client)
	{
		Phase = 2; Left = .5f; When(TEXT("the visit begins"), [this]() { return C() && !C()->bWaiting && W() && C()->Screen == EScreen::Play; }, 1, [this]() { Check(S()->V(TEXT("trust.orla")) == 3, TEXT("the guest hears the host's story")); Check(S()->V(TEXT("mine")) == 0 && S()->bGuest, TEXT("the guest's own journey stays out of it")); Check(FMath::Abs(S()->S->Hour - 15) < 1.5f, TEXT("the same time of day")); S()->Set(TEXT("t.here"), 1); });
		When(TEXT("asked to shine"), [V]() { return V(TEXT("t.glow")) > 0; }, .5f, [this]() { if (const AWanderer* F = AWanderer::Friend(this)) C()->SetControlRotation((F->GetActorLocation() - W()->GetActorLocation()).Rotation()); Key(EKeys::F, true); });
		When(TEXT("the host's call is seen"), [Friend]() { return Friend() && Friend()->Opened() > .1f; }, .3f, [this]() { Check(true, TEXT("the host's call is seen by the guest")); Shot(TEXT("1_host")); });
		When(TEXT("asked to walk"), [V]() { return V(TEXT("t.walk")) > 0; }, 2, [this]() { Key(EKeys::F, false); Key(EKeys::W, true); }); Add(TEXT("walked"), .5f, [this]() { Key(EKeys::W, false); S()->DoText(TEXT("trust.pip+2")); S()->DoText(TEXT("quest.bell=1")); });
		When(TEXT("the dark comes for both"), [this, V]() { return V(TEXT("quest.way")) == 6 && L()->Way->Fallen(); }, 1.5f, [this]() { Check(true, TEXT("the dark comes for both")); AThing* B = Thing(TEXT("winch1")); W()->PutAt(B->Base + FVector(-120, 0, 60), 0); }); Add(TEXT("ready"), 1, [this]() { S()->Set(TEXT("t.winch"), 1); }); Add(TEXT("turn"), 1, [this]() { Thing(TEXT("winch1"))->Use(W()); });
		When(TEXT("the guest sees the bridge"), [this, V]() { return V(TEXT("quest.way")) == 7 && L()->BridgeC->IsVisible(); }, 1, [this]() { Check(true, TEXT("the guest sees the bridge rise")); Shot(TEXT("2_bridge")); });
		When(TEXT("time to go"), [V]() { return V(TEXT("t.bye")) > 0; }, 5, [this]() { C()->QuitToTitle(); }); return;
	}
	else if (Phase == 0)
	{
		Phase = 1; Begin(); Add(TEXT("save"), 1, [this]() { S()->S->Look.Coat = 3; S()->S->Look.Hat = 2; W()->Dress(); S()->Set(TEXT("mine"), 7); Check(S()->Save(), TEXT("the guest has a journey of their own")); }); Add(TEXT("knock"), 60, [this]() { C()->Visit(TEXT("127.0.0.1")); }); Add(TEXT("in"), 1, [this]() { Check(false, TEXT("the host answered")); });
	}
	else
	{
		Add(TEXT("home"), 2.5f, [this]() { Check(C()->Screen == EScreen::Title, TEXT("back at the title")); C()->Continue(); }); Add(TEXT("home2"), 1, [this]() { Check(S()->V(TEXT("mine")) == 7 && S()->V(TEXT("trust.orla")) == 0 && !S()->bGuest, TEXT("the guest's own journey is exactly as it was")); });
	}
	Add(TEXT("end"), .5f, [this]() { Say(FString::Printf(TEXT("INFO held keys lost to another window: %d times"), Dropped)); Say(FString::Printf(TEXT("DONE %d passed, %d failed"), Good, Bad)); }); Add(TEXT("quit"), 1, []() { FPlatformMisc::RequestExit(false); });
}
