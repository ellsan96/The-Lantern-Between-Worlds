#include "Wanderer.h"
#include "Betweenlands.h"
#include "LongWay.h"
#include "ClayRig.h"
#include "Folk.h"
#include "LanternStory.h"
#include "LanternTest.h"
#include "LanternUI.h"
#include "Things.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/GameUserSettings.h"
#include "GameFramework/SpringArmComponent.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Misc/CommandLine.h"
#include "Widgets/SWeakWidget.h"

ALanternGameMode::ALanternGameMode() { DefaultPawnClass = AWanderer::StaticClass(); PlayerControllerClass = ALanternController::StaticClass(); }
void ALanternGameMode::StartPlay() { Super::StartPlay(); if (!ABetweenlands::Get(this)) GetWorld()->SpawnActor<ABetweenlands>(); if (FParse::Param(FCommandLine::Get(), TEXT("LanternTest"))) GetWorld()->SpawnActor<ALanternTest>(); }

const TArray<TPair<FName, TPair<FKey, FKey>>>& ALanternController::Defaults()
{
	using K = EKeys; auto Bind = [](const TCHAR* N, const FKey& A, const FKey& B) { return TPair<FName, TPair<FKey, FKey>>(FName(N), TPair<FKey, FKey>(A, B)); }; static const TArray<TPair<FName, TPair<FKey, FKey>>> X = { Bind(TEXT("Forward"), K::W, K::Invalid), Bind(TEXT("Back"), K::S, K::Invalid), Bind(TEXT("Left"), K::A, K::Invalid), Bind(TEXT("Right"), K::D, K::Invalid), Bind(TEXT("Jump"), K::SpaceBar, K::Gamepad_FaceButton_Bottom), Bind(TEXT("Use"), K::E, K::Gamepad_FaceButton_Left), Bind(TEXT("Glow"), K::F, K::Gamepad_RightTrigger), Bind(TEXT("Pulse"), K::Q, K::Gamepad_RightShoulder), Bind(TEXT("Run"), K::LeftShift, K::Gamepad_LeftTrigger), Bind(TEXT("Careful"), K::C, K::Gamepad_FaceButton_Right), Bind(TEXT("Sit"), K::X, K::Gamepad_DPad_Down), Bind(TEXT("Journal"), K::J, K::Gamepad_Special_Left), Bind(TEXT("Map"), K::M, K::Gamepad_DPad_Right), Bind(TEXT("Wave"), K::One, K::Gamepad_DPad_Up), Bind(TEXT("Pause"), K::Escape, K::Gamepad_Special_Right) }; return X;
}
const TArray<ALanternController::FRecipe>& ALanternController::Recipes()
{
	static const TArray<FRecipe> X = { { TEXT("chime"), TEXT("Shell chime"), TEXT("Three shells that never agree on a note. Somebody lonely might like the company."), { { TEXT("shell"), 3 }, { TEXT("wax"), 1 } } }, { TEXT("basket"), TEXT("Picnic basket"), TEXT("Berry buns under a cloth. Enough for people who are not speaking to each other."), { { TEXT("berry"), 3 }, { TEXT("felt"), 1 } } }, { TEXT("charm"), TEXT("Felt charm"), TEXT("A small soft lop with one ear up. Good for pockets."), { { TEXT("felt"), 2 } } }, { TEXT("clapperwax"), TEXT("Shell clapper"), TEXT("A tide shell sealed in lantern wax. Not bronze, but it would ring."), { { TEXT("shell"), 1 }, { TEXT("wax"), 2 } } } }; return X;
}
ALanternController::ALanternController() { PrimaryActorTick.bCanEverTick = true; }
AWanderer* ALanternController::W() const { return Cast<AWanderer>(GetPawn()); }
ULanternStory* ALanternController::S() const { return ULanternStory::Get(this); }
ABetweenlands* ALanternController::Lands() const { return ABetweenlands::Get(this); }
FKey ALanternController::Key(const TCHAR* A) const { if (const FKey* K = S()->Settings->Keys.Find(A)) return *K; for (const auto& D : Defaults()) if (D.Key == A) return D.Value.Key; return EKeys::Invalid; }
static FKey PadKey(const TCHAR* A) { for (const auto& D : ALanternController::Defaults()) if (D.Key == A) return D.Value.Value; return EKeys::Invalid; }
bool ALanternController::Down(const TCHAR* A) const { const FKey P = PadKey(A); return IsInputKeyDown(Key(A)) || (P.IsValid() && IsInputKeyDown(P)); }
bool ALanternController::Hit(const TCHAR* A) const { const FKey P = PadKey(A); return WasInputKeyJustPressed(Key(A)) || (P.IsValid() && WasInputKeyJustPressed(P)); }
FString ALanternController::KeyName(const TCHAR* A) const { static const TMap<FKey, FString> N = { { EKeys::Gamepad_FaceButton_Bottom, TEXT("A") }, { EKeys::Gamepad_FaceButton_Left, TEXT("X") }, { EKeys::Gamepad_FaceButton_Right, TEXT("B") }, { EKeys::Gamepad_RightTrigger, TEXT("RT") }, { EKeys::Gamepad_LeftTrigger, TEXT("LT") }, { EKeys::Gamepad_RightShoulder, TEXT("RB") }, { EKeys::Gamepad_Special_Left, TEXT("View") }, { EKeys::Gamepad_Special_Right, TEXT("Menu") }, { EKeys::SpaceBar, TEXT("Space") }, { EKeys::LeftShift, TEXT("Shift") }, { EKeys::Escape, TEXT("Esc") } }; const FKey K = bPad && PadKey(A).IsValid() ? PadKey(A) : Key(A); const FString* X = N.Find(K); return X ? *X : K.GetDisplayName().ToString(); }
bool ALanternController::InputKey(const FInputKeyEventArgs& A)
{
	if (A.Event == IE_Pressed) { bPad = A.Key.IsGamepadKey(); if (!Rebinding.IsNone() && !A.Key.IsGamepadKey() && !A.Key.IsAnalog()) { if (A.Key != EKeys::Escape) { for (const auto& D : Defaults()) if (D.Key != Rebinding && Key(*D.Key.ToString()) == A.Key) S()->Settings->Keys.Add(D.Key, Key(*Rebinding.ToString())); S()->Settings->Keys.Add(Rebinding, A.Key); S()->SaveSettings(); } Rebinding = NAME_None; if (Hud) Hud->Rebuild(); return true; } } return Super::InputKey(A);
}
void ALanternController::BeginPlay()
{
	Super::BeginPlay(); if (!IsLocalController() || !S() || !GetWorld()->GetGameViewport()) return; S()->ShareVar = nullptr; S()->ShareCommand = nullptr; S()->bGuest = GetNetMode() == NM_Client; if (S()->bGuest) { const FLook K = S()->HasSave() && S()->Load() ? S()->S->Look : S()->S->Look; S()->NewGame(); S()->S->Look = K; bWaiting = true; } SAssignNew(Hud, SHud).Owner(this); GetWorld()->GetGameViewport()->AddViewportWidgetContent(SNew(SWeakWidget).PossiblyNullContent(Hud), 5); S()->OnCommand.AddUObject(this, &ALanternController::OnCommand); S()->OnFeeling.AddUObject(this, &ALanternController::OnFeeling); ApplySettings(); Open(EScreen::Title); FadeDir = -1; FadeA = 1; if (bWaiting) { ServerReady(); if (FParse::Param(FCommandLine::Get(), TEXT("LanternTest"))) GetWorld()->SpawnActor<ALanternTest>(); }
	CineCam = GetWorld()->SpawnActor<ACameraActor>(); CineCam->GetCameraComponent()->bConstrainAspectRatio = false; CineCam->GetCameraComponent()->SetFieldOfView(62);
}
void ALanternController::EndPlay(const EEndPlayReason::Type R) { if (IsLocalController() && S()) { S()->ShareVar = nullptr; S()->ShareCommand = nullptr; } else if (R == EEndPlayReason::Destroyed && GetWorld()) if (ALanternController* H = Cast<ALanternController>(GetWorld()->GetFirstPlayerController())) if (H != this) H->Toast(TEXT("Your friend has gone home. Everything you did together stays."), 6); if (Hud && GetWorld()->GetGameViewport()) { GetWorld()->GetGameViewport()->RemoveAllViewportWidgets(); Hud.Reset(); } Super::EndPlay(R); }
void ALanternController::ApplySettings()
{
	ULanternSettings* X = S()->Settings; if (ABetweenlands* L = Lands()) L->ApplySound(); if (GEngine && !FParse::Param(FCommandLine::Get(), TEXT("LanternTest"))) { UGameUserSettings* G = GEngine->GetGameUserSettings(); G->SetOverallScalabilityLevel(FMath::Clamp(X->Quality, 0, 3)); G->ApplyNonResolutionSettings(); } if (AWanderer* P = W()) { P->Boom->bEnableCameraLag = !X->bReduceMotion; }
}
void ALanternController::Mode()
{
	const bool bGame = Screen == EScreen::Play || Screen == EScreen::Cine; bShowMouseCursor = !bGame; if (bGame) { FInputModeGameOnly M; SetInputMode(M); } else { FInputModeGameAndUI M; M.SetHideCursorDuringCapture(false); M.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock); if (Hud && Screen != EScreen::Talk) M.SetWidgetToFocus(Hud->First()); SetInputMode(M); }
}
void ALanternController::Open(EScreen E, int32 P) { if (Screen != EScreen::Settings && Screen != EScreen::Keys && Screen != EScreen::Confirm) Back = Screen; Screen = E; Page = P; if (E == EScreen::Journal) Clay::Play(this, TEXT("Page"), .8f); if (E == EScreen::Play && CineCam && GetViewTarget() == CineCam) SetViewTargetWithBlend(GetPawn(), S()->Settings->bReduceMotion ? 0 : .8f, VTBlend_Cubic); if (Hud) Hud->Rebuild(); Mode(); if (Lands()) Lands()->bFreezeTime = (E == EScreen::Play || GetNetMode() == NM_Standalone) && (E == EScreen::Title || E == EScreen::Pause || E == EScreen::Settings || E == EScreen::Keys || E == EScreen::Wardrobe || E == EScreen::Journal || E == EScreen::Cine); }
void ALanternController::Close() { S()->SaveSettings(); if (Screen == EScreen::Keys) { Screen = EScreen::Settings; if (Hud) Hud->Rebuild(); return; } if (!bStarted) { if (Screen != EScreen::Title) { Screen = EScreen::Title; if (Hud) Hud->Rebuild(); Mode(); } return; } if (Screen == EScreen::Settings) { Open(EScreen::Pause); return; } if (Screen == EScreen::Wardrobe) { W()->Dress(); SaveNow(false); if (S()->V(TEXT("opening")) == 0) { S()->Set(TEXT("opening"), 1); Fade([this]() { Cine(TEXT("opening")); }); Screen = EScreen::Play; if (Hud) Hud->Rebuild(); return; } } Open(EScreen::Play); }

