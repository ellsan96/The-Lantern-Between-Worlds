// A made-up player (-LanternStory): walks where the notebook points, gives random answers, and closes and reopens the game all the time.
#include "LanternTest.h"
#include "Betweenlands.h"
#include "Folk.h"
#include "LanternStory.h"
#include "Things.h"
#include "Wanderer.h"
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
	if (C()->Screen != EScreen::Play) { if (C()->Screen == EScreen::Cine) C()->NextShot(); else if (C()->FadeA <= 0) C()->Open(EScreen::Play); return; }
	if (++Since >= 11 && C()->CanSave()) { Since = 0; C()->SaveNow(false); C()->QuitToTitle(); Part = 1; Left = 1.9f; return; }
	S()->S->Hour += .8f; if (S()->S->Hour >= 24) { S()->S->Hour -= 24; S()->NewDay(); } for (AFolk* F : L()->People) F->Place(); S()->S->Light = 100;
	auto Make = [this](const TCHAR* I) { const auto& R = ALanternController::Recipes(); for (int32 i = 0; i < R.Num(); ++i) if (FString(R[i].Item) == I && !S()->V(FName(*(FString(TEXT("item.")) + I)))) { for (const auto& N : R[i].Needs) S()->Set(FName(*(FString(TEXT("item.")) + N.Key)), N.Value); C()->Craft(i); } };
	if (Q(TEXT("home")) == 1) { ABeast* B = Beast(TEXT("tumble")); W()->PutAt(B->GetActorLocation() + FVector(-140, 0, 60), 0); B->Use(W()); Left = .5f; return; } if (Q(TEXT("home")) == 2) { Go(TEXT("nest"), 0, -12, FVector(200, 0, 0)); Left = 4; return; }
	if (Q(TEXT("lost")) == 1) { ABeast* B = Beast(TEXT("button")); W()->PutAt(B->GetActorLocation() + FVector(120, 0, 70), 180); B->Use(W()); Left = .3f; return; } if (Q(TEXT("lost")) == 2) { Go(TEXT("pasture")); Left = 4; return; }
	if (Q(TEXT("bell")) == 1) for (AThing* T : L()->Things) if (T && T->Kind == EThing::Clapper) { W()->PutAt(T->GetActorLocation() + FVector(-80, 0, 80), 0); T->Use(W()); Left = .7f; return; }
	if (Q(TEXT("lamps")) == 1) for (int32 i = 0; i < 8; ++i) { S()->S->Light = 100; Thing(*FString::Printf(TEXT("lamp%d"), i))->Lit(W()); }
	if (Q(TEXT("fish")) == 1) { FVector T; S()->Spot(TEXT("mem_islet"), T); for (const TCHAR* X : { TEXT("vane0"), TEXT("vane1"), TEXT("vane2") }) { AThing* A = Thing(X); for (int32 i = 0; i < 8 && FMath::Abs(FMath::FindDeltaAngleDegrees(A->Turn, (T - A->Base).Rotation().Yaw)) >= 28; ++i) A->Use(W()); } Left = .7f; return; } if (Q(TEXT("fish")) == 2) { Go(TEXT("mem_islet")); Left = .7f; return; }
	if (Q(TEXT("chime")) == 1) Make(TEXT("chime")); if (Q(TEXT("quiet")) == 3) { Make(TEXT("basket")); S()->S->Hour = 19; for (AFolk* F : L()->People) F->Place(); }
	const FString G = C()->Goal(); FVector P; const bool bAt = C()->GoalSpot(P); if (G.IsEmpty()) ++Lonely; if (G.Contains(TEXT("indoors")) && S()->S->Hour > 8 && S()->S->Hour < 17) { ++Lonely; Say(FString::Printf(TEXT("INFO nobody needs anything at %.1f o'clock on day %d, %d done"), S()->S->Hour, S()->S->Day, S()->V(TEXT("quests.done")))); }
	if (Dice.FRand() < .35f) { Chat(S()->PeopleOrder[Dice.RandHelper(S()->PeopleOrder.Num())]); return; }
	if (!bAt) return; W()->PutAt(P + FVector(130, 0, 60), 180); for (AFolk* F : L()->People) if (F->CanTalk() && FVector::Dist2D(F->GetActorLocation(), P) < 20) { Chat(F->Id); return; }
	Left = .45f; for (AThing* T : L()->Things) if (T && !T->Prompt().IsEmpty() && S()->V(TEXT("has.light")) == 0 && FVector::Dist2D(T->GetActorLocation(), P) < 150) T->Use(W());
}
void ALanternTest::Player()
{
	Dir = TEXT("LanternStory"); S()->Slot = TEXT("LanternStory"); IFileManager::Get().Delete(*(FPaths::ProjectSavedDir() / Dir / TEXT("result.txt")));
	// Sara's own journey, as it was when it stopped. The copy is only there on the computer the game is made on.
	if (UGameplayStatics::DoesSaveGameExist(TEXT("LanternOld_A"), 0)) { Add(TEXT("old"), 1.9f, [this]() { C()->QuitToTitle(); Part = 1; }); Add(TEXT("old0"), .1f, [this]() { S()->Slot = TEXT("LanternOld"); }); for (int32 i = 0; i < 10; ++i) Add(TEXT("old1"), .1f, [this]() { if (!Reload()) Left = 0; }); Add(TEXT("old2"), .3f, [this]() { int32 n = 0; for (FName I : S()->PeopleOrder) n += C()->Asks(I); FVector P; Check(Loads == 1 && Stuck == 0, TEXT("the old journey opens and the player walks")); Check(n > 0 && C()->GoalSpot(P), FString::Printf(TEXT("the old journey goes on: %d people ask. %s"), n, *C()->Goal())); S()->Slot = TEXT("LanternStory"); }); }
	for (int32 k = 0; k < 6; ++k)
	{
		Add(TEXT("begin"), 2.2f, [this, k]() { Dice.Initialize(100 + k * 37); Turns = Loads = Stuck = Lonely = Endless = Since = Part = 0; C()->StartNew(); }); Add(TEXT("begin1"), 1, [this, k]() { S()->S->Vars.Add(TEXT("run"), 11 + k * 1301); S()->Set(TEXT("opening"), 1); C()->Close(); });
		for (int32 i = 0; i < 260; ++i) Add(TEXT("turn"), .06f, [this]() { Turn(); });
		Add(TEXT("told"), .1f, [this, k]() { Check(S()->V(TEXT("act")) >= 2, FString::Printf(TEXT("player %d reaches the second chapter: %d turns, day %d, %d requests done%s"), k + 1, Turns, S()->S->Day, S()->V(TEXT("quests.done")), S()->V(TEXT("act")) >= 2 ? TEXT("") : *(TEXT(". Stopped at: ") + C()->Goal()))); Check(Stuck == 0 && Loads > 0, FString::Printf(TEXT("player %d walks after each of %d loads"), k + 1, Loads)); Check(Lonely == 0 && Endless == 0, FString::Printf(TEXT("player %d always has something to do in the daytime (%d times not)"), k + 1, Lonely)); });
	}
}
