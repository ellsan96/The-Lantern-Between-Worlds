#include "LanternStory.h"
#include "Dom/JsonObject.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "HAL/FileManager.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonSerializer.h"

TArray<FString>* ULanternStory::Trouble = nullptr;
static FString Cut(FString& X, const TCHAR* At) { FString L, R; if (X.Split(At, &L, &R)) { X = R; return L.TrimStartAndEnd(); } L = X; X.Reset(); return L.TrimStartAndEnd(); }
static const FName Dims[] = { TEXT("trust"), TEXT("affection"), TEXT("respect"), TEXT("comfort"), TEXT("resentment"), TEXT("familiarity") };
static const TArray<FString> KnownCommands = { TEXT("mem"), TEXT("repair"), TEXT("promise"), TEXT("keep"), TEXT("cine"), TEXT("sfx"), TEXT("toast"), TEXT("weather"), TEXT("time"), TEXT("go"), TEXT("free"), TEXT("follow"), TEXT("stay"), TEXT("gesture"), TEXT("note"), TEXT("bigbell"), TEXT("generate"), TEXT("wake"), TEXT("fall"), TEXT("ending"), TEXT("tp"), TEXT("save"), TEXT("light"), TEXT("listener"), TEXT("break") };

ULanternStory* ULanternStory::Get(const UObject* O) { const UWorld* W = O ? O->GetWorld() : nullptr; UGameInstance* G = W ? W->GetGameInstance() : nullptr; return G ? G->GetSubsystem<ULanternStory>() : nullptr; }
void ULanternStory::Initialize(FSubsystemCollectionBase& C)
{
	Super::Initialize(C); Trouble = &Problems; LoadContent(); Trouble = nullptr;
	Settings = Cast<ULanternSettings>(UGameplayStatics::LoadGameFromSlot(TEXT("LanternSettings"), 0)); if (!Settings) Settings = NewObject<ULanternSettings>(this);
	S = NewObject<ULanternSave>(this); S->Version = ULanternSave::Latest;
}