// ------------------------------------------------------------ starting and saving
void ALanternController::StartNew() { Fade([this]() { S()->NewGame(); bStarted = true; FVector P; S()->Spot(TEXT("start"), P); W()->PutAt(P, -90); for (AThing* T : Lands()->Things) if (T) T->Unturn(); Lands()->UpdateStory(); for (AFolk* F : Lands()->People) F->Place(); W()->Dress(); S()->Direct(); Inside.Reset(); Open(EScreen::Wardrobe); }); }
void ALanternController::Continue() { Fade([this]() { if (!S()->Load()) return; bStarted = true; W()->bLocked = false; W()->Sit(false); Inside.Reset(); CineNow = NAME_None; if (S()->S->bHasPlace) W()->PutAt(S()->S->Where.GetLocation(), S()->S->Where.Rotator().Yaw); W()->Dress(); for (AThing* T : Lands()->Things) if (T) T->Unturn(); Lands()->UpdateStory(); Lands()->SoreR = Lands()->SoreGoal; Lands()->HollowAll = Lands()->HollowGoal; for (AFolk* F : Lands()->People) F->Place(); if (Lands()->Listener) Lands()->Listener->Refresh(); Lands()->Way->Check = W()->GetActorLocation(); S()->Direct(true); Open(EScreen::Play); W()->bLocked = false; }); }
bool ALanternController::CanSave() const { return bStarted && W() && !W()->bGliding && !W()->GetCharacterMovement()->IsFalling() && !W()->bLocked && Lands()->Way->VigilT < 0 && (Lands()->Way->Fallen() || Lands()->Corruption(W()->GetActorLocation()) < .3f); }
void ALanternController::SaveNow(bool bSay) { if (!CanSave()) { if (bSay) Toast(TEXT("Not here. Find a calmer place first.")); return; } S()->S->Where = W()->GetActorTransform(); S()->S->bHasPlace = true; const bool b = S()->Save(); if (bSay || !b) Toast(b ? TEXT("Saved. The notebook is closed with a ribbon.") : TEXT("The notebook would not close. The game could not be saved.")); }
void ALanternController::QuitToTitle() { if (GetNetMode() == NM_Client || bHosting) { SaveNow(false); Fade([this]() { S()->bGuest = false; ClientTravel(TEXT("/Game/Maps/L_Betweenlands"), TRAVEL_Absolute); }); return; } SaveNow(false); Fade([this]() { bStarted = false; EndTalk(); Open(EScreen::Title); }); }

