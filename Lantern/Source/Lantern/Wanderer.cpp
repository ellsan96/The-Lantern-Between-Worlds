#include "Wanderer.h"
#include "Betweenlands.h"
#include "ClayRig.h"
#include "Folk.h"
#include "LanternStory.h"
#include "Net/UnrealNetwork.h"
#include "EngineUtils.h"
#include "Things.h"
#include "LongWay.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/SpringArmComponent.h"

const TArray<TPair<FString, const TCHAR*>>& AWanderer::Skins() { static const TArray<TPair<FString, const TCHAR*>> X = { { TEXT("Milk clay"), TEXT("fbe6d2") }, { TEXT("Peach clay"), TEXT("f2c1a0") }, { TEXT("Terracotta"), TEXT("c4866a") }, { TEXT("Umber"), TEXT("8a5a48") }, { TEXT("Moss"), TEXT("b4cf9a") }, { TEXT("Dusk blue"), TEXT("a5b5de") }, { TEXT("Rose"), TEXT("eeb3bd") } }; return X; }
const TArray<TPair<FString, const TCHAR*>>& AWanderer::Cloth() { static const TArray<TPair<FString, const TCHAR*>> X = { { TEXT("Tomato"), TEXT("dd7565") }, { TEXT("River"), TEXT("6f9fc4") }, { TEXT("Honey"), TEXT("ecb95a") }, { TEXT("Fern"), TEXT("84ad74") }, { TEXT("Plum"), TEXT("8b6aa5") }, { TEXT("Oat"), TEXT("ecdcc0") }, { TEXT("Night"), TEXT("4a4a6d") }, { TEXT("Blush"), TEXT("f0aeb6") } }; return X; }
const TArray<TPair<FString, FString>>& AWanderer::Hats() { static const TArray<TPair<FString, FString>> X = { { TEXT("Sprout"), TEXT("Hat_Sprout") }, { TEXT("Hood"), TEXT("Hat_Hood") }, { TEXT("Curls"), TEXT("Hat_Curls") }, { TEXT("Bobble cap"), TEXT("Hat_Cap") }, { TEXT("Little horns"), TEXT("Hat_Horns") }, { TEXT("Nothing"), TEXT("") } }; return X; }
const TArray<TPair<FString, FString>>& AWanderer::Capes() { static const TArray<TPair<FString, FString>> X = { { TEXT("Short cape"), TEXT("Cape_Short") }, { TEXT("Long cape"), TEXT("Cape_Long") }, { TEXT("Scarf"), TEXT("Cape_Scarf") }, { TEXT("Nothing"), TEXT("") } }; return X; }
const TArray<TPair<FString, const TCHAR*>>& AWanderer::Lights() { static const TArray<TPair<FString, const TCHAR*>> X = { { TEXT("Honey light"), TEXT("ffd98a") }, { TEXT("Rose light"), TEXT("ffb3b0") }, { TEXT("Sea light"), TEXT("a5e6dd") }, { TEXT("Moon light"), TEXT("cdc8ff") } }; return X; }
const TArray<FName>& AWanderer::Emotes() { static const TArray<FName> X = { TEXT("wave"), TEXT("cheer"), TEXT("bow"), TEXT("point"), TEXT("comfort"), TEXT("spin") }; return X; }
AWanderer::AWanderer()
{
	PrimaryActorTick.bCanEverTick = true; GetCapsuleComponent()->InitCapsuleSize(24, 48); GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore); bUseControllerRotationYaw = false; GetMesh()->DestroyComponent();
	Rig = CreateDefaultSubobject<UClayRig>(TEXT("Rig")); Rig->SetupAttachment(GetCapsuleComponent()); Rig->SetRelativeLocation(FVector(0, 0, -51.5f)); Boom = CreateDefaultSubobject<USpringArmComponent>(TEXT("Boom")); Boom->SetupAttachment(GetCapsuleComponent()); Boom->TargetArmLength = 340; Boom->SocketOffset = FVector(0, 0, 34); Boom->TargetOffset = FVector(0, 0, 24); Boom->bUsePawnControlRotation = true; Boom->bEnableCameraLag = true; Boom->CameraLagSpeed = 9; Boom->CameraLagMaxDistance = 90; Boom->ProbeSize = 14; Cam = CreateDefaultSubobject<UCameraComponent>(TEXT("Cam")); Cam->SetupAttachment(Boom);
	Lamp = CreateDefaultSubobject<UPointLightComponent>(TEXT("Lamp")); Lamp->SetupAttachment(GetCapsuleComponent()); Lamp->SetRelativeLocation(FVector(34, 26, 4)); Lamp->SetIntensityUnits(ELightUnits::Candelas); Lamp->SetCastShadows(false); Lamp->SourceRadius = 8; Lamp->SetAttenuationRadius(900);
	UCharacterMovementComponent* M = GetCharacterMovement(); M->bOrientRotationToMovement = true; M->RotationRate = FRotator(0, 620, 0); M->MaxWalkSpeed = 270; M->MaxAcceleration = 1500; M->BrakingDecelerationWalking = 1300; M->GroundFriction = 6.5f; M->JumpZVelocity = 520; M->GravityScale = 1.25f; M->AirControl = .55f; M->SetWalkableFloorAngle(52); M->MaxStepHeight = 34; M->BrakingDecelerationFalling = 200; M->PerchRadiusThreshold = 6; M->BrakingDecelerationFlying = 3000; bReplicates = true; M->bIgnoreClientMovementErrorChecksAndCorrection = true; M->bServerAcceptClientAuthoritativePosition = true; SetNetCullDistanceSquared(FMath::Square(60000.f));
}
ULanternStory* AWanderer::S() const { return ULanternStory::Get(this); }
bool AWanderer::HasLight() const { return S()->V(TEXT("has.light")) > 0; }
void AWanderer::BeginPlay() { Super::BeginPlay(); Rig->Build(TEXT("Wander")); Rig->Rate = 24; Rig->Param(TEXT("CanHollow"), 0); Lands = ABetweenlands::Get(this); FVector P; if (GetNetMode() == NM_Standalone && S()->Spot(TEXT("start"), P)) PutAt(P, -90); Dress(); }
void AWanderer::Dress()
{
	const FLook& L = !Controller || Mine() ? (Mine() || GetNetMode() == NM_Standalone ? S()->S->Look : NetLook) : NetLook; if (Mine() && GetNetMode() != NM_Standalone) { if (HasAuthority()) NetLook = L; else ServerLook(L); } auto At = [](const auto& A, int32 i) { return A[FMath::Clamp(i, 0, A.Num() - 1)].Value; }; const FLinearColor Sk = Clay::Hex(At(Skins(), L.Skin)), Co = Clay::Hex(At(Cloth(), L.Coat)), Ht = Clay::Hex(At(Cloth(), L.HatColor)), Cp = Clay::Hex(At(Cloth(), L.CapeColor)), Li = Clay::Hex(At(Lights(), L.Light));
	Rig->Swap(TEXT("Hat"), At(Hats(), L.Hat)); Rig->Swap(TEXT("Cape"), At(Capes(), L.Cape)); Rig->Swap(TEXT("Collar"), L.Cape < 2 ? TEXT("Cape_Collar") : L.Cape == 2 ? TEXT("Cape_Ring") : TEXT("")); Rig->Swap(TEXT("Prop"), HasLight() ? TEXT("Lantern") : TEXT("")); Rig->Tint(TEXT("Head"), Sk); Rig->Tint(TEXT("ArmL"), Sk); Rig->Tint(TEXT("ArmR"), Sk); Rig->Tint(TEXT("Body"), Co); Rig->Tint(TEXT("Hat"), L.Hat == 0 ? FLinearColor(1, 1, 1) : Ht); Rig->Tint(TEXT("Cape"), Cp); Rig->Tint(TEXT("Collar"), Cp); if (L.Hat == 0) Rig->Tint(TEXT("Hat"), Sk, 0); Rig->Param(TEXT("CanHollow"), 0); Rig->Param(TEXT("Boil"), 1); Lamp->SetLightColor(Li); static const FName F[] = { TEXT("smile"), TEXT("calm"), TEXT("curious"), TEXT("playful"), TEXT("tired") }; Rig->Mood(F[FMath::Clamp(L.Face, 0, 4)]); if (UStaticMeshComponent* P = Rig->Part(TEXT("Prop"))) (void)P;
}
void AWanderer::PutAt(const FVector& P, float Yaw) { FVector Q = P; if (!Clay::Ground(GetWorld(), Q, 60, 1200)) Clay::Ground(GetWorld(), Q, 2500, 1200); Q.Z += 50; SetActorLocation(Q, false, nullptr, ETeleportType::TeleportPhysics); SetActorRotation(FRotator(0, Yaw, 0)); GetCharacterMovement()->StopMovementImmediately(); GetCharacterMovement()->SetMovementMode(MOVE_Falling); if (Controller) Controller->SetControlRotation(FRotator(-14, Yaw, 0)); Safe = Q; bClimbing = bGliding = false; }
void AWanderer::Fold(const FString& Why)
{
	ALanternController* C = Cast<ALanternController>(Controller); if (!C || bLocked) return; bLocked = true; LastFold = Why; GetCharacterMovement()->StopMovementImmediately(); Rig->Mood(TEXT("afraid")); const bool bFall = Why == TEXT("wind");
	C->Fade([this, bFall]() { bLocked = false; FVector P = Safe; float Y = GetActorRotation().Yaw; const bool bWay = Lands && Lands->Way && Lands->Way->Fallen(); if (!bFall && bWay) P = Lands->Way->Check; else if (!bFall) S()->Spot(TEXT("sore_edge"), P, &Y); PutAt(P, Y); if (!bFall) { S()->S->Light = FMath::Max(bWay ? 45.f : 25.f, S()->S->Light - 30); S()->Add(TEXT("folded"), 1); } Dress(); }, bFall ? TEXT("The wind catches you by the collar and sets you down again, politely.") : Why == TEXT("root") ? TEXT("Something closes round your ankle, and turns you about, and sets you down where you came in. It was not looking either.") : Why == TEXT("ember") ? TEXT("The ember goes down to a pinprick. Somebody runs back to you through the dark and puts their hands round it, and round yours, until it catches.") : TEXT("The dark folds over you like a heavy coat. When it lets go, you are standing at the edge, and your lantern is still warm."), bFall ? .8f : 2.2f);
}
void AWanderer::Sit(bool b) { bSitting = b; if (b) GetCharacterMovement()->StopMovementImmediately(); }
void AWanderer::Emote(int32 N) { if (Emotes().IsValidIndex(N) && !bLocked) { Rig->Gesture(Emotes()[N], 2); Act(Emotes()[N], 0); bSitting = false; if (Lands) for (AFolk* F : Lands->People) if (F->CanTalk() && FVector::Dist(F->GetActorLocation(), GetActorLocation()) < 420) { F->Rig->Gesture(N == 0 ? TEXT("wave") : N == 1 || N == 5 ? TEXT("cheer") : TEXT("nod"), 1.6f); const FName V(*(TEXT("waved.") + F->Id.ToString())); if (S()->V(V) != S()->S->Day) { S()->Set(V, S()->S->Day); S()->DoText(TEXT("familiarity.") + F->Id.ToString() + TEXT("+1")); } } } }
void AWanderer::Hop()
{
	bSitting = false; if (bLocked) return; if (bClimbing) { bClimbing = false; ClimbOff = .5f; GetCharacterMovement()->SetMovementMode(MOVE_Falling); LaunchCharacter(ClimbN * 260 + FVector(0, 0, 330), true, true); return; } HopWish = .14f;
}
void AWanderer::Pulse()
{
	if (!HasLight() || PulseWait > 0 || bLocked) return; PulseWait = .55f; Act(TEXT("glow"), 1); Clay::Play(this, TEXT("Pulse"), .8f, bCareful ? .94f : 1); Rig->Gesture(TEXT("glow"), .9f); S()->S->Light = FMath::Max(5.f, S()->S->Light - 1.5f); const FVector P = GetActorLocation(); Unfold = 1; if (!Lands) return; Lands->Ring(P - FVector(0, 0, 40), 620); Lands->Burst(P + FVector(0, 0, 20), 10, 190);
	for (AThing* T : Lands->Things) if (T && FVector::Dist(T->GetActorLocation(), P) < 420) T->Lit(this); for (ABeast* B : Lands->Beasts) if (FVector::Dist(B->GetActorLocation(), P) < 600) B->Lit(this); if (Lands->Listener) Lands->Listener->Pulse(this); if (Lands->Way) Lands->Way->Pulse(this);
}
void AWanderer::Move(FVector2D In, bool bRun, bool bJumpHeld, bool bGlowHeld, bool bCrouchHeld)
{
	const float Dt = GetWorld()->GetDeltaSeconds(); bHeld = bJumpHeld; if (bLocked) { In = FVector2D::ZeroVector; bGlowHeld = false; } if (In.Size() > 1) In.Normalize(); if (bSitting && In.Size() > .3f) bSitting = false; bCareful = bCrouchHeld; bRunning = bRun && In.Size() > .3f && !bCareful && !bClimbing;
	const bool bGlow = bGlowHeld && HasLight() && S()->S->Light > 1; Glow = FMath::FInterpTo(Glow, bGlow ? 1.f : 0.f, Dt, bGlow ? 6 : 4);
	if (bSitting) return; const FRotator Y(0, GetControlRotation().Yaw, 0); if (bClimbing) { ClimbTick(In, Dt); return; } AddMovementInput(Y.Vector(), In.Y); AddMovementInput(FRotationMatrix(Y).GetUnitAxis(EAxis::Y), In.X);
	// Mossy walls can be climbed by simply walking into them.
	ClimbOff -= Dt; if (In.Size() > .3f && ClimbOff <= 0) { const FVector D = GetActorForwardVector(), L = GetActorLocation(); FHitResult H; FCollisionQueryParams Q(NAME_None, true, this); if (GetWorld()->SweepSingleByChannel(H, L, L + D * 80, FQuat::Identity, ECC_Visibility, FCollisionShape::MakeSphere(16), Q) && H.GetComponent() && H.GetComponent()->ComponentHasTag(TEXT("Climb")) && FMath::Abs(H.ImpactNormal.Z) < .7f) { WallC = H.GetComponent(); GetCapsuleComponent()->IgnoreComponentWhenMoving(WallC, true); bClimbing = true; bGliding = false; ClimbN = H.ImpactNormal.GetSafeNormal2D(); GetCharacterMovement()->SetMovementMode(MOVE_Flying); GetCharacterMovement()->StopMovementImmediately(); } }
}
void AWanderer::ClimbTick(FVector2D In, float Dt)
{
	const FVector L = GetActorLocation(); FHitResult H; FCollisionQueryParams Q(NAME_None, true, this); const bool bWall = GetWorld()->LineTraceSingleByChannel(H, L - FVector(0, 0, 20) + ClimbN * 10, L - FVector(0, 0, 20) - ClimbN * 95, ECC_Visibility, Q);
	if (!bWall || !H.GetComponent()->ComponentHasTag(TEXT("Climb"))) { bClimbing = false; ClimbOff = .45f; GetCharacterMovement()->SetMovementMode(MOVE_Falling); if (In.Y > 0) LaunchCharacter(-ClimbN * 230 + FVector(0, 0, 470), true, true); return; }
	ClimbN = FMath::VInterpTo(ClimbN, H.ImpactNormal.GetSafeNormal2D(), Dt, 8).GetSafeNormal2D(); const FVector Side = FVector::CrossProduct(FVector::UpVector, -ClimbN); FVector V = FVector(0, 0, 1) * In.Y * 165 + Side * In.X * 130; V += -ClimbN * ((H.ImpactPoint - L) | -ClimbN) * 0; const float Gap = FVector::Dist2D(H.ImpactPoint, L) - 34; GetCharacterMovement()->Velocity = V - ClimbN * Gap * 5; SetActorRotation(FMath::RInterpTo(GetActorRotation(), (-ClimbN).Rotation(), Dt, 10)); if (In.Y < -.3f) { FHitResult G; if (GetWorld()->LineTraceSingleByChannel(G, L, L - FVector(0, 0, 58), ECC_WorldStatic, Q)) { bClimbing = false; ClimbOff = .6f; GetCharacterMovement()->SetMovementMode(MOVE_Falling); } }
}
void AWanderer::Landed(const FHitResult& H) { Super::Landed(H); if (GetVelocity().Z < -200) Clay::Play(this, TEXT("Land"), .5f); bGliding = false; }
void AWanderer::Tick(float Dt)
{
	Super::Tick(Dt); if (GetNetMode() != NM_Standalone && !Mine()) { Others(Dt); return; } UCharacterMovementComponent* M = GetCharacterMovement(); if (!S() || !Lands) return; if (GetNetMode() != NM_Standalone && (ShowAge += Dt) > .1f) { ShowAge = 0; const uint8 Fl = uint8(int32(bCareful) | int32(bRunning) << 1 | int32(bSitting) << 2 | int32(bClimbing) << 3 | int32(bGliding) << 4 | int32(HasLight()) << 5 | int32(M->IsFalling()) << 6), G = uint8(Glow * 255); if (HasAuthority()) { NetFlags = Fl; NetGlow = G; NetLight = S()->S->Light; } else ServerShow(Fl, G, S()->S->Light); }
	if (AWanderer* F = Friend(this)) { const float Fd = FVector::Dist(F->GetActorLocation(), GetActorLocation()); if (Fd < 230 && F->Glow > .5f && F->NetLight > 8) { S()->S->Light = FMath::Min(100.f, S()->S->Light + 9 * Dt); if (!bToldFriend) { bToldFriend = true; if (ALanternController* Pc = Cast<ALanternController>(Controller)) Pc->Toast(TEXT("Two lanterns, close together, both burn better.")); } } } PulseWait -= Dt; Unfold = FMath::Max(0.f, Unfold - Dt * 1.6f); const bool bAir = M->IsFalling(); Coyote = bAir ? Coyote - Dt : .12f; const bool bHop = HopWish > 0; HopWish -= Dt; if (bHop && Coyote > 0 && !bClimbing) { HopWish = Coyote = 0; LaunchCharacter(FVector(0, 0, M->JumpZVelocity), false, true); Clay::Play(this, TEXT("Jump"), .5f, FMath::FRandRange(.95f, 1.08f)); }
	const FVector L = GetActorLocation(); const float Speed = M->Velocity.Size2D(); bWet = FVector::Dist2D(L, FVector(6000, 7200, 0)) < 1350 && L.Z < 145;
	// Gliding: hold the jump key while falling.
	Lift -= Dt; const bool bG = bAir && bHeld && (M->Velocity.Z < 40 || Lift > 0) && !bLocked && Coyote < -.12f; if (bG != bGliding) { bGliding = bG; if (bG) Clay::Play(this, TEXT("Page"), .5f, .7f); }
	M->GravityScale = bGliding ? .22f : 1.25f; M->AirControl = bGliding ? .95f : .55f; if (bGliding) { M->Velocity.Z = Lift > 0 ? FMath::FInterpTo(M->Velocity.Z, 560, Dt, 2.2f) : FMath::Max(M->Velocity.Z, -118.f); } M->MaxWalkSpeed = bGliding ? 640 : bCareful ? 125 : bWet ? 150 : bRunning ? 500 : 270; M->RotationRate.Yaw = bGliding ? 160 : 620;
	Rig->Speed = bClimbing ? M->Velocity.Size() : Speed; Rig->bAir = bAir && Coyote < 0; Rig->bGlide = bGliding; Rig->bCrouch = bCareful; Rig->bSit = bSitting; Rig->bClimb = bClimbing; Rig->bCarry = HasLight(); Rig->Lean = FMath::FInterpTo(Rig->Lean, bGliding ? FMath::Clamp(float(FMath::FindDeltaAngleDegrees(GetActorRotation().Yaw, GetControlRotation().Yaw)) * .6f, -28.f, 28.f) : 0.f, Dt, 4);
	if (WallC && !bClimbing) { GetCapsuleComponent()->IgnoreComponentWhenMoving(WallC, false); WallC = nullptr; } StepAcc += (!bAir && !bClimbing) ? Speed * Dt : 0; if (StepAcc > (bRunning ? 105 : 66)) { StepAcc = 0; Clay::Play(this, FString::Printf(TEXT("Step%d"), FMath::RandHelper(3)), bCareful ? .12f : .32f, FMath::FRandRange(.9f, 1.12f)); }
	// The lantern: comes back by daylight and near fires and flowers, thins out in the Hollow.
	const float C = Lands->Corruption(L); float& Lt = S()->S->Light; if (HasLight() && !bLocked) { Lt += Dt * (C > .3f ? -1.1f : S()->Night() ? .35f : 1.3f); Lt -= Glow * 2.4f * Dt; Lt = FMath::Clamp(Lt, C > .3f ? 0.f : 8.f, 100.f); } const float Br = HasLight() ? (.35f + .65f * FMath::Clamp(Lt / 45, 0.f, 1.f)) : 0, Want = Br * (bCareful && Glow < .2f ? .25f : 1) * ((S()->Night() || C > .3f ? 5.5f : 1.2f) + Glow * 26 + Unfold * 22) * (1 + .05f * FMath::Sin(GetWorld()->GetTimeSeconds() * 7)); Lamp->SetIntensity(FMath::FInterpTo(Lamp->Intensity, Want, Dt, 9)); Lamp->SetAttenuationRadius(700 + 600 * Glow); Lamp->SetVisibility(Br > 0); if (UStaticMeshComponent* P = Rig->Part(TEXT("Prop"))) P->SetScalarParameterValueOnMaterials(TEXT("Glow"), (.7f + 1.8f * Br + 2.6f * Glow + 3 * Unfold) * (bCareful && Glow < .2f ? .4f : 1));
	if (!bAir && !bClimbing && (C < .2f || (Lands->Way && Lands->Way->Fallen()))) { SafeAge += Dt; if (SafeAge > .8f && L.Size2D() < 13300 && M->CurrentFloor.IsWalkableFloor()) { SafeAge = 0; Safe = L; } } if (L.Z < -1700 || (L.Size2D() > 15600 && L.Z < -300)) Fold(TEXT("wind"));
	Boom->TargetArmLength = FMath::FInterpTo(Boom->TargetArmLength, bGliding ? 470 : bCareful ? 270 : bSitting ? 300 : L.Size2D() > 0 && FVector::Dist2D(L, FVector(-1400, 1900, 0)) < 290 ? 210 : 350, Dt, 2.5f); const ULanternSettings* Set = S()->Settings; Cam->SetFieldOfView(FMath::FInterpTo(Cam->FieldOfView, Set->Fov + (bGliding && !Set->bReduceMotion ? 7 : 0), Dt, 3));
}