// ------------------------------------------------------------ reading the story files
void ULanternStory::ParseConds(const FString& X, TArray<FCond>& Out, const FString& Where)
{
	TArray<FString> P; X.ParseIntoArray(P, TEXT(","));
	for (FString Q : P)
	{
		Q.TrimStartAndEndInline(); if (Q.IsEmpty()) continue; FCond C; if (Q.RemoveFromStart(TEXT("!"))) C.bNot = true;
		int32 i = 0; while (i < Q.Len() && !FCString::Strchr(TEXT("<>=!"), Q[i])) ++i;
		if (i < Q.Len()) { C.Var = FName(*Q.Left(i).TrimStartAndEnd()); const bool bEq = i + 1 < Q.Len() && Q[i + 1] == '='; C.Op = Q[i] == '<' ? (bEq ? 'l' : '<') : Q[i] == '>' ? (bEq ? 'g' : '>') : Q[i] == '!' ? '!' : '='; const FString N = Q.Mid(i + (bEq ? 2 : 1)).TrimStartAndEnd(); if (!N.IsNumeric() && Trouble) Trouble->Add(Where + TEXT(": bad condition ") + Q); C.Value = FCString::Atoi(*N); }
		else C.Var = FName(*Q);
		Out.Add(C);
	}
}
void ULanternStory::ParseEffects(const FString& X, TArray<FEffect>& Out, const FString& Where)
{
	TArray<FString> P; X.ParseIntoArray(P, TEXT(","));
	for (FString Q : P)
	{
		Q.TrimStartAndEndInline(); if (Q.IsEmpty()) continue; FEffect E; int32 i;
		if (Q.FindChar(':', i)) { E.Command = Q.Left(i).TrimStartAndEnd(); Q.Mid(i + 1).ParseIntoArray(E.Args, TEXT(":")); for (FString& A : E.Args) A.TrimStartAndEndInline(); if (!KnownCommands.Contains(E.Command) && Trouble) Trouble->Add(Where + TEXT(": unknown command ") + E.Command); Out.Add(E); continue; }
		if (KnownCommands.Contains(Q)) { E.Command = Q; Out.Add(E); continue; }
		i = 0; while (i < Q.Len() && !FCString::Strchr(TEXT("+-="), Q[i])) ++i;
		E.Var = FName(*Q.Left(i).TrimStartAndEnd()); if (i < Q.Len()) { E.Op = Q[i]; const FString N = Q.Mid(i + 1).TrimStartAndEnd(); if (!N.IsNumeric() && Trouble) Trouble->Add(Where + TEXT(": bad effect ") + Q); E.Value = FCString::Atoi(*N); } Out.Add(E);
	}
}
/** People files: who they are, their day, and everything they can say. */
void ULanternStory::LoadPeople(const FString& File)
{
	TArray<FString> L; FFileHelper::LoadFileToStringArray(L, *File); FPersona* P = nullptr; FNode* N = nullptr; const FString Base = FPaths::GetBaseFilename(File); int32 No = 0;
	for (FString X : L)
	{
		++No; X.TrimStartAndEndInline(); if (X.IsEmpty() || X[0] == '#') continue; const FString Where = FString::Printf(TEXT("%s:%d"), *Base, No);
		if (X.RemoveFromStart(TEXT("person "))) { FString Id = Cut(X, TEXT("|")); FPersona Q; Q.Id = FName(*Id); Q.Name = Cut(X, TEXT("|")); Q.Voice = FCString::Atoi(*Cut(X, TEXT("|"))); Q.Pitch = FCString::Atof(*Cut(X, TEXT("|"))); Q.About = X.TrimStartAndEnd(); PeopleOrder.AddUnique(Q.Id); P = &People.Add(Q.Id, Q); N = nullptr; continue; }
		if (X.RemoveFromStart(TEXT("== ")))
		{
			FString C; FString H = X; if (X.Split(TEXT("?"), &H, &C)) {} FNode Q; TArray<FString> W; H.ParseIntoArrayWS(W); Q.Id = FName(*W[0]); Q.Npc = P ? P->Id : NAME_None; { FString Who, Rest; if (W[0].Split(TEXT("."), &Who, &Rest) && People.Contains(FName(*Who))) Q.Npc = FName(*Who); } for (int32 i = 1; i < W.Num(); ++i) { if (W[i].StartsWith(TEXT("prio="))) Q.Prio = FCString::Atoi(*W[i].Mid(5)); else if (W[i] == TEXT("once")) Q.bOnce = true; else Problems.Add(Where + TEXT(": what is ") + W[i]); }
			ParseConds(C, Q.If, Where); if (Nodes.Contains(Q.Id)) Problems.Add(Where + TEXT(": twice ") + Q.Id.ToString()); N = &Nodes.Add(Q.Id, Q); continue;
		}
		if (!P) { Problems.Add(Where + TEXT(": text before anybody was introduced")); continue; }
		if (!N)
		{
			if (X.RemoveFromStart(TEXT("day "))) { FSchedule D; FString C, H = X; X.Split(TEXT("?"), &H, &C); TArray<FString> W; H.ParseIntoArrayWS(W); D.From = FCString::Atof(*W[0]); D.Spot = FName(*W[1]); D.Act = W.Num() > 2 ? FName(*W[2]) : FName(TEXT("stand")); ParseConds(C, D.If, Where); P->Day.Add(D); }
			else if (X.RemoveFromStart(TEXT("bond "))) { TArray<FString> W; X.ParseIntoArrayWS(W); for (int32 i = 0; i + 1 < W.Num(); i += 2) P->Bonds.Add(FName(*W[i]), FCString::Atoi(*W[i + 1])); }
			else if (X.RemoveFromStart(TEXT("fact ")) || X.StartsWith(TEXT("bark "))) { const bool bBark = X.RemoveFromStart(TEXT("bark ")); FString C = X.Contains(TEXT("|")) ? Cut(X, TEXT("|")) : FString(); TArray<FCond> Q; ParseConds(C, Q, Where); (bBark ? P->Barks : P->Facts).Add({ Q, X.TrimStartAndEnd() }); }
			else Problems.Add(Where + TEXT(": not understood: ") + X.Left(40)); continue;
		}
		if (X.RemoveFromStart(TEXT("-> "))) { N->Next = FName(*X); continue; }
		if (X.RemoveFromStart(TEXT("@"))) { ParseEffects(X, N->Do, Where); continue; }
		if (X.RemoveFromStart(TEXT("* ")))
		{
			FChoice C; C.Text = Cut(X, TEXT("|")); while (!X.IsEmpty()) { FString Q = Cut(X, TEXT("|")); if (Q.RemoveFromStart(TEXT("->"))) C.Next = FName(*Q.TrimStartAndEnd()); else if (Q.RemoveFromStart(TEXT("?"))) ParseConds(Q, C.If, Where); else if (Q.RemoveFromStart(TEXT("@"))) ParseEffects(Q, C.Do, Where); else if (!Q.IsEmpty()) C.Tone = Q; } N->Choices.Add(C); continue;
		}
		FLine Y; Y.Who = P->Id; if (X.RemoveFromStart(TEXT("~ "))) Y.Who = NAME_None; else if (!X.RemoveFromStart(TEXT("- "))) { FString Who; int32 i; if (X.FindChar(':', i) && i < 12) { Who = X.Left(i).ToLower(); X = X.Mid(i + 1).TrimStart(); Y.Who = FName(*Who); } else Problems.Add(Where + TEXT(": not understood: ") + X.Left(40)); }
		if (X.StartsWith(TEXT("["))) { FString M = X.Mid(1); Y.Mood = FName(*Cut(M, TEXT("]"))); X = M.TrimStart(); } Y.Text = X; N->Lines.Add(Y);
	}
}
/** Everything that is not a conversation: quests, memories, promises, places that notice you, camera moments. */
void ULanternStory::LoadStory(const FString& File)
{
	TArray<FString> L; FFileHelper::LoadFileToStringArray(L, *File); const FString Base = FPaths::GetBaseFilename(File); int32 No = 0; FQuest* Q = nullptr; FTrigger* G = nullptr; TArray<FShot>* C = nullptr;
	for (FString X : L)
	{
		++No; X.TrimStartAndEndInline(); if (X.IsEmpty() || X[0] == '#') continue; const FString Where = FString::Printf(TEXT("%s:%d"), *Base, No);
		if (X.RemoveFromStart(TEXT("quest "))) { FQuest N; N.Id = FName(*Cut(X, TEXT("|"))); N.Title = Cut(X, TEXT("|")); N.Who = FName(*Cut(X, TEXT("|"))); N.Kind = Cut(X, TEXT("|")); N.Weight = FCString::Atoi(*X); Q = &Quests[Quests.Add(N)]; G = nullptr; C = nullptr; }
		else if (X.RemoveFromStart(TEXT("memory "))) { FMemoryDef M; const FName Id(*Cut(X, TEXT("|"))); M.Weight = FCString::Atoi(*Cut(X, TEXT("|"))); M.bPrivate = Cut(X, TEXT("|")) == TEXT("private"); M.Text = X.TrimStartAndEnd(); MemoryDefs.Add(Id, M); }
		else if (X.RemoveFromStart(TEXT("promise "))) { FPromiseDef M; const FName Id(*Cut(X, TEXT("|"))); M.Npc = FName(*Cut(X, TEXT("|"))); M.Days = FCString::Atoi(*Cut(X, TEXT("|"))); M.Text = X.TrimStartAndEnd(); PromiseDefs.Add(Id, M); }
		else if (X.RemoveFromStart(TEXT("text "))) { const FName Id(*Cut(X, TEXT("|"))); Texts.Add(Id, X.TrimStartAndEnd().Replace(TEXT("\\n"), TEXT("\n"))); }
		else if (X.RemoveFromStart(TEXT("errand "))) { FErrand E; E.From = FName(*Cut(X, TEXT("|"))); E.To = FName(*Cut(X, TEXT("|"))); E.Item = Cut(X, TEXT("|")); E.Why = Cut(X, TEXT("|")); E.Thanks = X.TrimStartAndEnd(); Errands.Add(E); }
		else if (X.RemoveFromStart(TEXT("cine "))) { C = &Cines.Add(FName(*X)); Q = nullptr; G = nullptr; }
		else if (X.RemoveFromStart(TEXT("near "))) { FTrigger N; FString If, H = X; X.Split(TEXT("?"), &H, &If); TArray<FString> W; H.ParseIntoArrayWS(W); N.Id = FName(*W[0]); N.Spot = FName(*W[1]); N.Radius = FCString::Atof(*W[2]); N.bRepeat = W.Num() > 3 && W[3] == TEXT("again"); ParseConds(If, N.If, Where); G = &Triggers[Triggers.Add(N)]; Q = nullptr; C = nullptr; }
		else if (C && X.RemoveFromStart(TEXT("shot "))) { FShot H; auto Vec = [](const FString& A) { TArray<FString> W; A.ParseIntoArrayWS(W); return FVector(FCString::Atof(*W[0]), -FCString::Atof(*W[1]), FCString::Atof(*W[2])) * 100; }; H.From = Vec(Cut(X, TEXT("|"))); H.Look = Vec(Cut(X, TEXT("|"))); H.Time = FCString::Atof(*Cut(X, TEXT("|"))); H.Text = X.TrimStartAndEnd(); C->Add(H); }
		else if (G && X.RemoveFromStart(TEXT("@"))) ParseEffects(X, G->Do, Where);
		else if (G && X.RemoveFromStart(TEXT("~ "))) G->Say.Add(X);
		else if (Q && X.RemoveFromStart(TEXT("offer "))) ParseConds(X, Q->Offer, Where);
		else if (Q && X.RemoveFromStart(TEXT("needs "))) { TArray<FString> W; X.ParseIntoArrayWS(W); for (const FString& A : W) Q->Needs.Add(FName(*A)); }
		else if (Q && X == TEXT("repeat")) Q->bRepeat = true;
		else if (Q && FChar::IsDigit(X[0])) { FString H = Cut(X, TEXT("|")); FString A, B; if (!H.Split(TEXT("@"), &A, &B)) A = H; const int32 n = FCString::Atoi(*A); if (n >= 100) Q->Ends.Add(n, X.TrimStartAndEnd()); else { FQuestStage Z; Z.Text = X.TrimStartAndEnd(); Z.Spot = FName(*B.TrimStartAndEnd()); if (B.IsEmpty()) Z.Spot = NAME_None; Q->Stages.Add(n, Z); } }
		else Problems.Add(Where + TEXT(": not understood: ") + X.Left(40));
	}
}
void ULanternStory::LoadContent()
{
	const FString D = FPaths::ProjectContentDir() / TEXT("Data/"); FString J; TSharedPtr<FJsonObject> O;
	if (FFileHelper::LoadFileToString(J, *(D + TEXT("layout.json"))) && FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(J), O) && O)
		for (const auto& K : O->GetObjectField(TEXT("spots"))->Values) { const auto& A = K.Value->AsArray(); Spots.Add(FName(*FString(*K.Key)), FVector4(A[0]->AsNumber() * 100, -A[1]->AsNumber() * 100, A[2]->AsNumber() * 100, -A[3]->AsNumber())); }
	else Problems.Add(TEXT("layout.json could not be read"));
	TArray<FString> F; IFileManager::Get().FindFiles(F, *(D + TEXT("people_*.txt")), true, false); F.Sort(); for (const FString& X : F) LoadPeople(D + X);
	F.Reset(); IFileManager::Get().FindFiles(F, *(D + TEXT("story_*.txt")), true, false); F.Sort(); for (const FString& X : F) LoadStory(D + X);
	CheckContent();
}
bool ULanternStory::Spot(FName Id, FVector& P, float* Yaw) const { const FVector4* X = Spots.Find(Id); if (!X) return false; P = FVector(X->X, X->Y, X->Z); if (Yaw) *Yaw = X->W; return true; }
/** Looks for dead ends before a player can find them. */
void ULanternStory::CheckContent()
{
	auto Bad = [this](const FString& X) { Problems.Add(X); }; auto Place = [&](FName Sp, const FString& W) { if (!Sp.IsNone() && Sp != TEXT("anywhere") && !Spots.Contains(Sp) && !People.Contains(Sp)) Bad(W + TEXT(": no such place ") + Sp.ToString()); };
	auto Eff = [&](const TArray<FEffect>& E, const FString& W) { for (const FEffect& X : E) { auto A = [&](int32 i) { return X.Args.IsValidIndex(i) ? FName(*X.Args[i]) : NAME_None; }; if (X.Command == TEXT("mem") && !MemoryDefs.Contains(A(0))) Bad(W + TEXT(": no memory ") + A(0).ToString()); if ((X.Command == TEXT("promise") || X.Command == TEXT("keep") || X.Command == TEXT("break")) && !PromiseDefs.Contains(A(0))) Bad(W + TEXT(": no promise ") + A(0).ToString()); if (X.Command == TEXT("cine") && !Cines.Contains(A(0))) Bad(W + TEXT(": no scene ") + A(0).ToString()); if (X.Command == TEXT("go")) { if (!People.Contains(A(0))) Bad(W + TEXT(": nobody called ") + A(0).ToString()); Place(A(1), W); } if (X.Command == TEXT("tp")) Place(A(0), W);
		FString V_ = X.Var.ToString(); if (V_.RemoveFromStart(TEXT("quest."))) { const FQuest* Q = Quest(FName(*V_)); if (!Q) Bad(W + TEXT(": no quest ") + V_); else if (X.Op == '=' && X.Value > 0 && !Q->Stages.Contains(X.Value) && !Q->Ends.Contains(X.Value)) Bad(FString::Printf(TEXT("%s: quest %s has no part %d"), *W, *V_, X.Value)); } } };
	for (const auto& K : Nodes)
	{
		const FNode& N = K.Value; const FString W = K.Key.ToString(); if (!N.Next.IsNone() && !Nodes.Contains(N.Next)) Bad(W + TEXT(": leads nowhere: ") + N.Next.ToString()); Eff(N.Do, W); if (N.Lines.IsEmpty()) Bad(W + TEXT(": says nothing"));
		bool bWayOut = N.Choices.IsEmpty(); for (const FChoice& C : N.Choices) { if (!C.Next.IsNone() && !Nodes.Contains(C.Next)) Bad(W + TEXT(": choice leads nowhere: ") + C.Next.ToString()); Eff(C.Do, W); bWayOut |= C.If.IsEmpty(); } if (!bWayOut) Bad(W + TEXT(": every answer can be locked"));
	}
	for (const auto& K : People) { for (const FSchedule& D : K.Value.Day) Place(D.Spot, K.Key.ToString()); bool bHub = false; for (const auto& N : Nodes) bHub |= N.Value.Npc == K.Key && N.Value.Prio >= 0 && !N.Value.bOnce && N.Value.If.IsEmpty(); if (!bHub) Bad(K.Key.ToString() + TEXT(": may have nothing to say")); }
	for (const FQuest& Q : Quests) { for (const auto& Z : Q.Stages) Place(Z.Value.Spot, Q.Id.ToString()); FString Y; if (Q.Ends.IsEmpty()) Bad(Q.Id.ToString() + TEXT(": can never end")); for (FName N : Q.Needs) { const FString A = N.ToString(); if (!Spots.Contains(N) && !A.StartsWith(TEXT("item."))) Bad(Q.Id.ToString() + TEXT(": needs unknown ") + A); }
		for (const auto& E : Q.Ends) { bool bSet = false; const FName Var(*(TEXT("quest.") + Q.Id.ToString())); auto Has = [&](const TArray<FEffect>& X) { for (const FEffect& A : X) bSet |= A.Var == Var && A.Op == '=' && A.Value == E.Key; }; for (const auto& K : Nodes) { Has(K.Value.Do); for (const FChoice& C : K.Value.Choices) Has(C.Do); } for (const FTrigger& G : Triggers) Has(G.Do); if (!bSet && !Texts.Contains(FName(*FString::Printf(TEXT("byworld.%s.%d"), *Q.Id.ToString(), E.Key)))) Bad(FString::Printf(TEXT("%s: ending %d is never reached"), *Q.Id.ToString(), E.Key)); } }
	for (const FTrigger& G : Triggers) { Place(G.Spot, G.Id.ToString()); Eff(G.Do, G.Id.ToString()); }
	for (const FErrand& E : Errands) if (!People.Contains(E.From) || !People.Contains(E.To)) Bad(TEXT("errand between unknown people"));
}
FString ULanternStory::Fill(const FString& In) const
{
	if (!In.Contains(TEXT("{"))) return In; FString X = In;
	if (Errands.IsValidIndex(V(TEXT("errand.which")) - 1)) { const FErrand& E = Errands[V(TEXT("errand.which")) - 1]; X = X.Replace(TEXT("{item}"), *E.Item).Replace(TEXT("{why}"), *E.Why).Replace(TEXT("{thanks}"), *E.Thanks).Replace(TEXT("{from}"), *People[E.From].Name).Replace(TEXT("{to}"), *People[E.To].Name); }
	return X.Replace(TEXT("{place}"), *T(FString::Printf(TEXT("lost.place.%d"), V(TEXT("lost.place"))))).Replace(TEXT("{lamps}"), *FString::FromInt(V(TEXT("lamps.lit"))));
}

