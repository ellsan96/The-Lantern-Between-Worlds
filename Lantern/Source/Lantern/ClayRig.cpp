#include "ClayRig.h"
#include "Components/StaticMeshComponent.h"
#include "Dom/JsonObject.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonSerializer.h"
#include "Sound/SoundBase.h"

namespace Clay
{
	float VoiceVolume = .7f, EffectVolume = .9f;
	UStaticMesh* Mesh(const FString& N) { return LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("/Game/Meshes/%s.%s"), *N, *N), nullptr, LOAD_NoWarn); }
	USoundBase* Sound(const FString& N) { return LoadObject<USoundBase>(nullptr, *FString::Printf(TEXT("/Game/Sound/S_%s.S_%s"), *N, *N), nullptr, LOAD_NoWarn); }
	void Play(const UObject* W, const FString& N, float V, float P) { if (USoundBase* S = Sound(N)) UGameplayStatics::PlaySound2D(W, S, V * EffectVolume, P); }
	void PlayAt(const UObject* W, const FString& N, const FVector& At, float V, float P)
	{
		// Distance is worked out here, so no separate attenuation assets are needed.
		const APlayerController* PC = W && W->GetWorld() ? W->GetWorld()->GetFirstPlayerController() : nullptr; if (!PC || !PC->PlayerCameraManager) return;
		const float D = FVector::Dist(PC->PlayerCameraManager->GetCameraLocation(), At), K = FMath::Clamp(1 - (D - 400) / 2600, 0.f, 1.f); if (K > .02f) Play(W, N, V * K * K, P);
	}
	FLinearColor Hex(const TCHAR* H) { const FColor C = FColor::FromHex(H); return FLinearColor(FMath::Pow(C.R / 255.f, 2.2f), FMath::Pow(C.G / 255.f, 2.2f), FMath::Pow(C.B / 255.f, 2.2f)); }
	bool Floor(const UWorld* W, FVector& P, float Up, float Down) { FCollisionQueryParams Q(SCENE_QUERY_STAT(ClayFloor), true); const FVector A = P + FVector(0, 0, Up), B = P - FVector(0, 0, Down); for (int32 i = 0; i < 12; ++i) { FHitResult H; if (!W->LineTraceSingleByChannel(H, A, B, ECC_WorldStatic, Q) || !H.GetComponent()) return false; if (H.GetComponent()->ComponentHasTag(TEXT("Floor"))) { P.Z = H.ImpactPoint.Z; return true; } Q.AddIgnoredComponent(H.GetComponent()); } return false; }
	bool Ground(const UWorld* W, FVector& P, float Up, float Down) { FHitResult H; FCollisionQueryParams Q(SCENE_QUERY_STAT(ClayGround), true); if (!W->LineTraceSingleByChannel(H, P + FVector(0, 0, Up), P - FVector(0, 0, Down), ECC_WorldStatic, Q)) return false; P.Z = H.ImpactPoint.Z; return true; }
}
TSharedPtr<FJsonObject> UClayRig::Rigs;
UClayRig::UClayRig() { PrimaryComponentTick.bCanEverTick = true; }
void UClayRig::Build(const FString& Name)
{
	if (!Rigs) { FString J; FFileHelper::LoadFileToString(J, *(FPaths::ProjectContentDir() / TEXT("Data/rigs.json"))); FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(J), Rigs); }
	RigName = Name; Age = FMath::FRand() * 20; const TSharedPtr<FJsonObject>* R; if (!Rigs || !Rigs->TryGetObjectField(Name, R)) return; Height = (*R)->GetNumberField(TEXT("height"));
	for (const auto& X : (*R)->GetArrayField(TEXT("parts")))
	{
		const auto& O = X->AsObject(); FPart P; P.N = FName(*O->GetStringField(TEXT("n"))); P.Par = FName(*O->GetStringField(TEXT("par"))); const auto& A = O->GetArrayField(TEXT("p")); P.P = FVector(A[0]->AsNumber(), -A[1]->AsNumber(), A[2]->AsNumber()) * 100; double S = 1; if (O->TryGetNumberField(TEXT("s"), S)) P.S = S; P.bFlip = O->HasField(TEXT("flip")) && O->GetNumberField(TEXT("flip")) > 0;
		USceneComponent* J = NewObject<USceneComponent>(GetOwner()); const int32 Up = Names.IndexOfByKey(P.Par); J->SetupAttachment(Up < 0 ? this : Joints[Up].Get()); J->RegisterComponent(); J->SetRelativeLocation(P.P);
		UStaticMeshComponent* M = NewObject<UStaticMeshComponent>(GetOwner()); M->SetupAttachment(J); M->SetCollisionEnabled(ECollisionEnabled::NoCollision); M->SetStaticMesh(Clay::Mesh(O->GetStringField(TEXT("m")))); M->RegisterComponent(); M->SetRelativeScale3D(FVector(P.S, P.bFlip ? -P.S : P.S, P.S)); M->SetReceivesDecals(false);
		Parts.Add(P); Names.Add(P.N); Joints.Add(J); Meshes.Add(M); FString H; if (O->TryGetStringField(TEXT("tint"), H)) Tint(P.N, Clay::Hex(*H));
	}
	Param(TEXT("Boil"), 1); Pose(0);
}
void UClayRig::Swap(FName N, const FString& M) { if (UStaticMeshComponent* C = Part(N)) { C->SetStaticMesh(M.IsEmpty() ? nullptr : Clay::Mesh(M)); C->EmptyOverrideMaterials(); } }
void UClayRig::Tint(FName N, FLinearColor Col, int32 Slot) { if (UStaticMeshComponent* C = Part(N)) for (int32 i = 0; i < C->GetNumMaterials(); ++i) if (Slot < 0 || i == Slot) if (UMaterialInstanceDynamic* D = C->CreateDynamicMaterialInstance(i)) D->SetVectorParameterValue(TEXT("Tint"), Col); }
void UClayRig::Param(FName P, float V) { for (UStaticMeshComponent* C : Meshes) for (int32 i = 0; i < C->GetNumMaterials(); ++i) if (C->GetMaterial(i)) if (UMaterialInstanceDynamic* D = C->CreateDynamicMaterialInstance(i)) D->SetScalarParameterValue(P, V); }
void UClayRig::Hide(bool b) { SetVisibility(!b, true); }
void UClayRig::TickComponent(float Dt, ELevelTick Type, FActorComponentTickFunction* F)
{
	Super::TickComponent(Dt, Type, F); Age += Dt; ActLeft = FMath::Max(0.f, ActLeft - Dt); TalkLeft = FMath::Max(0.f, TalkLeft - Dt); Walk += Dt * Speed / FMath::Max(.35f, Height) * .052f; if (bWasAir && !bAir) Squash = 1; bWasAir = bAir; Squash = FMath::Max(0.f, Squash - Dt * 4.5f);
	Blink -= Dt; if (Blink < -.12f) Blink = FMath::FRandRange(1.8f, 5.f);
	const float T = Clay::Step(Age, Rate); if (Rate > 0 && T == Shown) return; Shown = T; Pose(T);
}
void UClayRig::Pose(float T)
{
	const float W = Walk, Go = FMath::Clamp(Speed / 130, 0.f, 1.f), Run = FMath::Clamp((Speed - 260) / 260, 0.f, 1.f), Sw = FMath::Sin(W), Ex = ActLeft > 0 ? FMath::Sin(PI * FMath::Clamp(1 - ActLeft / ActLong, 0.f, 1.f)) : 0, Br = FMath::Sin(T * 1.9f), Tk = TalkLeft > 0 ? FMath::Sin(T * 9) : 0; const bool bBeast = !Names.Contains(TEXT("ArmL")) , bGnarl = RigName == TEXT("Gnarl");
	auto Is = [&](const TCHAR* X) { return ActLeft > 0 && Act == FName(X); }; const FName M = MoodNow; const bool bSad = M == TEXT("sad") || M == TEXT("tired"), bCross = M == TEXT("frown") || M == TEXT("cross"), bGlad = M == TEXT("smile") || M == TEXT("glad") || M == TEXT("laugh"), bShy = M == TEXT("shy") || M == TEXT("afraid");
	FRotator Want = FRotator::ZeroRotator; if (bLook && !bSleep) { const FVector D = GetComponentTransform().InverseTransformPosition(LookAt) - FVector(0, 0, Height * 78); Want = D.Rotation(); Want.Yaw = FMath::Clamp(FRotator::NormalizeAxis(Want.Yaw), -62.f, 62.f); Want.Pitch = FMath::Clamp(Want.Pitch, -28.f, 32.f); } Head = FMath::Lerp(Head, Want, Rate > 0 ? .45f : .12f);
	for (int32 i = 0; i < Parts.Num(); ++i)
	{
		const FPart& P = Parts[i]; const FString N = P.N.ToString(); FRotator R(0); FVector L = P.P, S(1); const float Side = N.EndsWith(TEXT("L")) ? 1 : -1;
		if (N == TEXT("Body"))
		{
			L.Z += FMath::Abs(FMath::Cos(W)) * (2.2f + Run * 2.5f) * Go * FMath::Min(1.f, Height) + Br * .35f * Height; S = FVector(1 - Br * .008f + Squash * .13f, 1 - Br * .008f + Squash * .13f, 1 + Br * .012f - Squash * .2f); L.Z -= Squash * 3;
			R.Roll = Sw * 3.5f * Go; R.Pitch = -Go * 4 - Run * 9; if (bGlide) { R.Pitch = -30; L.Z += 6; R.Roll = Lean; } else if (bAir) R.Pitch = -4; if (bCrouch) { L.Z -= 6; R.Pitch -= 14; } if (bSit) L.Z = P.P.Z * (bBeast ? .55f : .42f); if (bSleep && bBeast) L.Z = P.P.Z * .5f; if (bClimb) R.Pitch = 8;
			if (Is(TEXT("cheer"))) L.Z += FMath::Abs(FMath::Sin(T * 11)) * 11; if (Is(TEXT("bow"))) R.Pitch -= 38 * Ex; if (Is(TEXT("shake")) || bShy) R.Yaw += FMath::Sin(T * 31) * (Is(TEXT("shake")) ? 4 : .8f); if (Is(TEXT("comfort"))) R.Pitch -= 14 * Ex; if (Is(TEXT("spin"))) R.Yaw = 360 * (1 - ActLeft / ActLong); if (bSad) R.Pitch -= 6;
			if (bBeast && RigName == TEXT("Seed")) { R.Pitch = -FMath::Fmod(W * 34, 360.f); L.Z = P.P.Z; } if (RigName == TEXT("Puff")) L.Z += FMath::Sin(T * 1.6f) * 5; if (bGnarl) { R.Pitch += FMath::Sin(T * .9f) * 2; R.Roll += FMath::Sin(T * 5.3f) > .93f ? 5 : 0; }
		}
		else if (N == TEXT("Head"))
		{
			R = Head; R.Roll += FMath::Sin(T * .8f) * 2 + Tk * 2.5f; R.Pitch += Go * 3 + Tk * 2; if (bGlide) R.Pitch += 26; if (bSad) R.Pitch -= 15; if (bShy) { R.Pitch -= 10; R.Yaw += 14; } if (M == TEXT("curious")) R.Roll += 13; if (Is(TEXT("nod"))) R.Pitch += FMath::Sin(T * 10) * 13; if (Is(TEXT("no"))) R.Yaw += FMath::Sin(T * 9) * 22; if (Is(TEXT("away"))) R.Yaw += 55 * FMath::Min(1.f, Ex * 2); if (bSleep) R = FRotator(-24, 0, 10); if (Is(TEXT("listen"))) R.Roll += 16 * Ex; if (bBeast && !bGnarl && Is(TEXT("graze"))) R.Pitch = -48; if (bGnarl) { R.Roll += FMath::Sin(T * 3.1f) > .8f ? 24 : 0; R.Pitch -= 8; } if (RigName == TEXT("Wander")) R.Pitch = FMath::Min(R.Pitch, 3.);
		}
		else if (N.StartsWith(TEXT("Arm")) && bGnarl) { R.Pitch = (Side > 0 ? Sw : -Sw) * 30 * Go + 4 * FMath::Sin(T * 1.3f + Side); if (bSit) R.Pitch = 38; if (Is(TEXT("reach"))) R.Pitch = 80 * Ex; R.Roll = Side * 6; }
		else if (N.StartsWith(TEXT("Arm")))
		{
			const bool bR = Side < 0; R.Pitch = (bR ? Sw : -Sw) * (34 + 24 * Run) * Go; R.Roll = Side * (13 + Br * 2 + Run * 8); if (bAir) { R.Roll = Side * 58; R.Pitch = 10; } if (bGlide) { R.Roll = Side * (96 + FMath::Sin(T * 5 + Side) * 5); R.Pitch = 0; } if (bCarry && bR) { R.Pitch = 58 + Br * 2 + Sw * 6 * Go; R.Roll = -10; } if (bSit) { R.Pitch = 34; R.Roll = Side * 4; } if (bClimb) { R.Pitch = 128 + (bR ? Sw : -Sw) * 34; R.Roll = Side * 8; }
			if (TalkLeft > 0 && !bR) { R.Pitch += 26 + 16 * FMath::Sin(T * 5.3f); R.Roll += 9; } if (bShy) { R.Pitch = 62; R.Roll = Side * -16; } if (bCross) { R.Pitch = 58; R.Roll = Side * -26; }
			if (Is(TEXT("wave")) && bR) { R.Roll = -150 + FMath::Sin(T * 13) * 24; R.Pitch = 0; } if (Is(TEXT("cheer"))) { R.Roll = Side * 155; R.Pitch = FMath::Sin(T * 12) * 14; } if (Is(TEXT("offer"))) { R.Pitch = 86 * FMath::Min(1.f, Ex * 1.8f); R.Roll = Side * -9; } if (Is(TEXT("point")) && bR) { R.Pitch = 92 * FMath::Min(1.f, Ex * 2); R.Roll = 0; } if (Is(TEXT("comfort"))) { R.Pitch = 74 * Ex; R.Roll = Side * (24 - 30 * Ex); } if (Is(TEXT("heart"))) { R.Pitch = 72 * Ex; R.Roll = Side * -28 * Ex; } if (Is(TEXT("work"))) { R.Pitch = 54 + (bR ? FMath::Sin(T * 7) * 30 : 0); R.Roll = Side * -6; } if (Is(TEXT("glow")) && bR) { R.Pitch = 150 * FMath::Min(1.f, Ex * 2); R.Roll = -6; }
			if (bSleep) { R.Pitch = 20; R.Roll = Side * 6; }
			// Hands stay outside the coat, whatever the pose: the arm opens a little until the hand, and what it holds, is clear.
			const bool bMe = RigName == TEXT("Wander"); const float K = bMe ? 1 : FMath::Abs(P.P.Y) / 16; if (bMe && R.Roll * Side < 20 && R.Pitch < 20) R.Roll = Side * 20;
			auto In = [&](float Len, float Rad) { const FVector H = P.P + R.RotateVector(FVector(0, 0, -Len)); if (H.Z > (bMe ? 32 : 36)) return false; const FVector2D Z(H.Z, 0); const float B = bMe ? FMath::GetMappedRangeValueClamped(FVector2D(2, 33), FVector2D(21.5f, 12), Z.X) : K * FMath::GetMappedRangeValueClamped(FVector2D(2, 40), FVector2D(22, 11.5f), Z.X); return H.Size2D() < B + Rad; };
			for (int32 k = 0; k < 50 && (In(bMe ? 23 : 27, bCarry && bR && bMe ? 10 : 4.6f) || In(bMe ? 16 : 19, 5.5f)); ++k) R.Roll += Side;
		}
		else if (N.StartsWith(TEXT("Leg")))
		{
			const int32 Ix = N.EndsWith(TEXT("L")) ? 0 : N.EndsWith(TEXT("R")) ? 1 : N[3] - '0'; const float Ph = (Ix % 2 ? -1 : 1) * Sw; R.Pitch = Ph * (32 + 18 * Run) * Go; L.Z += FMath::Max(0.f, FMath::Cos(W + (Ix % 2 ? PI : 0))) * 3.2f * Go * FMath::Min(1.f, Height);
			if (bAir) { R.Pitch = Ix % 2 ? -26 : 18; L.Z += 2; } if (bGlide) { R.Pitch = -58 + Ph * 3 + 5 * FMath::Sin(T * 3 + Ix); L.Z += 6; } if (bSit) { if (bBeast || bGnarl) S.Z = .5f; else { R.Pitch = 84; L.Z = P.P.Z * .42f; } } if (bClimb) R.Pitch = 14 + Ph * 30; if (bSleep && bBeast) S.Z = .45f; if (bCrouch) S.Z = .8f; if (RigName == TEXT("Crab")) { R = FRotator(0, Ph * 24 * Go, 0); }
		}
		else if (N.StartsWith(TEXT("Eye"))) { const bool bShut = bSleep || M == TEXT("laugh") || M == TEXT("peace") || (Blink < 0 && M != TEXT("wide")); S = FVector(1, 1, bShut ? .12f : bCross || M == TEXT("tired") ? .72f : M == TEXT("wide") || M == TEXT("afraid") ? 1.22f : 1); if (bGnarl && !bShut) S *= 1 + .12f * FMath::Sin(T * 7); }
		else if (N.StartsWith(TEXT("Brow"))) { const float K = bCross ? -24 : bSad || bShy ? 22 : M == TEXT("curious") && Side > 0 ? 14 : 4; R.Roll = Side * K; L.Z += M == TEXT("wide") || M == TEXT("curious") ? 2.2f : bCross ? -1.6f : 0; }
		else if (N.StartsWith(TEXT("Ear"))) { R.Roll = Side * (6 * FMath::Sin(T * 2 + Side) + 14 * Sw * Go); if (Is(TEXT("listen"))) R.Roll = Side * 62; }
		else if (N.StartsWith(TEXT("Wing"))) R.Roll = -Side * (18 + 48 * FMath::Sin(T * (Speed > 5 ? 34 : 13)));
		else if (N == TEXT("Cape")) { R.Pitch = -3 - (Go * 11 + Run * 13) - (bGlide ? 20 : 0) - (bAir && !bGlide ? 14 : 0) + FMath::Sin(T * 3.1f) * 2; R.Pitch = FMath::Max(R.Pitch, -26.); if (bGlide) S = FVector(1.1f, 1.7f, 1.05f); if (bSit) { R.Pitch = -20; S.Z = .72f; } }
		else if (N == TEXT("Prop")) { R.Pitch = -(bCarry ? 58 : 0) + FMath::Sin(T * 2.4f) * 5 - Sw * 14 * Go; R.Roll = 13; }
		Joints[i]->SetRelativeLocationAndRotation(L, R); Joints[i]->SetRelativeScale3D(S);
	}
	// Replacement mouths, like the boxes of little faces on an animator's table.
	if (Part(TEXT("Mouth")) && RigName != TEXT("Puff")) { FString X = TalkLeft > 0 ? (FMath::Frac(T * 3.1f) < .38f ? TEXT("M_open") : FMath::Frac(T * 2.3f) < .5f ? TEXT("M_o") : TEXT("M_flat")) : bGlad ? (M == TEXT("laugh") ? TEXT("M_open") : TEXT("M_smile")) : bSad ? TEXT("M_frown") : bCross ? TEXT("M_flat") : M == TEXT("smirk") || M == TEXT("playful") ? TEXT("M_smirk") : M == TEXT("wide") || M == TEXT("afraid") || bSleep ? TEXT("M_o") : bShy || M == TEXT("tired") ? TEXT("M_flat") : TEXT("M_smile"); if (X != MouthNow) { MouthNow = X; Part(TEXT("Mouth"))->SetStaticMesh(Clay::Mesh(X)); } }
}
