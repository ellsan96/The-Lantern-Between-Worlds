// What the notebook says to do, step by step: which key, and the exact thing the marker stands on.
#include "Wanderer.h"
#include "Betweenlands.h"
#include "Folk.h"
#include "LanternStory.h"
#include "LongWay.h"
#include "Things.h"

bool ALanternController::Guide(const FQuest& Q, int32 St, FString& How, FVector& P) const
{
	const FString I = Q.Id.ToString(), E = KeyName(TEXT("Use")), F = KeyName(TEXT("Glow")), Ping = KeyName(TEXT("Pulse")), Soft = KeyName(TEXT("Careful")), Hop = KeyName(TEXT("Jump")); const ABetweenlands* L = Lands(); const FVector Me = W()->GetActorLocation();
	auto V = [this](const FString& N) { return S()->V(FName(*N)); }; auto Spot = [&](const TCHAR* N) { return S()->Spot(FName(N), P); };
	auto Closest = [&](TFunctionRef<bool(const AThing*)> Ok) { const AThing* B = nullptr; float D = 1e18f; for (const AThing* T : L->Things) if (T && Ok(T)) if (const float X = FVector::DistSquared2D(T->Base, Me); X < D) { D = X; B = T; } if (B) P = B->Base; return B != nullptr; };
	auto Wait = [&](const FString& Why) { How = Why + FString::Printf(TEXT(" Sit down by the fire in the square with %s, and the hours will pass quickly."), *E); return Spot(TEXT("hearth")); };
	auto Person = [&](FName Who) { const AFolk* A = L->Folk(Who); if (!A) return false; const FString N = S()->People[Who].Name; if (!A->CanTalk()) return Wait(N + TEXT(" is indoors now.")); How = FString::Printf(TEXT("Go to %s and press %s to talk."), *N, *E); P = A->GetActorLocation(); return true; };
	auto Gather = [&](const TCHAR* Model, const TCHAR* Item, const TCHAR* Name, int32 Need) { const int32 Have = V(FString(TEXT("item.")) + Item); if (Have >= Need) return 0; if (Closest([&](const AThing* T) { return T->Kind == EThing::Pickup && T->Model == Model && !T->Prompt().IsEmpty(); })) How = FString::Printf(TEXT("Gather %s with %s: you have %d of %d."), Name, *E, Have, Need); else Wait(FString::Printf(TEXT("You have picked all the %s there is. More will be there in a day or two."), Name)); return 1; };
	auto Bench = [&](const TCHAR* What) { How = FString::Printf(TEXT("Go to the bench by the fire, press %s and make the %s."), *E, What); return Closest([](const AThing* T) { return T->Kind == EThing::Stall; }); };
	auto Part = [&](const TCHAR* G) { return Closest([&](const AThing* T) { return T->Kind == EThing::Way && T->Group == G && L->Way->Shown(T); }); };

	if (I == TEXT("home")) { if (St == 1) { How = FString::Printf(TEXT("Stand next to it and press %s."), *E); for (const ABeast* B : L->Beasts) if (B->Id == TEXT("tumble")) { P = B->GetActorLocation(); return true; } return Spot(TEXT("seedling")); } How = TEXT("Walk to the marker. It will come after you by itself."); return Spot(TEXT("nest")); }
	if (I == TEXT("bell") && St == 1) { How = FString::Printf(TEXT("Look at the wet sand on the river bank and press %s."), *E); return Closest([](const AThing* T) { return T->Kind == EThing::Clapper; }) || Spot(TEXT("riverbank")); }
	if (I == TEXT("quiet") && St == 3) { if (!V(TEXT("item.basket"))) { if (Gather(TEXT("Berry"), TEXT("berry"), TEXT("berries"), 3) || Gather(TEXT("Felt_"), TEXT("felt"), TEXT("felt"), 1)) return true; return Bench(TEXT("picnic basket")); } if (!V(TEXT("evening"))) return Wait(TEXT("The basket is ready. The picnic is in the evening, after half past five.")); return Person(TEXT("bastian")); }
	if (I == TEXT("chime")) { if (!V(TEXT("item.chime"))) { if (Gather(TEXT("Shell"), TEXT("shell"), TEXT("shells"), 3) || Gather(TEXT("Wax"), TEXT("wax"), TEXT("wax"), 1)) return true; return Bench(TEXT("shell chime")); } return Person(TEXT("pip")); }
	if (I == TEXT("fish") && St == 1)
	{
		FVector To; S()->Spot(TEXT("mem_islet"), To); auto Wrong = [&](const AThing* T) { return T->Kind == EThing::Vane && FMath::Abs(FMath::FindDeltaAngleDegrees(T->Turn, (To - T->Base).Rotation().Yaw)) >= 28; }; int32 n = 0; for (const AThing* T : L->Things) if (T && Wrong(T)) ++n;
		How = FString::Printf(TEXT("Stand by the tin fish at the marker and press %s until it rings like a bell. Then it looks at the floating rock. %d of 3 are right."), *E, 3 - n); return Closest(Wrong) || Closest([](const AThing* T) { return T->Kind == EThing::Vane; });
	}
	if (I == TEXT("fish") && St == 2) { FVector Air; S()->Spot(TEXT("updraft"), Air); if (Me.Z > Air.Z + 900) { How = FString::Printf(TEXT("Keep holding %s and glide to the floating rock."), *Hop); return Spot(TEXT("mem_islet")); } How = FString::Printf(TEXT("Walk into the rising air beside the mill, jump, and keep holding %s. It carries you up. Then glide to the floating rock."), *Hop); return Spot(TEXT("updraft")); }
	if (I == TEXT("lamps") && St == 1) { How = FString::Printf(TEXT("Go to the dark lamp at the marker and press %s."), *E); return Closest([&](const AThing* T) { return T->Kind == EThing::Lamp && V(TEXT("off.") + T->Id.ToString()); }); }
	if (I == TEXT("lost") && St < 3) { if (St == 2) { How = TEXT("Walk to the marker. Button comes after you."); return Spot(TEXT("pasture")); } How = FString::Printf(TEXT("Hold %s to walk softly, do not shine, and press %s when you are next to Button."), *Soft, *E); for (const ABeast* B : L->Beasts) if (B->Id == TEXT("button")) { P = B->GetActorLocation(); return true; } }
	if (I == TEXT("errand")) for (FName Who : S()->PeopleOrder) if (V(TEXT("errand.to.") + Who.ToString())) return Person(Who);

	if (I == TEXT("sore") && St == 2 && L->Listener) { P = L->Listener->GetActorLocation(); How = FString::Printf(TEXT("Go near it, without shining. Press %s once, wait three seconds, press %s again, and once more. Slowly, like a bell."), *Ping, *Ping); return true; }
	if (I == TEXT("sore") && St == 3) { How = S()->S->Light < 40 ? FString::Printf(TEXT("Your lantern is too tired. Wake a flower bud with %s, or rest by a fire, until it is bright again."), *E) : FString::Printf(TEXT("Go to the old lamp and press %s to give it your light."), *E); if (S()->S->Light < 40 && Closest([](const AThing* T) { return T->Kind == EThing::Bud && !T->Prompt().IsEmpty(); })) return true; return Spot(TEXT("heart")); }
	if (I == TEXT("gate")) { How = FString::Printf(TEXT("Climb to the round roof in the north, stand before the light and press %s."), *E); return Spot(TEXT("sanctuary")); }
	if (I == TEXT("dark") && St == 1) { for (const TCHAR* Who : { TEXT("orla"), TEXT("bastian"), TEXT("fenna"), TEXT("moss") }) if (!V(FString(TEXT("prep.")) + Who)) if (const AFolk* A = L->Folk(Who); A && A->CanTalk()) return Person(Who); return Wait(TEXT("They are all indoors now.")); }
	if (I == TEXT("dark")) { if (L->Way->VigilT >= 0) { const AThing* B = nullptr; for (const AThing* T : L->Way->Parts) if (T->Group == TEXT("bowl") && (!B || L->Way->Level(T) < L->Way->Level(B))) B = T; How = FString::Printf(TEXT("Keep the five bowls burning: run to the weakest one, at the marker, and press %s. The light in the middle fills your lantern."), *E); if (B) P = B->Base; return B != nullptr; } How = FString::Printf(TEXT("Stand before the light and press %s when you are ready."), *E); return Spot(TEXT("sanctuary")); }
	if (I == TEXT("way")) switch (St)
	{
	case 1: How = FString::Printf(TEXT("Hold %s to shine. A spark shows itself in your light. Then press %s."), *F, *E); return Part(TEXT("mote"));
	case 2: How = FString::Printf(TEXT("Stand in front of the sunken door at the marker and hold %s until it has come up."), *F); return Closest([&](const AThing* T) { return T->Kind == EThing::Way && T->Group == TEXT("door") && L->Way->Level(T) < 1; });
	case 3: How = FString::Printf(TEXT("Find the red thread at the marker and press %s. Turn round often: the roots stop when you look at them."), *E); return Part(TEXT("thread"));
	case 4: How = FString::Printf(TEXT("Press %s once, slowly, and the dolls fall asleep. Then walk to the drawing at the marker and press %s."), *Ping, *E); return Part(TEXT("piece"));
	case 5: How = FString::Printf(TEXT("Sit down by the fire with %s and stay for a little while."), *E); return Spot(TEXT("hearth"));
	case 6: How = FString::Printf(TEXT("Press %s at the winch, then run to the other one and press %s there too, before the first runs back. Hold %s when the wind blows."), *E, *E, *Soft); return Closest([&](const AThing* T) { return T->Kind == EThing::Way && T->Group == TEXT("winch") && L->Way->Level(T) <= 0; }) || Spot(TEXT("bridge_w"));
	case 7: How = FString::Printf(TEXT("Go over the bridge to the Heart Lamp and take the ember with %s."), *E); return Part(TEXT("last"));
	case 8: How = FString::Printf(TEXT("Carry it to the Sanctuary in the north and press %s there. If your lantern fades, stand next to somebody."), *E); return Part(TEXT("give"));
	default: break;
	}
	const FQuestStage* Z = Q.Stages.Find(St); if (!Z || Z->Spot.IsNone()) return false; if (L->Folk(Z->Spot)) return Person(Z->Spot); return S()->Spot(Z->Spot, P);
}