// ------------------------------------------------------------ state
int32 ULanternStory::V(FName Var) const
{
	if (const int32* X = S->Vars.Find(Var)) return *X; const FString N = Var.ToString();
	if (N == TEXT("day")) return S->Day; if (N == TEXT("hour")) return FMath::FloorToInt32(S->Hour); if (N == TEXT("night")) return Night(); if (N == TEXT("evening")) return S->Hour >= 17.5f && S->Hour < 22; if (N == TEXT("morning")) return S->Hour >= 5.5f && S->Hour < 11;
	if (N == TEXT("light")) return FMath::RoundToInt32(S->Light); if (N.StartsWith(TEXT("weather."))) return S->Weather == FName(*N.Mid(8)); if (N == TEXT("frags")) { int32 k = 0; for (int32 i = 1; i <= 6; ++i) k += S->Vars.Contains(FName(*FString::Printf(TEXT("frag.%d"), i))); return k; }
	if (N.StartsWith(TEXT("knows."))) { FString A, B; if (N.Mid(6).Split(TEXT("."), &A, &B)) return Knows(FName(*A), FName(*B)); }
	if (N.StartsWith(TEXT("kept."))) return PromiseState(FName(*N.Mid(5))) == 1; if (N.StartsWith(TEXT("broke."))) return PromiseState(FName(*N.Mid(6))) == 2; if (N.StartsWith(TEXT("promised."))) return PromiseState(FName(*N.Mid(9))) >= 0; if (N.StartsWith(TEXT("open."))) return PromiseState(FName(*N.Mid(5))) == 0;
	if (N.StartsWith(TEXT("done."))) return V(FName(*(TEXT("quest.") + N.Mid(5)))) >= 100;
	return 0;
}
void ULanternStory::Set(FName Var, int32 Value) { if (V(Var) == Value && S->Vars.Contains(Var)) return; S->Vars.Add(Var, Value); if (ShareVar && !Own(Var)) ShareVar(Var, Value); OnChanged.Broadcast(); }
/** What belongs to one player only. */
bool ULanternStory::Own(FName Var) { static const TSet<FName> X = { TEXT("opening"), TEXT("folded"), TEXT("told.sink"), TEXT("pinned") }; return X.Contains(Var); }
void ULanternStory::Hear(FName Var, int32 Value)
{
	const int32 Old = V(Var); if (Old == Value && S->Vars.Contains(Var)) return; S->Vars.Add(Var, Value); if (!bGuest && ShareVar) ShareVar(Var, Value); const FString N = Var.ToString();
	if (N.StartsWith(TEXT("quest."))) if (const FQuest* Q = Quest(FName(*N.Mid(6)))) if (Value) OnCommand.Broadcast(Value >= 100 ? TEXT("questdone") : Old == 0 || Old >= 100 ? TEXT("queststart") : TEXT("queststep"), { Q->Id.ToString() }); OnChanged.Broadcast();
}
void ULanternStory::HearCommand(const FString& X) { TGuardValue<bool> G(bHushed, bGuest); if (!bGuest && ShareCommand) ShareCommand(X); TGuardValue<bool> G2(bHushed, true); DoText(X); }
bool ULanternStory::Test(const TArray<FCond>& C) const
{
	for (const FCond& X : C) { const int32 A = V(X.Var); bool b; switch (X.Op) { case '>': b = A > X.Value; break; case 'g': b = A >= X.Value; break; case '<': b = A < X.Value; break; case 'l': b = A <= X.Value; break; case '!': b = A != X.Value; break; default: b = A == X.Value; } if (b == X.bNot) return false; } return true;
}
int32 ULanternStory::Do(const TArray<FEffect>& E)
{
	int32 Mood = 0; TMap<FName, int32> Felt;
	for (const FEffect& X : E)
	{
		if (!X.Command.IsEmpty())
		{
			if (ShareCommand && !bHushed && X.Command != TEXT("save") && X.Command != TEXT("tp") && X.Command != TEXT("gesture")) ShareCommand(X.Command + (X.Args.Num() ? TEXT(":") + FString::Join(X.Args, TEXT(":")) : FString()));
			auto A = [&](int32 i) { return X.Args.IsValidIndex(i) ? X.Args[i] : FString(); };
			if (X.Command == TEXT("mem")) { TArray<FString> W; A(1).ParseIntoArray(W, TEXT("+")); TArray<FName> Who; for (const FString& Q : W) Who.Add(FName(*Q)); Remember(FName(*A(0)), Who, A(2) == TEXT("told") ? 1 : 2); }
			else if (X.Command == TEXT("repair")) { for (FMemoryRecord& M : S->Memories) if (M.Id == FName(*A(0))) M.bRepaired = true; }
			else if (X.Command == TEXT("promise")) Promise(FName(*A(0))); else if (X.Command == TEXT("keep")) Keep(FName(*A(0))); else if (X.Command == TEXT("break")) Break(FName(*A(0))); else if (X.Command == TEXT("note")) Note(Fill(A(0))); else if (X.Command == TEXT("generate")) Generate(FName(*A(0)));
			else if (X.Command == TEXT("weather")) S->Weather = FName(*A(0)); else if (X.Command == TEXT("time")) { const float H = FCString::Atof(*A(0)); if (H < S->Hour) NewDay(); S->Hour = H; } else if (X.Command == TEXT("light")) S->Light = FMath::Clamp(S->Light + FCString::Atof(*A(0)), 0.f, 100.f);
			else if (X.Command == TEXT("go")) S->Orders.Add(FName(*A(0)), FName(*A(1))); else if (X.Command == TEXT("free")) S->Orders.Remove(FName(*A(0)));
			OnCommand.Broadcast(X.Command, X.Args); continue;
		}
		const FString N = X.Var.ToString(); FName Var = X.Var; FString Dim, Who; const bool bFeel = N.Split(TEXT("."), &Dim, &Who) && Algo::Find(Dims, FName(*Dim)); const int32 Old = V(Var); int32 New = X.Op == '+' ? Old + X.Value : X.Op == '-' ? Old - X.Value : X.Value;
		if (bFeel) { New = FMath::Clamp(New, -10, 10); if (Dim != TEXT("familiarity")) { const int32 D = (New - Old) * (Dim == TEXT("resentment") ? -1 : 1); Felt.FindOrAdd(FName(*Who)) += D; if (FName(*Who) == Talking) Mood += D; } }
		if (N.StartsWith(TEXT("quest.")) && New != Old) { const FQuest* Q = Quest(FName(*N.Mid(6))); S->Vars.Add(Var, New); if (ShareVar) ShareVar(Var, New); if (Q) { Set(FName(*(TEXT("offer.") + Q->Id.ToString())), 0); OnCommand.Broadcast(New >= 100 ? TEXT("questdone") : Old == 0 ? TEXT("queststart") : TEXT("queststep"), { Q->Id.ToString() }); if (New >= 100) { if (Q->Id == TEXT("errand")) Set(FName(*FString::Printf(TEXT("errand.did.%d"), V(TEXT("errand.which")))), 1); Set(TEXT("lastkind"), GetTypeHash(Q->Kind) & 0xffff); Add(TEXT("quests.done"), 1); Direct(); } } OnChanged.Broadcast(); continue; }
		if (N.StartsWith(TEXT("offer.")) && !New && Old) Set(FName(*(TEXT("refused.") + N.Mid(6))), S->Day);
		Set(Var, New);
	}
	for (const auto& F : Felt) if (F.Value) OnFeeling.Broadcast(F.Key, F.Value); return Mood;
}
void ULanternStory::Remember(FName Id, const TArray<FName>& Who, uint8 How)
{
	FMemoryRecord* M = S->Memories.FindByPredicate([Id](const FMemoryRecord& X) { return X.Id == Id; }); if (!M) { M = &S->Memories[S->Memories.AddDefaulted()]; M->Id = Id; M->Day = S->Day; M->Hour = S->Hour; }
	for (FName W : Who) if (!W.IsNone()) { uint8& K = M->Knows.FindOrAdd(W); K = FMath::Max(K, How); } OnChanged.Broadcast();
}
uint8 ULanternStory::Knows(FName Npc, FName Id) const { const FMemoryRecord* M = S->Memories.FindByPredicate([Id](const FMemoryRecord& X) { return X.Id == Id; }); const uint8* K = M ? M->Knows.Find(Npc) : nullptr; return K ? *K : 0; }
int32 ULanternStory::PromiseState(FName Id) const { const FPromiseRecord* P = S->Promises.FindByPredicate([Id](const FPromiseRecord& X) { return X.Id == Id; }); return P ? P->State : -1; }
void ULanternStory::Promise(FName Id) { const FPromiseDef* D = PromiseDefs.Find(Id); if (!D || PromiseState(Id) >= 0) return; FPromiseRecord P; P.Id = Id; P.DueDay = S->Day + D->Days; S->Promises.Add(P); Note(FString::Printf(TEXT("I promised %s: %s"), *People[D->Npc].Name, *D->Text)); }
void ULanternStory::Keep(FName Id) { for (FPromiseRecord& P : S->Promises) if (P.Id == Id && P.State != 1) { const bool bLate = P.State == 2; P.State = 1; const FString N = PromiseDefs[Id].Npc.ToString(); DoText(bLate ? TEXT("trust.") + N + TEXT("+1") : TEXT("trust.") + N + TEXT("+2,respect.") + N + TEXT("+1")); Note(FString::Printf(TEXT("I kept my word to %s%s"), *People[PromiseDefs[Id].Npc].Name, bLate ? TEXT(", late.") : TEXT("."))); } }
void ULanternStory::Break(FName Id) { for (FPromiseRecord& P : S->Promises) if (P.Id == Id && P.State == 0) { P.State = 2; const FPromiseDef& D = PromiseDefs[Id]; const FString N = D.Npc.ToString(); DoText(FString::Printf(TEXT("trust.%s-2,resentment.%s+2"), *N, *N)); Note(FString::Printf(TEXT("I gave %s my word and did not keep it: %s"), *People[D.Npc].Name, *D.Text)); return; } }
void ULanternStory::Note(const FString& X) { if (X.IsEmpty() || (S->Diary.Num() && S->Diary.Last().EndsWith(X))) return; S->Diary.Add(FString::Printf(TEXT("Day %d|%s"), S->Day, *X)); }
FString ULanternStory::Feeling(FName N) const
{
	const FString I = N.ToString(); auto D = [&](const TCHAR* X) { return V(FName(*(FString(X) + TEXT(".") + I))); }; const int32 Tr = D(TEXT("trust")), Af = D(TEXT("affection")), Re = D(TEXT("respect")), Co = D(TEXT("comfort")), Hu = D(TEXT("resentment")), Fa = D(TEXT("familiarity")); TArray<FString> P;
	if (Hu >= 4) P.Add(TEXT("Something I did still sits between us.")); else if (Hu >= 2) P.Add(TEXT("There is a small hurt they have not mentioned.")); 
	if (Tr >= 5) P.Add(TEXT("They would hand me something precious without counting it first.")); else if (Tr >= 2) P.Add(TEXT("They have begun to take me at my word.")); else if (Tr <= -2) P.Add(TEXT("They check what I say against what others say."));
	if (Co >= 4) P.Add(TEXT("They go quiet around me, and it is the good kind of quiet.")); else if (Co >= 2) P.Add(TEXT("Their shoulders come down a little when I sit with them."));
	if (Af >= 4) P.Add(TEXT("Their face changes when I walk up.")); else if (Af >= 2) P.Add(TEXT("They seem glad when I stop by.")); else if (Af <= -2) P.Add(TEXT("They would rather I visited somebody else."));
	if (Re >= 3) P.Add(TEXT("They ask what I think, and wait for the answer.")); if (P.IsEmpty()) P.Add(Fa >= 3 ? TEXT("We know each other's hello by now.") : TEXT("We have only just met. I should not decide anything yet.")); if (P.Num() > 3) P.SetNum(3); return FString::Join(P, TEXT(" "));
}
const FNode* ULanternStory::Opening(FName Npc) const
{
	const FNode* Best = nullptr; int32 BestSeen = 0; for (const auto& K : Nodes) { const FNode& N = K.Value; if (N.Npc != Npc || N.Prio < 0) continue; const int32 Seen = V(FName(*(TEXT("seen.") + N.Id.ToString()))); if ((N.bOnce && Seen) || !Test(N.If)) continue; if (!Best || N.Prio > Best->Prio || (N.Prio == Best->Prio && Seen < BestSeen)) { Best = &N; BestSeen = Seen; } } return Best;
}

