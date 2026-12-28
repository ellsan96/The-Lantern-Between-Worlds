// A made-up player (-LanternStory): walks where the notebook points, gives random answers, and closes and reopens the game all the time.
#include "LanternTest.h"
#include "Betweenlands.h"
#include "Folk.h"
#include "LanternStory.h"
#include "Things.h"
#include "Wanderer.h"
#include "LongWay.h"
#include "UnrealClient.h"
#include "Camera/CameraActor.h"
#include "Kismet/GameplayStatics.h"
#include "HAL/FileManager.h"
#include "Misc/Paths.h"

void ALanternTest::Chat(FName Who)
{
	AFolk* F = L()->Folk(Who); if (!F || !F->CanTalk()) return; C()->Talk(Who, F);
	for (int32 i = 0; i < 500 && C()->Screen == EScreen::Talk; ++i) { if (C()->bAsk) C()->Pick(Dice.RandHelper(C()->Offered.Num())); else C()->Advance(); } if (C()->Screen == EScreen::Talk) { Say(TEXT("INFO a conversation without an end: ") + Who.ToString()); ++Endless; C()->EndTalk(); }
}
/** Loads, then really presses the walk key. Tries four directions, because the saved spot may face a wall. */
bool ALanternTest::Reload()
{
	if (Part == 0) return false; Left = 1.9f;
	if (Part == 1) { if (C()->Screen != EScreen::Title) ++Stuck; C()->Continue(); Part = 2; Tries = 0; return true; }
	if (Part == 2) { Keep = W()->GetActorLocation(); C()->SetControlRotation(FRotator(-10, Tries * 90.f, 0)); Key(EKeys::W, true); Part = 3; Left = .7f; return true; }
	Key(EKeys::W, false); const bool bGo = FVector::Dist2D(Keep, W()->GetActorLocation()) > 120; if (!bGo && ++Tries < 4) { Part = 2; Left = .05f; return true; } if (!bGo) { ++Stuck; Say(FString::Printf(TEXT("INFO cannot walk after loading at %s, locked %d"), *Keep.ToString(), int32(W()->bLocked))); } ++Loads; Part = 0; Left = .05f; return true;
}
void ALanternTest::Turn()
{
	if (Reload()) return; if (S()->V(TEXT("act")) >= 2) { Left = 0; return; } ++Turns; Left = .06f; auto Q = [this](const TCHAR* N) { return S()->V(FName(*(FString(TEXT("quest.")) + N))); };
	if (C()->Screen != EScreen::Play) { if (C()->Screen == EScreen::Cine) C()->NextShot(); else if (C()->Screen == EScreen::Craft) Follow(); else if (C()->FadeA <= 0) C()->Open(EScreen::Play); return; }
	if (++Since >= 11 && C()->CanSave()) { Since = 0; C()->SaveNow(false); C()->QuitToTitle(); Part = 1; Left = 1.9f; return; }
	S()->S->Hour += .8f; if (S()->S->Hour >= 24) { S()->S->Hour -= 24; S()->NewDay(); } for (AFolk* F : L()->People) F->Place(); S()->S->Light = 100;
	const FString G = C()->Goal(); FVector P; const bool bAt = C()->GoalSpot(P); if (G.IsEmpty()) ++Lonely; if (G.Contains(TEXT("indoors")) && S()->S->Hour > 8 && S()->S->Hour < 17) { ++Lonely; Say(FString::Printf(TEXT("INFO nobody needs anything at %.1f o'clock on day %d, %d done"), S()->S->Hour, S()->S->Day, S()->V(TEXT("quests.done")))); }
	if (Dice.FRand() < .35f) { Chat(S()->PeopleOrder[Dice.RandHelper(S()->PeopleOrder.Num())]); return; }
	(void)bAt; Follow();
}
/** Answers whatever is being asked, until the talk is over. */
void ALanternTest::Finish() { for (int32 i = 0; i < 500 && C()->Screen == EScreen::Talk; ++i) { if (C()->bAsk) C()->Pick(Dice.RandHelper(C()->Offered.Num())); else C()->Advance(); } }
/** Goes to the marker and does only what the notebook says. Knows nothing about the story. */
void ALanternTest::Follow()
{
	Left = .35f; ULanternStory* St = S(); auto Q = [St](const TCHAR* N) { return St->V(FName(*(FString(TEXT("quest.")) + N))); };
	if (C()->Screen == EScreen::Cine) { C()->NextShot(); return; } if (C()->Screen == EScreen::Craft) { const TCHAR* I = Q(TEXT("chime")) == 1 ? TEXT("chime") : TEXT("basket"); const auto& R = ALanternController::Recipes(); for (int32 i = 0; i < R.Num(); ++i) if (FString(R[i].Item) == I) C()->Craft(i); C()->Open(EScreen::Play); return; } if (C()->Screen == EScreen::Talk) { Finish(); return; } if (C()->Screen != EScreen::Play || W()->bLocked || C()->FadeA > .1f) return;
	const FString G = C()->Goal(); if (G != Last) { Last = G; Say(FString::Printf(TEXT("INFO   %d. "), Turns) + G.Replace(TEXT("\n"), TEXT(" ")).Left(150)); } FVector P; if (!C()->GoalSpot(P)) return; FString Now = G; for (const auto& K : St->S->Vars) Now += FString::FromInt(K.Value); Now += P.ToCompactString() + FString::FromInt(St->S->Day * 24 + int32(St->S->Hour));
	if (Now == Same) { if (++SameN == 25) { ++Miss; Say(TEXT("INFO the marker leads nowhere: ") + G.Replace(TEXT("\n"), TEXT(" "))); } } else { Same = Now; SameN = 0; }
	const bool bDark = L()->Way->Fallen(); Key(EKeys::F, bDark && Q(TEXT("way")) != 5); if (bDark || L()->Way->VigilT >= 0) St->S->Light = 95; if (L()->Way->VigilT > 12) L()->Way->VigilT = FMath::Max(L()->Way->VigilT, 96.f);
	if (W()->bSitting) { if (Q(TEXT("way")) == 5) { Left = 1; return; } W()->Sit(false); }
	if (Q(TEXT("sore")) == 2 && G.Contains(TEXT("bell"))) { if (FVector::Dist2D(P, W()->GetActorLocation()) > 1000) W()->PutAt(P + FVector(-600, 0, 120), 0); W()->Pulse(); Left = 2.6f; return; }
	if (Q(TEXT("fish")) == 2 && G.Contains(TEXT("rising air"))) { if (Held.Contains(EKeys::SpaceBar)) { Left = .5f; return; } W()->PutAt(P, 0); Key(EKeys::SpaceBar, true); Left = 1; return; } if (Held.Contains(EKeys::SpaceBar)) { Key(EKeys::SpaceBar, false); W()->PutAt(P + FVector(0, 0, 60), 0); Left = .8f; return; }
	for (int32 i = 0; i < 6; ++i) { const FVector O = FRotator(0, i * 60, 0).Vector() * 105; W()->PutAt(P + O + FVector(0, 0, 60), (-O).Rotation().Yaw); C()->FindNear(); if (C()->Near && FVector::Dist2D(C()->Near->GetActorLocation(), P) < 70) { if (AFolk* F = Cast<AFolk>(C()->Near)) Chat(F->Id); else { C()->Use(); Finish(); } return; } }
	if (Q(TEXT("home")) == 2 || Q(TEXT("lost")) == 2) Left = 1.2f; if (G.Contains(TEXT("sunken door"))) Left = 1;
}
void ALanternTest::Player()
{
	FString Only; FParse::Value(FCommandLine::Get(), TEXT("Only="), Only); Dir = TEXT("LanternStory") + Only; S()->Slot = TEXT("LanternStory") + Only; IFileManager::Get().Delete(*(FPaths::ProjectSavedDir() / Dir / TEXT("result.txt")));
	// Sara's own journey, as it was when it stopped. The copy is only there on the computer the game is made on.
	if (Only.IsEmpty() && UGameplayStatics::DoesSaveGameExist(TEXT("LanternOld_A"), 0)) { Add(TEXT("old"), 1.9f, [this]() { C()->QuitToTitle(); Part = 1; }); Add(TEXT("old0"), .1f, [this]() { S()->Slot = TEXT("LanternOld"); }); for (int32 i = 0; i < 10; ++i) Add(TEXT("old1"), .1f, [this]() { if (!Reload()) Left = 0; }); Add(TEXT("old2"), .3f, [this]() { int32 n = 0; for (FName I : S()->PeopleOrder) n += C()->Asks(I); FVector P; Check(Loads == 1 && Stuck == 0, TEXT("the old journey opens and the player walks")); Check(n > 0 && C()->GoalSpot(P), FString::Printf(TEXT("the old journey goes on: %d people ask. %s"), n, *C()->Goal())); S()->Slot = TEXT("LanternStory"); }); }
	auto Fresh = [this](const FString& Name, TFunction<void()> Set, TFunction<bool()> Done, int32 N) { Add(TEXT("fresh"), 2.2f, [this]() { Key(EKeys::F, false); Key(EKeys::SpaceBar, false); Dice.Initialize(7); Turns = SameN = Miss = Lonely = 0; Same.Reset(); C()->StartNew(); }); Add(TEXT("fresh1"), .4f, [this, Set]() { S()->Set(TEXT("opening"), 1); C()->Close(); S()->DoText(TEXT("has.light=1,quest.home=100")); for (FName I : S()->PeopleOrder) S()->Set(FName(*(TEXT("met.") + I.ToString())), 1); W()->Dress(); S()->S->Hour = 9; Set(); });
		for (int32 i = 0; i < N; ++i) Add(TEXT("follow"), .3f, [this, Done]() { if (Done()) { Left = 0; return; } ++Turns; S()->S->Light = FMath::Max(S()->S->Light, 60.f); S()->S->Hour += .12f; if (S()->S->Hour >= 24) { S()->S->Hour -= 24; S()->NewDay(); } if (W()->bSitting) S()->S->Hour = FMath::Min(23.9f, S()->S->Hour + 1); Follow(); }); Add(TEXT("followed"), .1f, [this, Name, Done]() { Check(Done() && Miss == 0, FString::Printf(TEXT("only following the marker: %s, %d steps%s"), *Name, Turns, Done() ? TEXT("") : *(TEXT(". Stopped at: ") + C()->Goal().Replace(TEXT("\n"), TEXT(" "))))); }); };
	for (const TCHAR* N : { TEXT("bell"), TEXT("quiet"), TEXT("fish"), TEXT("lamps"), TEXT("lost"), TEXT("chime"), TEXT("errand") }) { const FString I = N; if (Only != I) continue; Fresh(I, [this, I]() { for (int32 i = 0; i < S()->Quests.Num(); ++i) if (S()->Quests[i].Id == FName(*I)) S()->Set(TEXT("pinned"), i + 1); S()->Generate(FName(*I)); for (const FQuest& Q : S()->Quests) S()->Set(FName(*(TEXT("offer.") + Q.Id.ToString())), Q.Id == FName(*I)); }, [this, I]() { const FName O(*(TEXT("offer.") + I)); const int32 X = S()->V(FName(*(TEXT("quest.") + I))); for (const FQuest& Q : S()->Quests) if (const FName N(*(TEXT("offer.") + Q.Id.ToString())); N != O && S()->V(N)) S()->Set(N, 0); S()->Set(TEXT("quests.done"), 1); if (X == (I == TEXT("chime") ? 1 : 3) && (I == TEXT("chime") || I == TEXT("quiet")) && !S()->V(TEXT("item.basket")) && !S()->V(TEXT("item.chime")) && S()->S->Hour < 19) { S()->S->Hour = 19.2f; for (AFolk* F : L()->People) F->Place(); } if (!X && !S()->V(O) && C()->Screen == EScreen::Play) S()->Set(O, 1); return X >= 100; }, 110); }
	if (Only == TEXT("walk"))
	{
		Fresh(TEXT("walk"), [this]() { S()->DoText(TEXT("quest.fish=1")); FVector P; S()->Spot(TEXT("mill"), P); W()->PutAt(P, 40); }, []() { return true; }, 0); Add(TEXT("settle"), 2, []() {}); Add(TEXT("pic"), 1.5f, [this]() { FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir() / Dir / TEXT("walk_start.png"), true, false); });
		for (int32 k = 0; k < 3; ++k)
		{
			Add(TEXT("go"), .1f, [this]() { Turns = 0; });
			for (int32 i = 0; i < 90; ++i) Add(TEXT("walk"), .15f, [this, k]() { AThing* T = L()->Thing(*FString::Printf(TEXT("vane%d"), k)); if (C()->Near == T) { Key(EKeys::W, false); Left = 0; return; } ++Turns; FVector D = T->Base - W()->GetActorLocation(); C()->SetControlRotation(FRotator(-10, D.Rotation().Yaw, 0)); Key(EKeys::W, true); });
			Add(TEXT("there"), .5f, [this, k]() { Key(EKeys::W, false); AThing* T = L()->Thing(*FString::Printf(TEXT("vane%d"), k)); Check(C()->Near == T, FString::Printf(TEXT("walked to tin fish %d in %.0f s and it says: %s"), k, Turns * .15f, *C()->NearText)); });
			Add(TEXT("pic"), 1.5f, [this, k]() { FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir() / Dir / FString::Printf(TEXT("walk_%d.png"), k), true, false); });
		}
	}
	if (Only == TEXT("main")) Fresh(TEXT("the main story from the second chapter to the end"), [this]() { S()->DoText(TEXT("act=2,quest.sore=1")); L()->UpdateStory(); }, [this]() { return S()->V(TEXT("restored")) > 0; }, 330);
	for (int32 k = 0; k < (Only.IsEmpty() ? 6 : 0); ++k)
	{
		Add(TEXT("begin"), 2.2f, [this, k]() { Dice.Initialize(100 + k * 37); Turns = Loads = Stuck = Lonely = Endless = Since = Part = 0; C()->StartNew(); }); Add(TEXT("begin1"), 1, [this, k]() { S()->S->Vars.Add(TEXT("run"), 11 + k * 1301); S()->Set(TEXT("opening"), 1); C()->Close(); });
		for (int32 i = 0; i < 260; ++i) Add(TEXT("turn"), .06f, [this]() { Turn(); });
		Add(TEXT("told"), .1f, [this, k]() { Check(S()->V(TEXT("act")) >= 2, FString::Printf(TEXT("player %d reaches the second chapter: %d turns, day %d, %d requests done%s"), k + 1, Turns, S()->S->Day, S()->V(TEXT("quests.done")), S()->V(TEXT("act")) >= 2 ? TEXT("") : *(TEXT(". Stopped at: ") + C()->Goal()))); Check(Stuck == 0 && Loads > 0, FString::Printf(TEXT("player %d walks after each of %d loads"), k + 1, Loads)); Check(Lonely == 0 && Endless == 0, FString::Printf(TEXT("player %d always has something to do in the daytime (%d times not)"), k + 1, Lonely)); });
	}
}