// ------------------------------------------------------------ conversation
void ALanternController::Talk(FName Npc, AFolk* F)
{
	const FNode* N = S()->Opening(Npc); if (!N) return; TalkTo = Npc; With = F; S()->Talking = Npc; if (F) { F->bTalking = true; } const FName Fam(*(TEXT("familiarity.") + Npc.ToString())), Dy(*(TEXT("talked.") + Npc.ToString())); if (S()->V(Dy) != S()->S->Day) { S()->Set(Dy, S()->S->Day); S()->DoText(Fam.ToString() + TEXT("+1")); } S()->Set(FName(*(TEXT("met.") + Npc.ToString())), 1); Open(EScreen::Talk); W()->GetCharacterMovement()->StopMovementImmediately(); FrameTalk(); Goto(N);
}
void ALanternController::FrameTalk()
{
	if (!With || !CineCam) { return; } const FVector A = W()->GetActorLocation(), B = With->GetActorLocation(), D = (A - B).GetSafeNormal2D(); W()->SetActorRotation((-D).Rotation()); W()->Rig->bLook = true; W()->Rig->LookAt = B + FVector(0, 0, 30); FVector Best = A; float Far = -1; const float Hd = With->Rig->Height * 78;
	for (float An : { 34.f, -34.f, 48.f, -48.f, 70.f, -70.f, 24.f, -24.f }) { const FVector T = B + FVector(0, 0, Hd - 70), C = T + FRotator(0, An, 0).RotateVector(D) * 330 + FVector(0, 0, 46); FHitResult H; FCollisionQueryParams Q(NAME_None, true, W()); Q.AddIgnoredActor(With); const bool b = GetWorld()->SweepSingleByChannel(H, T, C, FQuat::Identity, ECC_Visibility, FCollisionShape::MakeSphere(28), Q); const float R = b ? H.Distance - 25 : FVector::Dist(T, C); const float Sc = FMath::Min(R, 290.f) - FMath::Max(0.f, FMath::Abs(An) - 34) * 2; if (Sc > Far + 10) { Far = Sc; Best = T + (C - T).GetSafeNormal() * R; } }
	const FVector Mid = B + FVector(0, 0, Hd - 112) + D * 34; CineCam->SetActorLocationAndRotation(Best, (Mid - Best).Rotation()); CineCam->GetCameraComponent()->SetFieldOfView(52); SetViewTargetWithBlend(CineCam, S()->Settings->bReduceMotion ? 0 : .7f, VTBlend_Cubic);
}
void ALanternController::Goto(const FNode* N)
{
	Node = N; Line = 0; Typed = 0; bAsk = false; Sel = 0; if (!N) { EndTalk(); return; } S()->Add(FName(*(TEXT("seen.") + N->Id.ToString())), 1); const int32 M = S()->Do(N->Do); if (With && M) With->Rig->Gesture(M > 0 ? TEXT("nod") : TEXT("away"), 1.4f); if (Screen != EScreen::Talk) return;
	auto Say = [this]() { const FLine& L = Node->Lines[Line]; if (With && L.Who == TalkTo) { if (!L.Mood.IsNone()) With->Rig->Mood(L.Mood); With->Rig->Say(FMath::Clamp(L.Text.Len() * .035f, .6f, 4.f)); With->Voice(); static const TMap<FName, FName> G = { { TEXT("sad"), TEXT("shake") }, { TEXT("laugh"), TEXT("cheer") }, { TEXT("frown"), TEXT("no") }, { TEXT("curious"), TEXT("listen") }, { TEXT("smile"), TEXT("nod") }, { TEXT("shy"), TEXT("away") } }; if (const FName* X = G.Find(L.Mood)) With->Rig->Gesture(*X, 1.3f); } else if (With && L.Who.IsNone()) { } }; if (Node->Lines.Num()) Say(); if (Hud) Hud->Rebuild();
}
FString ALanternController::LineText() const { return Node && Node->Lines.IsValidIndex(Line) ? S()->Fill(Node->Lines[Line].Text) : FString(); }
void ALanternController::Advance()
{
	if (!Node || Screen != EScreen::Talk) return; if (bAsk) { Pick(Sel); return; } const int32 Len = LineText().Len(); if (Typed < Len) { Typed = Len; return; }
	if (Line + 1 < Node->Lines.Num()) { ++Line; Typed = 0; const FLine& L = Node->Lines[Line]; if (With && L.Who == TalkTo) { if (!L.Mood.IsNone()) With->Rig->Mood(L.Mood); With->Rig->Say(FMath::Clamp(L.Text.Len() * .035f, .6f, 4.f)); With->Voice(); } if (Hud) Hud->Rebuild(); return; }
	Offered.Reset(); for (int32 i = 0; i < Node->Choices.Num(); ++i) if (S()->Test(Node->Choices[i].If)) Offered.Add(i); if (Offered.Num()) { bAsk = true; Sel = 0; if (Hud) Hud->Rebuild(); return; } if (!Node->Next.IsNone()) Goto(S()->Nodes.Find(Node->Next)); else EndTalk();
}
void ALanternController::Pick(int32 i)
{
	if (!Node || !bAsk || !Offered.IsValidIndex(i)) return; const FChoice C = Node->Choices[Offered[i]]; Clay::Play(this, TEXT("Click"), .6f); static const TMap<FString, FName> G = { { TEXT("kind"), TEXT("comfort") }, { TEXT("playful"), TEXT("cheer") }, { TEXT("sorry"), TEXT("bow") }, { TEXT("curious"), TEXT("listen") }, { TEXT("honest"), TEXT("heart") } }; if (const FName* X = G.Find(C.Tone)) W()->Rig->Gesture(*X, 1.3f); W()->Rig->Say(.7f);
	const int32 M = S()->Do(C.Do); if (With && M) With->Rig->Gesture(M > 0 ? TEXT("nod") : TEXT("away"), 1.5f); if (Screen != EScreen::Talk) { if (With) { With->bTalking = false; } return; } if (C.Next.IsNone()) EndTalk(); else Goto(S()->Nodes.Find(C.Next));
}
void ALanternController::EndTalk() { if (With) { With->bTalking = false; With->bPlan = true; } const bool b = Screen == EScreen::Talk; With = nullptr; Node = nullptr; bAsk = false; S()->Talking = NAME_None; TalkTo = NAME_None; if (W()) W()->Rig->bLook = false; if (b) { SetViewTargetWithBlend(GetPawn(), S()->Settings->bReduceMotion ? 0 : .6f, VTBlend_Cubic); S()->Direct(true); Open(EScreen::Play); AutoSave = FMath::Max(AutoSave, 150.f); } }
void ALanternController::OnFeeling(FName Who, int32 D) { if (Who == TalkTo) { FeelShown = D > 0 ? 1 : -1; FeelAge = 0; } }
void ALanternController::OnCommand(const FString& C, const TArray<FString>& A)
{
	auto Arg = [&](int32 i) { return A.IsValidIndex(i) ? A[i] : FString(); }; const FQuest* Q = C.StartsWith(TEXT("quest")) ? S()->Quest(FName(*Arg(0))) : nullptr;
	if (C == TEXT("queststart") && Q) { Clay::Play(this, TEXT("Quest"), .7f); Toast(TEXT("New in the notebook: ") + Q->Title); if (Q->Id == TEXT("lamps")) { S()->Set(TEXT("lamps.lit"), 0); for (int32 i = 0; i < 8; ++i) S()->Set(FName(*FString::Printf(TEXT("off.lamp%d"), i)), 1); } } else if (C == TEXT("queststep") && Q) Toast(TEXT("The notebook has changed: ") + Q->Title, 3); else if (C == TEXT("questdone") && Q) { Clay::Play(this, TEXT("Done"), .8f); Toast(TEXT("Finished: ") + Q->Title); if (const FString* E = Q->Ends.Find(S()->V(FName(*(TEXT("quest.") + Q->Id.ToString()))))) S()->Note(S()->Fill(*E)); S()->Set(FName(*(TEXT("rested.") + Q->Id.ToString())), S()->S->Day); AutoSave = 999; }
	else if (C == TEXT("toast")) Toast(S()->Fill(Arg(0))); else if (C == TEXT("cine")) Cine(FName(*Arg(0))); else if (C == TEXT("save")) SaveNow(false); else if (C == TEXT("tp")) { FVector P; float Y; if (S()->Spot(FName(*Arg(0)), P, &Y)) W()->PutAt(P, Y); }
}