// ------------------------------------------------------------ the quest director
bool ULanternStory::Valid(const FQuest& Q, FString* Why) const
{
	auto No = [&](const FString& X) { if (Why) *Why = X; return false; };
	if (!People.Contains(Q.Who) && Q.Who != TEXT("anyone") && Q.Who != TEXT("world")) return No(TEXT("nobody to ask")); if (Q.Stages.IsEmpty() || Q.Ends.IsEmpty()) return No(TEXT("no way to finish"));
	for (FName N : Q.Needs) if (N.ToString().StartsWith(TEXT("item."))) { const FName There(*(TEXT("world.") + N.ToString().Mid(5))); if (V(N) < 1 && S->Vars.Contains(There) && V(There) < 1) return No(TEXT("nothing left to find: ") + N.ToString()); } else if (!Spots.Contains(N)) return No(TEXT("no such place: ") + N.ToString());
	return true;
}
/** Chooses who has something on their mind today, from who they are, what happened and how things stand with the player. */
void ULanternStory::Direct(bool bTop)
{
	if (bGuest) return;	// the host decides what is asked today
	struct FPick { const FQuest* Q; float Score; }; TArray<FPick> P, No; int32 Open = 0, Asked = 0; FRandomStream R(S->Day * 77 + V(TEXT("quests.done")) * 13 + V(TEXT("run"))); TSet<FName> Busy;
	for (const FQuest& Q : Quests)
	{
		const FString I = Q.Id.ToString(); const FName Var(*(TEXT("quest.") + I)), Of(*(TEXT("offer.") + I)); const int32 St = V(Var); if (St > 0 && St < 100) { ++Open; Busy.Add(Q.Who); continue; } if (Q.Who == TEXT("world")) continue; const float Luck = R.FRandRange(0, 1.5f);
		if (bTop && V(Of)) { ++Asked; Busy.Add(Q.Who); continue; } Set(Of, 0); if ((St >= 100 && !Q.bRepeat) || (St >= 100 && V(FName(*(TEXT("rested.") + I))) == S->Day) || !Test(Q.Offer) || !Valid(Q)) continue;
		const FString W = Q.Who.ToString(); float Sc = Q.Weight + Luck; Sc += FMath::Min(3, V(FName(*(TEXT("trust.") + W)))) * .5f - V(FName(*(TEXT("resentment.") + W))) * .5f; if ((GetTypeHash(Q.Kind) & 0xffff) == V(TEXT("lastkind"))) Sc -= 2; (V(FName(*(TEXT("refused.") + I))) == S->Day ? No : P).Add({ &Q, Sc });
	}
	auto By = [](const FPick& A, const FPick& B) { return A.Score > B.Score; }; P.Sort(By); No.Sort(By); int32 Room = FMath::Max(1, 4 - Open) - Asked;
	auto Offer = [&](const TArray<FPick>& L) { for (const FPick& X : L) { if (Room <= 0) break; if (Busy.Contains(X.Q->Who)) continue; if (X.Q->Id == TEXT("errand") && !Generate(TEXT("errand"))) continue; if (X.Q->Id == TEXT("lost")) Generate(TEXT("lost")); Busy.Add(X.Q->Who); Set(FName(*(TEXT("offer.") + X.Q->Id.ToString())), 1); --Room; ++Asked; } };
	Offer(P); if (!Asked && !Open) { Room = 1; Offer(No); }	// a "not today" is respected, unless it would leave the player with nothing at all
}
/** Fills in a template with things that exist, and only things that exist. */
int32 ULanternStory::Generate(FName Kind)
{
	if (bGuest) return 0;
	FRandomStream R(S->Day * 131 + V(TEXT("quests.done")) * 17 + V(TEXT("run")) + 5);
	if (Kind == TEXT("errand"))
	{
		if (V(TEXT("quest.errand")) > 0 && V(TEXT("quest.errand")) < 100) return 0; TArray<int32> C; for (int32 i = 0; i < Errands.Num(); ++i) { const FErrand& E = Errands[i]; if (!V(FName(*FString::Printf(TEXT("errand.did.%d"), i + 1))) && V(FName(*(TEXT("met.") + E.From.ToString()))) && V(FName(*(TEXT("met.") + E.To.ToString()))) && V(FName(*(TEXT("resentment.") + E.From.ToString()))) < 4) C.Add(i + 1); }
		if (C.IsEmpty()) return 0; const int32 W = C[R.RandHelper(C.Num())]; for (const auto& K : People) { Set(FName(*(TEXT("errand.from.") + K.Key.ToString())), Errands[W - 1].From == K.Key); S->Vars.Add(FName(*(TEXT("errand.to.") + K.Key.ToString())), Errands[W - 1].To == K.Key); } Set(TEXT("errand.which"), W); return W;
	}
	if (Kind == TEXT("lost")) { if (V(TEXT("quest.lost")) > 0 && V(TEXT("quest.lost")) < 100) return 0; int32 n = 0; while (Texts.Contains(FName(*FString::Printf(TEXT("lost.place.%d"), n + 1)))) ++n; int32 W = 1 + R.RandHelper(FMath::Max(1, n)); if (W == V(TEXT("lost.place"))) W = W % n + 1; Set(TEXT("lost.place"), W); return W; } return 0;
}
/** What the village tells each other in the evening. Private things stay private; what was only told is known as hearsay. */
void ULanternStory::Gossip()
{
	for (FMemoryRecord& M : S->Memories) { const FMemoryDef* D = MemoryDefs.Find(M.Id); if (!D || D->bPrivate) continue; TArray<FName> Tell; for (const auto& K : M.Knows) if (const FPersona* P = People.Find(K.Key)) for (const auto& B : P->Bonds) if (B.Value >= 2) Tell.Add(B.Key); for (FName T_ : Tell) if (!M.Knows.Contains(T_)) M.Knows.Add(T_, 1); }
	// Old arguments soften or harden by themselves, a little.
	if (V(TEXT("done.quiet")) == 0 && V(TEXT("met.bastian")) && S->Day % 2 == 0) Add(TEXT("village.strain"), 1);
}
void ULanternStory::NewDay()
{
	if (bGuest) return;
	++S->Day; Gossip();
	TArray<FName> Late; for (const FPromiseRecord& P : S->Promises) if (P.State == 0 && S->Day > P.DueDay) Late.Add(P.Id); for (FName L : Late) Break(L);
	static const TCHAR* W[] = { TEXT("clear"), TEXT("pollen"), TEXT("rain"), TEXT("clear"), TEXT("petals"), TEXT("fog") }; if (S->Weather != TEXT("hollow") || !V(TEXT("fallen"))) S->Weather = W[(S->Day * 5 + V(TEXT("run"))) % 6]; Direct();
}

