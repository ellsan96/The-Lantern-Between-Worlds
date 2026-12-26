#include "LanternTest.h"
#include "Betweenlands.h"
#include "ClayRig.h"
#include "Folk.h"
#include "LanternStory.h"
#include "Wanderer.h"
#include "Camera/CameraActor.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Camera/CameraComponent.h"
#include "Engine/Engine.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "HAL/FileManager.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"

/** Films the trailer: -LanternTest -LanternTrailer -usefixedtimestep -fps=30. Every frame goes to Saved/LanternTrailer. */
void ALanternTest::Film()
{
	SetTickGroup(TG_PostPhysics); IFileManager::Get().DeleteDirectory(*(FPaths::ProjectSavedDir() / TEXT("LanternTrailer")), false, true); GEngine->Exec(GetWorld(), TEXT("DisableAllScreenMessages"));
	Add(TEXT("new"), 3, [this]() { C()->StartNew(); }); Add(TEXT("skip"), 2, [this]() { S()->Set(TEXT("opening"), 1); C()->Close(); S()->S->Vars.Add(TEXT("has.light"), 1); S()->S->Vars.Add(TEXT("quest.home"), 100); W()->Dress(); L()->bFreezeTime = true; Eye = GetWorld()->SpawnActor<ACameraActor>(); Eye->GetCameraComponent()->bConstrainAspectRatio = false; }); Add(TEXT("roll"), 1, [this]() { Roll = 0; Pic = -1; });
}
void ALanternTest::FilmTick(float Dt)
{
	struct FT { int32 Len; float Hour; }; static const FT T[] = { { 42, 7.2f }, { 40, 12.4f }, { 40, 16.6f }, { 40, 18.2f }, { 36, 21.8f }, { 36, 15 }, { 66, 19.6f } }; const int32 Warm = 75;
	auto V = [this](float X, float Y, float H) { FVector P(X * 100, -Y * 100, 3000); Clay::Floor(GetWorld(), P, 500, 6000); return P + FVector(0, 0, H * 100); }; auto Mix = [](const FVector& A, const FVector& B, float K) { return FMath::Lerp(A, B, FMath::SmoothStep(0.f, 1.f, K) * .5f + K * .5f); };
	if (Roll >= int32(UE_ARRAY_COUNT(T))) { if (++Pic > 40) FPlatformMisc::RequestExit(false); return; }
	const FT& X = T[Roll]; AWanderer* P = W(); auto Face = [&](const FVector& At, float Yaw) { P->PutAt(At, Yaw); C()->SetControlRotation(FRotator(-10, Yaw, 0)); P->SetActorRotation(FRotator(0, Yaw, 0)); };
	if (Pic < 0)	// set the stage
	{
		Key(EKeys::W, false); Key(EKeys::LeftShift, false); Key(EKeys::SpaceBar, false); Key(EKeys::F, false); S()->S->Hour = X.Hour; S()->S->Light = 95; S()->S->Look.Cape = Roll == 2 || Roll == 3 ? 1 : 0; P->Dress(); if (Roll == 1) S()->S->Hour = 19; for (AFolk* F : L()->People) { F->bPlan = true; F->Place(); F->bPlan = Roll != 1; } S()->S->Hour = X.Hour; P->bLocked = false;
		if (Roll == 0) { FVector Q; S()->Spot(TEXT("start"), Q); Face(Q, -90); } if (Roll == 1) Face(V(3.6f, -9.6f, .5f), -45); if (Roll == 2) Face(V(-1.5f, -58, .5f), -90); if (Roll == 3) Face(V(-38, -46, .5f), -50); if (Roll == 4) Face(V(-86, 24, .5f), 180);
		if (Roll == 5) { S()->S->Vars.Add(TEXT("act"), 2); FVector Q = L()->Listener->GetActorLocation(); FVector E; S()->Spot(TEXT("sore_edge"), E); const FVector D = (E - Q).GetSafeNormal2D(); Q += D * 760; Clay::Floor(GetWorld(), Q, 400); Face(Q + FVector(0, 0, 50), (-D).Rotation().Yaw); P->Rig->Mood(TEXT("afraid")); } if (Roll == 6) { S()->S->Vars.Add(TEXT("act"), 1); Face(V(-14, -19, .5f), -80); }
	}
	++Pic; const float K = FMath::Clamp((Pic - Warm) / float(X.Len - 1), 0.f, 1.f); C()->Screen = EScreen::Play; S()->S->Hour = X.Hour; S()->S->Light = 95; P->bLocked = false; const FVector A = P->GetActorLocation(), F = FRotator(0, P->GetActorRotation().Yaw, 0).Vector(), R(-F.Y, F.X, 0), U(0, 0, 1); FVector From = A, Look = A; float Fov = 55;
	if (Roll == 0) { From = Mix(A - F * 520 + R * 120 + U * 250, A - F * 330 + R * 70 + U * 120, K); Look = A + F * 900 - U * 210; }
	if (Roll == 1) { From = Mix(V(9.6f, -15.5f, 2.3f), V(7.6f, -14.2f, 1.7f), K); Look = V(4.6f, -4, 1.3f); }
	if (Roll == 2) { if (Pic == Warm - 25) { Key(EKeys::W, true); Key(EKeys::LeftShift, true); } From = A + F * Mix(FVector(260, 0, 0), FVector(120, 0, 0), K).X + R * 330 + U * 45; Look = A + F * 40 + U * 12; }
	if (Roll == 3) { if (Pic == Warm - 34) { P->SetActorLocation(A + U * 1700, false, nullptr, ETeleportType::TeleportPhysics); P->GetCharacterMovement()->SetMovementMode(MOVE_Falling); Key(EKeys::W, true); } if (Pic == Warm - 30) Key(EKeys::SpaceBar, true); From = A - F * 380 + R * Mix(FVector(-190, 0, 0), FVector(160, 0, 0), K).X + U * 120; Look = A + F * 260 - U * 40; Fov = 62; }
	if (Roll == 4) { if (Pic == 20) Key(EKeys::F, true); if (Pic == Warm - 15) Key(EKeys::W, true); From = Mix(A - F * 330 + R * 170 + U * 50, A - F * 260 - R * 60 + U * 40, K); Look = A + F * 220 + U * 60; }
	if (Roll == 5) { const FVector Q = L()->Listener->GetActorLocation(); From = Mix(A - F * 300 + R * 170 + U * 190, A - F * 220 + R * 130 + U * 150, K); Look = FMath::Lerp(A, Q, .55f) + U * 30; if (Pic == Warm - 1) { Key(EKeys::F, false); } }
	if (Roll == 6) { From = Mix(V(-2.5f, -26, 2.2f), V(-1, -28, 4.6f), K); Look = V(0, 3, 3.6f); }
	{ TInlineComponentArray<UInstancedStaticMeshComponent*> Cs(L()); for (UInstancedStaticMeshComponent* I : Cs) if (I->GetStaticMesh() == Clay::Mesh(TEXT("Ash"))) I->SetHiddenInGame(true); }	// a flake close to the lens looks like a hole in the coat
	Eye->SetActorLocationAndRotation(From, (Look - From).Rotation()); Eye->GetCameraComponent()->SetFieldOfView(Fov); if (Pic == 0) Eye->GetCameraComponent()->NotifyCameraCut(); if (C()->GetViewTarget() != Eye) C()->SetViewTarget(Eye);
	if (Pic >= Warm) FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir() / FString::Printf(TEXT("LanternTrailer/f%04d.png"), Taken++), false, false);
	if (Pic >= Warm + X.Len - 1) { ++Roll; Pic = -1; }
}