// ------------------------------------------------------------ scenes, notes, fades
void ALanternController::Cine(FName N) { const TArray<FShot>* X = S()->Cines.Find(N); if (!X) return; if (Screen == EScreen::Talk) EndTalk(); CineNow = N; Shots = *X; Shot = -1; Open(EScreen::Cine); W()->bLocked = true; NextShot(); }
void ALanternController::NextShot()
{
	if (++Shot >= Shots.Num()) { Shot = -1; W()->bLocked = false; SetViewTargetWithBlend(GetPawn(), 1.4f, VTBlend_Cubic); Told.Reset(); Open(EScreen::Play); const FName N = CineNow; CineNow = NAME_None; S()->Set(FName(*(TEXT("cine.") + N.ToString())), 1); return; }
	const FShot& X = Shots[Shot]; ShotAge = 0; CineCam->GetCameraComponent()->SetFieldOfView(62); CineCam->SetActorLocationAndRotation(X.From, (X.Look - X.From).Rotation()); if (Shot == 0) SetViewTargetWithBlend(CineCam, 0); Told = X.Text; ToldLeft = X.Time;
}
void ALanternController::Toast(const FString& T, float Time) { ToastText = T; ToastLeft = Time; }
void ALanternController::Tell(const TArray<FString>& L) { for (const FString& X : L) if (!X.IsEmpty()) TellQueue.Add(X); }
void ALanternController::Fade(TFunction<void()> Mid, const FString& Text, float Hold) { if (FadeDir > 0) { if (FadeMid) FadeMid(); FadeMid = nullptr; } FadeMid = MoveTemp(Mid); FadeText = Text; FadeHold = Hold + Text.Len() * .035f; FadeDir = 1; }