// ------------------------------------------------------------ saving
bool ULanternStory::HasSave() const { return UGameplayStatics::DoesSaveGameExist(Slot + TEXT("_A"), 0) || UGameplayStatics::DoesSaveGameExist(Slot + TEXT("_B"), 0); }
bool ULanternStory::Save() { if (bGuest) return true;	/* a visit never touches the visitor's own journey */ S->Version = ULanternSave::Latest; const FString N = Slot + ((S->Stamp & 1) ? TEXT("_A") : TEXT("_B")); ++S->Stamp; return UGameplayStatics::SaveGameToSlot(S, N, 0); }
void ULanternStory::Migrate(ULanternSave* X) const { if (X->Version < 2) { if (!X->Vars.Contains(TEXT("run"))) X->Vars.Add(TEXT("run"), 1); X->Version = 2; } }
bool ULanternStory::Load()
{
	ULanternSave* Best = nullptr; for (const TCHAR* E : { TEXT("_A"), TEXT("_B") }) if (UGameplayStatics::DoesSaveGameExist(Slot + E, 0)) if (ULanternSave* X = Cast<ULanternSave>(UGameplayStatics::LoadGameFromSlot(Slot + E, 0))) if (X->Version <= ULanternSave::Latest && (!Best || X->Stamp > Best->Stamp)) Best = X;
	if (!Best) return false; Migrate(Best); S = Best; OnChanged.Broadcast(); return true;
}
void ULanternStory::NewGame() { const FLook L = S->Look; const int64 St = S->Stamp; S = NewObject<ULanternSave>(this); S->Version = ULanternSave::Latest; S->Look = L; S->Stamp = St; S->Vars.Add(TEXT("run"), FMath::RandRange(1, 9999)); OnChanged.Broadcast(); }
void ULanternStory::SaveSettings() { UGameplayStatics::SaveGameToSlot(Settings, TEXT("LanternSettings"), 0); }