// ------------------------------------------------------------ what is near, what comes next
void ALanternController::FindNear()
{
	Near = nullptr; NearText.Reset(); AWanderer* P = W(); if (!P || P->bLocked || P->bGliding || P->bClimbing) return; const FVector L = P->GetActorLocation(), D = P->GetActorForwardVector(); float Best = 1e9f; auto Try = [&](AActor* A, const FString& T, float R, float Bias) { if (T.IsEmpty()) return; const FVector V = A->GetActorLocation() - L; const float Q = V.Size2D(); if (Q > R || FMath::Abs(V.Z) > 260) return; const float Sc = Q - 60 * (V.GetSafeNormal2D() | D) + Bias; if (Sc < Best) { Best = Sc; Near = A; NearText = T; } };
	ABetweenlands* B = Lands(); if (!B) return; for (AFolk* F : B->People) if (F->CanTalk()) Try(F, TEXT("Talk to ") + F->P()->Name, 190, -40); for (AThing* T : B->Things) if (T) Try(T, T->Prompt(), T->Reach(), T->Kind == EThing::Hearth || T->Kind == EThing::Stall ? 60 : 0); for (ABeast* X : B->Beasts) Try(X, X->Prompt(), 170, 10); if (B->Listener) Try(B->Listener, B->Listener->Prompt(), 330, 0);
}
void ALanternController::Use() { if (AFolk* F = Cast<AFolk>(Near)) Talk(F->Id, F); else if (AThing* T = Cast<AThing>(Near)) T->Use(W()); else if (ABeast* B = Cast<ABeast>(Near)) B->Use(W()); else if (AListener* L = Cast<AListener>(Near)) L->Use(W()); }
bool ALanternController::Craft(int32 i) { const FRecipe& R = Recipes()[i]; for (const auto& N : R.Needs) if (S()->V(FName(*(TEXT("item.") + N.Key))) < N.Value) return false; for (const auto& N : R.Needs) S()->Add(FName(*(TEXT("item.") + N.Key)), -N.Value); S()->Add(FName(*(TEXT("item.") + R.Item)), 1); S()->Set(FName(*(TEXT("made.") + R.Item)), 1); Clay::Play(this, TEXT("Pick")); Toast(TEXT("Made: ") + R.Name); if (Hud) Hud->Rebuild(); return true; }
FString ALanternController::Goal() const { FString X; FVector P; Now(X, P); return X; }
bool ALanternController::GoalSpot(FVector& P) const { FString X; return Now(X, P); }
/** Does this person have something to ask today? */
bool ALanternController::Asks(FName Who) const { for (const FQuest& Q : S()->Quests) { const int32 St = S()->V(FName(*(TEXT("quest.") + Q.Id.ToString()))); if ((Q.Who == Who || (Q.Who == TEXT("anyone") && S()->V(FName(*(Q.Id.ToString() + TEXT(".from.") + Who.ToString()))))) && S()->V(FName(*(TEXT("offer.") + Q.Id.ToString()))) && (St <= 0 || St >= 100)) return true; } return false; }
/** The one next thing to do, in plain words, and where it is. There is always an answer until the story is over. */
bool ALanternController::Now(FString& X, FVector& P) const
{
	const FQuest* Best = nullptr; int32 St = 0; const int32 Pin = S()->V(TEXT("pinned")); for (int32 i = 0; i < S()->Quests.Num(); ++i) { const FQuest& Q = S()->Quests[i]; const int32 V = S()->V(FName(*(TEXT("quest.") + Q.Id.ToString()))); if (V > 0 && V < 100 && (!Best || i + 1 == Pin || (Q.Who == TEXT("world") && Pin == 0))) { Best = &Q; St = V; if (i + 1 == Pin) break; } }
	auto V = [this](const TCHAR* N) { return S()->V(FName(N)); }; auto At = [&](FName Sp) { if (AFolk* F = Lands()->Folk(Sp)) { P = F->GetActorLocation(); return true; } return S()->Spot(Sp, P); };
	if (const FQuestStage* Z = Best ? Best->Stages.Find(St) : nullptr) { X = S()->Fill(Z->Text); if (Best->Id == TEXT("home") && St == 1) X += FString::Printf(TEXT(" (Stand next to it and press %s.)"), *KeyName(TEXT("Use"))); if (Best->Id == TEXT("errand")) for (FName I : S()->PeopleOrder) if (S()->V(FName(*(TEXT("errand.to.") + I.ToString())))) return At(I); if (Best->Id == TEXT("lamps") && St == 1) { float D = 1e9f; for (int32 i = 0; i < 8; ++i) if (S()->V(FName(*FString::Printf(TEXT("off.lamp%d"), i)))) if (const AThing* T = Lands()->Thing(*FString::Printf(TEXT("lamp%d"), i))) if (const float E = FVector::Dist2D(T->GetActorLocation(), W()->GetActorLocation()); E < D) { D = E; P = T->GetActorLocation(); } return D < 1e9f; } return !Z->Spot.IsNone() && At(Z->Spot); }
	if (!V(TEXT("has.light"))) { X = FString::Printf(TEXT("Something is glowing in the grass down the path. Walk to it with %s %s %s %s and press %s to pick it up."), *KeyName(TEXT("Forward")), *KeyName(TEXT("Left")), *KeyName(TEXT("Back")), *KeyName(TEXT("Right")), *KeyName(TEXT("Use"))); return At(TEXT("spark")); }
	if (!V(TEXT("quest.home"))) { X = TEXT("Something small is whimpering further down the path. Go and look."); return At(TEXT("seedling")); }
	if (!V(TEXT("been.r_village"))) { X = TEXT("Follow the path to the village and find the fire in the square."); return At(TEXT("hearth")); }
	if (V(TEXT("act")) < 2 || (V(TEXT("quest.gate")) >= 100 && V(TEXT("quest.dark")) >= 100))
	{
		if (V(TEXT("restored")) && V(TEXT("quest.way")) < 100) { return false; }
		struct FM { const TCHAR* Id; const TCHAR* T; }; static const FM M[] = { { TEXT("orla"), TEXT("Say hello to Orla. She makes the bells and lives under the purple roof.") }, { TEXT("bastian"), TEXT("Say hello to Bastian, the baker. Look for the tall white hat.") }, { TEXT("fenna"), TEXT("Say hello to Fenna. She watches the wind from the mill on the hill.") } };
		for (const FM& Q : M) if (!S()->V(FName(*(FString(TEXT("met.")) + Q.Id)))) if (AFolk* F = Lands()->Folk(Q.Id)) if (F->CanTalk()) { X = Q.T; X += FString::Printf(TEXT(" (Press %s to talk.)"), *KeyName(TEXT("Use"))); return At(Q.Id); }
		if (V(TEXT("quests.done")) < 2 || V(TEXT("act")) >= 2) for (FName Id : S()->PeopleOrder) if (Asks(Id)) if (AFolk* F = Lands()->Folk(Id)) if (F->CanTalk()) { X = FString::Printf(TEXT("%s has something to ask you. Go and talk."), *S()->People[Id].Name); return At(Id); }
		if (V(TEXT("restored"))) { X = TEXT("The valley is whole again. Go where you like, and see how everybody is."); return false; }
		if (V(TEXT("quests.done")) >= 2 && V(TEXT("met.orla")) && V(TEXT("met.bastian")) && V(TEXT("met.fenna"))) { X = TEXT("The wind has changed. Go back to the fire in the square."); return At(TEXT("hearth")); }
		X = TEXT("Everybody is indoors for now. Sit down by the fire in the square, and the hours will pass quickly."); return At(TEXT("hearth"));
	}
	X = TEXT("Go back to the fire in the square. They are waiting for you."); return At(TEXT("hearth"));
}
/** Places that notice the player: story moments, first sights, small discoveries. */
void ALanternController::CheckPlaces(float Dt)
{
	TriggerAge += Dt; TimeInPlace += Dt; AutoSave += Dt; if (AutoSave > 180 && CanSave()) { AutoSave = 0; SaveNow(false); } if (TriggerAge < .3f) return; TriggerAge = 0; const FVector L = W()->GetActorLocation();
	for (const FTrigger& T : S()->Triggers) { FVector P; bool bIn = T.Spot == TEXT("anywhere"); if (!bIn) { if (AFolk* F = Lands()->Folk(T.Spot)) P = F->GetActorLocation(); else if (!S()->Spot(T.Spot, P)) continue; bIn = FVector::Dist2D(P, L) < T.Radius * 100 && (FMath::Abs(P.Z - L.Z) < 700 || T.Radius > 12); } const FName Did(*(TEXT("been.") + T.Id.ToString())); const bool bOk = bIn && (T.bRepeat || !S()->V(Did)) && S()->Test(T.If); if (!bOk) { if (T.bRepeat) Inside.Remove(T.Id); continue; } if (T.bRepeat) { if (Inside.Contains(T.Id)) continue; Inside.Add(T.Id); } else S()->Set(Did, 1); TellAll(T.Say); S()->Do(T.Do); if (Screen != EScreen::Play) return; }
}
void ALanternController::PlayerTick(float Dt)
{
	Super::PlayerTick(Dt); AWanderer* P = W(); if (!P || !S() || !Hud) return;
	if (bHosting && (TimeAge += Dt) > .15f) { TimeAge = 0; TArray<FVector_NetQuantize> Q; const int32 Sg = Lands()->Way->Stage(); if (Lands()->Way->Fallen() && (Sg == 3 || Sg == 4)) for (const ACreep* X : Lands()->Way->Creeps) Q.Add(X->GetActorLocation()); EachGuest([&](ALanternController* C) { C->ClientTime(S()->S->Hour, Lands()->SoreR, Lands()->Way->VigilT, Q); }); }
	if (FadeDir > 0) { FadeA = FMath::Min(1.f, FadeA + Dt * 2.4f); if (FadeA >= 1) { FadeHold -= Dt; if (FadeMid) { TFunction<void()> F = MoveTemp(FadeMid); FadeMid = nullptr; F(); } if (FadeHold <= 0) FadeDir = -1; } } else if (FadeA > 0) { FadeA = FMath::Max(0.f, FadeA - Dt * 1.5f); if (FadeA <= 0) FadeText.Reset(); }
	ToastLeft -= Dt; FeelAge += Dt; ToldLeft -= Dt; if (ToldLeft <= 0 && Screen != EScreen::Cine) { Told.Reset(); if (TellQueue.Num() && Screen == EScreen::Play) { Told = TellQueue[0]; TellQueue.RemoveAt(0); ToldLeft = 2.6f + Told.Len() * .052f; } }
	if (Screen == EScreen::Title) { const float T = GetWorld()->GetTimeSeconds() * (S()->Settings->bReduceMotion ? 0 : .035f); const FVector C(300, 1500, 1500), Q = C + FVector(FMath::Cos(T + 1.2f) * 4300, FMath::Sin(T + 1.2f) * 4300, 1250); CineCam->GetCameraComponent()->SetFieldOfView(60); CineCam->SetActorLocationAndRotation(Q, (FVector(0, 0, 500) - Q).Rotation()); if (GetViewTarget() != CineCam) SetViewTargetWithBlend(CineCam, 0); P->bLocked = true; if (S()->S && !bStarted && !bWaiting) S()->S->Hour = 17.4f; return; }
	if (Screen == EScreen::Wardrobe) { P->bLocked = false; const FVector F = P->GetActorForwardVector(), H = P->GetActorLocation(); const FVector Q = H + F * 215 + FVector(0, 0, 22) + FVector::CrossProduct(FVector::UpVector, F) * -30; CineCam->GetCameraComponent()->SetFieldOfView(44); CineCam->SetActorLocationAndRotation(Q, (H + FVector(0, 0, 4) + FVector::CrossProduct(FVector::UpVector, F) * 42 - Q).Rotation()); if (GetViewTarget() != CineCam) SetViewTargetWithBlend(CineCam, 0); P->Rig->bLook = true; P->Rig->LookAt = Q; if (Hit(TEXT("Pause"))) Close(); return; }
	if (Screen == EScreen::Cine) { ShotAge += Dt; const FShot& X = Shots[FMath::Max(0, Shot)]; const bool bMove = !S()->Settings->bReduceMotion; const FVector To = X.From + (X.Look - X.From) * (bMove ? .12f * FMath::SmoothStep(0.f, 1.f, ShotAge / X.Time) : 0); CineCam->SetActorLocation(To); if (ShotAge > X.Time || Hit(TEXT("Use")) || Hit(TEXT("Jump"))) NextShot(); else if (Hit(TEXT("Pause"))) { Shot = Shots.Num(); NextShot(); } return; }
	if (Screen == EScreen::Talk)
	{
		if (Node) { const float Old = Typed; Typed += Dt * 46; const int32 Len = LineText().Len(); if (int32(Old / 9) != int32(Typed / 9) && Typed < Len && With && Node->Lines.IsValidIndex(Line) && Node->Lines[Line].Who == TalkTo) With->Voice(); }
		if (Hit(TEXT("Use")) || Hit(TEXT("Jump")) || WasInputKeyJustPressed(EKeys::Enter)) Advance(); else if (bAsk) { const int32 N = Offered.Num(); if (WasInputKeyJustPressed(EKeys::Down) || WasInputKeyJustPressed(EKeys::S) || WasInputKeyJustPressed(EKeys::Gamepad_DPad_Down) || WasInputKeyJustPressed(EKeys::Gamepad_LeftStick_Down)) Sel = (Sel + 1) % N; if (WasInputKeyJustPressed(EKeys::Up) || WasInputKeyJustPressed(EKeys::W) || WasInputKeyJustPressed(EKeys::Gamepad_DPad_Up) || WasInputKeyJustPressed(EKeys::Gamepad_LeftStick_Up)) Sel = (Sel + N - 1) % N; const FKey Num[] = { EKeys::One, EKeys::Two, EKeys::Three, EKeys::Four, EKeys::Five, EKeys::Six }; for (int32 i = 0; i < FMath::Min(N, 6); ++i) if (WasInputKeyJustPressed(Num[i])) { Pick(i); break; } } P->Move(FVector2D::ZeroVector, false, false, false, false); return;
	}
	if (Screen != EScreen::Play) { P->Move(FVector2D::ZeroVector, false, false, false, false); if (Rebinding.IsNone() && (Hit(TEXT("Pause")) || WasInputKeyJustPressed(EKeys::Gamepad_FaceButton_Right) || (Screen == EScreen::Journal && (Hit(TEXT("Journal")) || Hit(TEXT("Map")))))) Close(); return; }
	// ---- playing
	const ULanternSettings* Set = S()->Settings; float MX = 0, MY = 0; GetInputMouseDelta(MX, MY); const float GX = GetInputAnalogKeyState(EKeys::Gamepad_RightX), GY = GetInputAnalogKeyState(EKeys::Gamepad_RightY); FRotator R = GetControlRotation(); auto Dz = [](float X) { return FMath::Abs(X) < .16f ? 0 : X; }; const float Yw = MX * 2.1f * Set->Sensitivity + Dz(GX) * 165 * Dt * Set->Sensitivity, Pt = (MY * 2.1f * Set->Sensitivity + Dz(GY) * 110 * Dt * Set->Sensitivity) * (Set->bInvertY ? -1 : 1); R.Yaw += Yw; R.Pitch = FMath::Clamp(FRotator::NormalizeAxis(R.Pitch) + Pt, -68.f, 42.f); R.Roll = 0;
	FVector2D In(float(Down(TEXT("Right"))) - float(Down(TEXT("Left"))) + Dz(GetInputAnalogKeyState(EKeys::Gamepad_LeftX)), float(Down(TEXT("Forward"))) - float(Down(TEXT("Back"))) + Dz(GetInputAnalogKeyState(EKeys::Gamepad_LeftY))); LookAge = FMath::Abs(Yw) + FMath::Abs(Pt) > .02f ? 0 : LookAge + Dt; if (Set->bRecenter && LookAge > 2.2f && In.Size() > .4f && In.Y > -.2f && !P->bClimbing) { const float D = FMath::FindDeltaAngleDegrees(R.Yaw, P->GetActorRotation().Yaw); R.Yaw += FMath::Clamp(D * .55f, -48.f, 48.f) * Dt; R.Pitch = FMath::FInterpTo(R.Pitch, P->bGliding ? -20 : -13, Dt, .5f); } SetControlRotation(R);
	if (Set->bToggleGlow) { if (Hit(TEXT("Glow"))) bGlowOn = !bGlowOn; } else bGlowOn = Down(TEXT("Glow")); if (Set->bToggleGlide) { if (Hit(TEXT("Jump")) && P->GetCharacterMovement()->IsFalling()) bGlideOn = !bGlideOn; if (!P->GetCharacterMovement()->IsFalling()) bGlideOn = false; } else bGlideOn = Down(TEXT("Jump"));
	P->Move(In, Down(TEXT("Run")), bGlideOn, bGlowOn, Down(TEXT("Careful"))); if (P->bLocked) return; if (Hit(TEXT("Jump"))) P->Hop(); if (Hit(TEXT("Pulse"))) P->Pulse(); if (Hit(TEXT("Sit"))) P->Sit(!P->bSitting); if (Hit(TEXT("Wave"))) P->Emote(0); const FKey Em[] = { EKeys::Two, EKeys::Three, EKeys::Four, EKeys::Five, EKeys::Six }; for (int32 i = 0; i < 5; ++i) if (WasInputKeyJustPressed(Em[i])) P->Emote(i + 1);
	FindNear(); if (Hit(TEXT("Use"))) Use(); if (Screen != EScreen::Play) return; CheckPlaces(Dt); if (Screen != EScreen::Play) return; if (Hit(TEXT("Journal"))) Open(EScreen::Journal, 0); else if (Hit(TEXT("Map"))) Open(EScreen::Journal, 3); else if (Hit(TEXT("Pause"))) Open(EScreen::Pause);
}
