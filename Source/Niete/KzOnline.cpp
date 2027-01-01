#include "KzOnline.h"
#include "Containers/Ticker.h"
#include "EOSShared.h"
#include "IEOSSDKManager.h"
#include "Misc/CommandLine.h"
#include "Misc/CoreDelegates.h"
#include "Misc/FileHelper.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "SocketSubsystemEOS.h"
#include "SocketSubsystemEOSUtils.h"
#include "eos_sdk.h"
#include "eos_connect.h"
#include "eos_lobby.h"
#include "eos_p2p.h"

static const TCHAR* KzZeichen = TEXT("ABCDEFGHJKMNPQRSTUVWXYZ23456789"); // ohne 0, O, 1, I, L
static const char* KzVorsatz = "BTE190-";

struct FKzOnlineHilfe : public ISocketSubsystemEOSUtils
{
	EOS_ProductUserId Ich = nullptr;
	virtual EOS_ProductUserId GetLocalUserId() override { return Ich; }
	virtual FString GetSessionId() override { return FString(); }
	virtual FName GetSubsystemInstanceName() override { return NAME_None; }
	virtual bool IsLoggedIn() override { return Ich != nullptr; }
};
struct FKzOnline::FInnen
{
	IEOSPlatformHandlePtr P; TSharedPtr<FKzOnlineHilfe, ESPMode::ThreadSafe> Hilfe; TSharedPtr<FSocketSubsystemEOS, ESPMode::ThreadSafe> Netz; EOS_NotificationId Ablauf = EOS_INVALID_NOTIFICATIONID;
	EOS_HConnect Connect() const { return EOS_Platform_GetConnectInterface(*P); }
	EOS_HLobby Lobby() const { return EOS_Platform_GetLobbyInterface(*P); }
};
struct FKzLobbyRuf
{
	TFunction<void(const FString&)> Danach;
	bool bFertig = false;
	void Fertig(const FString& Ergebnis)
	{
		if (bFertig) return;
		bFertig = true;
		auto Ruf = MoveTemp(Danach);
		if (Ruf) Ruf(Ergebnis);
	}
};
struct FKzCodeRuf : FKzLobbyRuf { FString Code; int32 Versuch = 0; };
struct FKzSuchRuf : FKzLobbyRuf { EOS_HLobbySearch Suche = nullptr; };
static void* KzToken(int32 R) { return reinterpret_cast<void*>(static_cast<UPTRINT>(R)); }
static int32 KzRunde(void* D) { return static_cast<int32>(reinterpret_cast<UPTRINT>(D)); }
static FString KzLobbyId(const FString& Code) { return FString(UTF8_TO_TCHAR(KzVorsatz)) + Code; }
static void KzLobbyZu(const FString& Id)
{
	FKzOnline& X = FKzOnline::Get();
	if (!X.I || !X.I->Hilfe || Id.IsEmpty()) return;
	const FTCHARToUTF8 U(*Id);
	EOS_Lobby_DestroyLobbyOptions O = {};
	O.ApiVersion = EOS_LOBBY_DESTROYLOBBY_API_LATEST;
	O.LocalUserId = X.I->Hilfe->Ich;
	O.LobbyId = U.Get();
	EOS_Lobby_DestroyLobby(X.I->Lobby(), &O, nullptr, [](const EOS_Lobby_DestroyLobbyCallbackInfo*) {});
}
template<class T> static void KzLobbyFrist(const TSharedPtr<T>& Ruf)
{
	TWeakPtr<T> Schwach(Ruf);
	FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda([Schwach](float)
	{
		if (auto R = Schwach.Pin(); R && !R->bFertig)
		{
			UE_LOG(LogTemp, Warning, TEXT("KZONLINE Lobby-Anfrage: Zeit abgelaufen"));
			R->Fertig(FString());
		}
		return false;
	}), 20.0f);
}

static FString KzText(EOS_ProductUserId U) { char B[EOS_PRODUCTUSERID_MAX_LENGTH + 1] = {}; int32_t L = sizeof(B); return U && EOS_ProductUserId_ToString(U, B, &L) == EOS_EResult::EOS_Success ? FString(UTF8_TO_TCHAR(B)) : FString(); }

FKzOnline& FKzOnline::Get() { static FKzOnline X; return X; }
bool FKzOnline::Kann()
{
	if (bGelesen) return bDaten;
	bGelesen = true;
	const TCHAR* K = FCommandLine::Get();
	if ((FParse::Param(K, TEXT("KzHost")) || FParse::Param(K, TEXT("KzGast"))) && !FParse::Param(K, TEXT("KzOnline"))) return false;
	// Local overrides are not staged or committed. Packaged credentials remain supported.
	FString T;
	if (!FFileHelper::LoadFileToString(T, *(FPaths::ProjectSavedDir() / TEXT("Online/online.txt"))) &&
		!FFileHelper::LoadFileToString(T, *(FPaths::ProjectDir() / TEXT("Online.txt"))) &&
		!FFileHelper::LoadFileToString(T, *(FPaths::ProjectContentDir() / TEXT("Online/online.txt"))))
	{
		UE_LOG(LogTemp, Display, TEXT("KZONLINE keine Konfiguration vorhanden; IP-Netzwerk bleibt verfuegbar"));
		return false;
	}
	TArray<FString> Z;
	T.ParseIntoArrayLines(Z);
	for (const FString& Q : Z)
	{
		FString Zeile = Q.TrimStartAndEnd();
		if (Zeile.IsEmpty() || Zeile.StartsWith(TEXT("#")) || Zeile.StartsWith(TEXT(";"))) continue;
		int32 At = INDEX_NONE;
		if (!Zeile.FindChar(TEXT('='), At) && !Zeile.FindChar(TEXT(':'), At)) continue;
		const FString N = Zeile.Left(At).ToLower().Replace(TEXT(" "), TEXT("")).Replace(TEXT("_"), TEXT("")).Replace(TEXT("-"), TEXT(""));
		const FString W = Zeile.Mid(At + 1).TrimStartAndEnd().TrimQuotes();
		const int32 Nr = N == TEXT("productid") || N == TEXT("product") ? 0 :
			N == TEXT("sandboxid") || N == TEXT("sandbox") ? 1 :
			N == TEXT("deploymentid") || N == TEXT("deployment") ? 2 :
			N == TEXT("clientid") || N == TEXT("client") ? 3 :
			N == TEXT("clientsecret") || N == TEXT("secret") ? 4 : -1;
		if (Nr >= 0) Daten[Nr] = W;
	}
	bDaten = true;
	for (const FString& Q : Daten) bDaten &= !Q.IsEmpty();
	UE_LOG(LogTemp, Display, TEXT("KZONLINE Daten %d"), bDaten); // Never log credentials.
	return bDaten;
}
FString FKzOnline::Lies(const FString& T)
{
	FString R; for (TCHAR X : T.ToUpper()) { if (FChar::IsWhitespace(X) || X == TEXT('-')) continue; int32 At; if (!FString(KzZeichen).FindChar(X, At)) return FString(); R.AppendChar(X); } return R.Len() == 6 ? R : FString();
}
void FKzOnline::Fertig(bool b)
{
	Zustand = b ? ELage::Bereit : ELage::Fehler; ++Runde; UE_LOG(LogTemp, Display, TEXT("KZONLINE angemeldet %d"), b); TArray<TFunction<void(bool)>> L = MoveTemp(Wartet); Wartet.Reset(); for (auto& F : L) F(b);
}
void FKzOnline::Anmelden(TFunction<void(bool)> Danach)
{
	if (Zustand == ELage::Bereit) { Danach(true); return; } if (bBeendet || !Kann()) { Danach(false); return; } Wartet.Add(MoveTemp(Danach)); if (Zustand == ELage::Meldet) return; Zustand = ELage::Meldet;
	const int32 R = ++Runde; FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda([R](float) { FKzOnline& X = Get(); if (X.Zustand == ELage::Meldet && X.Runde == R) X.Fertig(false); return false; }), 20);
	if (!I)
	{
		IEOSSDKManager* M = IEOSSDKManager::Get(); if (!M || !M->IsInitialized()) { Fertig(false); return; }
		FEOSSDKPlatformConfig C; C.Name = TEXT("Eiffel"); C.ProductId = Daten[0]; C.SandboxId = Daten[1]; C.DeploymentId = Daten[2]; C.ClientId = Daten[3]; C.ClientSecret = Daten[4]; C.bDisableOverlay = C.bDisableSocialOverlay = true; C.bEnableRTC = false; M->AddPlatformConfig(C, true);
		IEOSPlatformHandlePtr P = M->CreatePlatform(C.Name); if (!P || !EOS_Platform_GetConnectInterface(*P) || !EOS_Platform_GetLobbyInterface(*P) || !EOS_Platform_GetP2PInterface(*P)) { Fertig(false); return; } I = new FInnen; I->P = P; FCoreDelegates::OnEnginePreExit.AddLambda([] { Get().Ende(); });
	}
	// CreateDeviceId is idempotent. Never delete the installed user's persistent identity
	// to fabricate a second test player on the same PC.
	EOS_Connect_CreateDeviceIdOptions D = {}; D.ApiVersion = EOS_CONNECT_CREATEDEVICEID_API_LATEST; D.DeviceModel = "Windows PC";
	EOS_Connect_CreateDeviceId(I->Connect(), &D, KzToken(R), [](const EOS_Connect_CreateDeviceIdCallbackInfo* E)
	{
		if (!EOS_EResult_IsOperationComplete(E->ResultCode)) return;
		FKzOnline& X = Get(); const int32 T = KzRunde(E->ClientData);
		if (!X.I || X.Runde != T || X.Zustand != ELage::Meldet) return;
		if (E->ResultCode == EOS_EResult::EOS_Success || E->ResultCode == EOS_EResult::EOS_DuplicateNotAllowed) X.Login(T);
		else { UE_LOG(LogTemp, Warning, TEXT("KZONLINE Geraet %s"), UTF8_TO_TCHAR(EOS_EResult_ToString(E->ResultCode))); X.Fertig(false); }
	});
}

static void KzAngemeldet(EOS_ProductUserId U)
{
	FKzOnline& X = FKzOnline::Get(); FKzOnline::FInnen* I = X.I; if (!I) return; if (!I->Hilfe) I->Hilfe = MakeShared<FKzOnlineHilfe, ESPMode::ThreadSafe>(); I->Hilfe->Ich = U;
	if (!I->Netz) { I->Netz = MakeShared<FSocketSubsystemEOS, ESPMode::ThreadSafe>(I->P, I->Hilfe); FString F; if (!I->Netz->Init(F)) { X.Fertig(false); return; } }
	if (I->Ablauf == EOS_INVALID_NOTIFICATIONID) { EOS_Connect_AddNotifyAuthExpirationOptions A = {}; A.ApiVersion = 1; I->Ablauf = EOS_Connect_AddNotifyAuthExpiration(I->Connect(), &A, nullptr, [](const EOS_Connect_AuthExpirationCallbackInfo*) { FKzOnline::Get().Login(); }); }
	if (X.Lage() != FKzOnline::ELage::Bereit) X.Fertig(true);
}
void FKzOnline::Login()
{
	if (Zustand == ELage::Bereit) Login(Runde);
}
void FKzOnline::Login(int32 R)
{
	if (!I || Runde != R || bBeendet) return;
	EOS_Connect_Credentials C = {}; C.ApiVersion = EOS_CONNECT_CREDENTIALS_API_LATEST; C.Type = EOS_EExternalCredentialType::EOS_ECT_DEVICEID_ACCESS_TOKEN;
	EOS_Connect_UserLoginInfo U = {}; U.ApiVersion = EOS_CONNECT_USERLOGININFO_API_LATEST; U.DisplayName = "Arbeiter";
	EOS_Connect_LoginOptions L = {}; L.ApiVersion = EOS_CONNECT_LOGIN_API_LATEST; L.Credentials = &C; L.UserLoginInfo = &U;
	EOS_Connect_Login(I->Connect(), &L, KzToken(R), [](const EOS_Connect_LoginCallbackInfo* E)
	{
		if (!EOS_EResult_IsOperationComplete(E->ResultCode)) return;
		FKzOnline& X = Get(); const int32 T = KzRunde(E->ClientData);
		if (!X.I || X.Runde != T || X.bBeendet) return;
		if (E->ResultCode == EOS_EResult::EOS_Success && EOS_ProductUserId_IsValid(E->LocalUserId) == EOS_TRUE) { KzAngemeldet(E->LocalUserId); return; }
		if (E->ResultCode == EOS_EResult::EOS_InvalidUser && E->ContinuanceToken && X.Zustand == ELage::Meldet)
		{
			EOS_Connect_CreateUserOptions N = {}; N.ApiVersion = EOS_CONNECT_CREATEUSER_API_LATEST; N.ContinuanceToken = E->ContinuanceToken;
			EOS_Connect_CreateUser(X.I->Connect(), &N, KzToken(T), [](const EOS_Connect_CreateUserCallbackInfo* F)
			{
				if (!EOS_EResult_IsOperationComplete(F->ResultCode)) return;
				FKzOnline& A = Get();
				if (!A.I || A.Runde != KzRunde(F->ClientData) || A.Zustand != ELage::Meldet) return;
				if (F->ResultCode == EOS_EResult::EOS_Success && EOS_ProductUserId_IsValid(F->LocalUserId) == EOS_TRUE) KzAngemeldet(F->LocalUserId);
				else { UE_LOG(LogTemp, Warning, TEXT("KZONLINE Spieler %s"), UTF8_TO_TCHAR(EOS_EResult_ToString(F->ResultCode))); A.Fertig(false); }
			});
			return;
		}
		UE_LOG(LogTemp, Warning, TEXT("KZONLINE Anmeldung %s"), UTF8_TO_TCHAR(EOS_EResult_ToString(E->ResultCode)));
		if (X.Zustand != ELage::Bereit) X.Fertig(false);
	});
}
FString FKzOnline::Adresse() const { const FString Id = Zustand == ELage::Bereit && I && I->Hilfe ? KzText(I->Hilfe->Ich) : FString(); return Id.IsEmpty() ? FString() : TEXT("EOS:") + Id; }
static void KzNeuerCode(const TSharedPtr<FKzCodeRuf>& R)
{
	FKzOnline& X = FKzOnline::Get();
	if (R->bFertig || !X.I || !X.I->Hilfe) { R->Fertig(FString()); return; }
	const FString Z = KzZeichen;
	R->Code.Reset(); for (int32 K = 0; K < 6; ++K) R->Code.AppendChar(Z[FMath::RandRange(0, Z.Len() - 1)]);
	const FTCHARToUTF8 Id(*KzLobbyId(R->Code));
	EOS_Lobby_CreateLobbyOptions O = {};
	O.ApiVersion = EOS_LOBBY_CREATELOBBY_API_LATEST;
	O.LocalUserId = X.I->Hilfe->Ich; O.MaxLobbyMembers = 8; O.PermissionLevel = EOS_ELobbyPermissionLevel::EOS_LPL_PUBLICADVERTISED; O.BucketId = "Eiffel-1.19"; O.bDisableHostMigration = EOS_TRUE; O.LobbyId = Id.Get();
	EOS_Lobby_CreateLobby(X.I->Lobby(), &O, new TSharedPtr<FKzCodeRuf>(R), [](const EOS_Lobby_CreateLobbyCallbackInfo* E)
	{
		if (!EOS_EResult_IsOperationComplete(E->ResultCode)) return;
		TUniquePtr<TSharedPtr<FKzCodeRuf>> Besitz(static_cast<TSharedPtr<FKzCodeRuf>*>(E->ClientData));
		const TSharedPtr<FKzCodeRuf> Q = *Besitz;
		const bool b = E->ResultCode == EOS_EResult::EOS_Success;
		UE_LOG(LogTemp, Display, TEXT("KZONLINE Code %s"), UTF8_TO_TCHAR(EOS_EResult_ToString(E->ResultCode)));
		if (Q->bFertig) { if (b) KzLobbyZu(E->LobbyId ? FString(UTF8_TO_TCHAR(E->LobbyId)) : KzLobbyId(Q->Code)); return; }
		if (E->ResultCode == EOS_EResult::EOS_Lobby_LobbyAlreadyExists && ++Q->Versuch < 4) { KzNeuerCode(Q); return; }
		Q->Fertig(b ? Q->Code : FString());
	});
}
void FKzOnline::Code(TFunction<void(const FString&)> Danach)
{
	Schliesse();
	const int32 R = LobbyRunde;
	Anmelden([R, Danach = MoveTemp(Danach)](bool b) mutable
	{
		FKzOnline& X = Get();
		if (!b || X.LobbyRunde != R) { Danach(FString()); return; }
		TSharedPtr<FKzCodeRuf> Q = MakeShared<FKzCodeRuf>();
		Q->Danach = [R, Danach = MoveTemp(Danach)](const FString& C)
		{
			FKzOnline& A = Get();
			if (A.LobbyRunde != R)
			{
				if (!C.IsEmpty()) KzLobbyZu(KzLobbyId(C));
				Danach(FString());
				return;
			}
			A.Offen = C;
			Danach(C);
		};
		KzLobbyFrist(Q);
		KzNeuerCode(Q);
	});
}
void FKzOnline::Suche(const FString& Code, TFunction<void(const FString&)> Danach)
{
	const FString C = Lies(Code);
	if (C.IsEmpty()) { Danach(FString()); return; }
	Anmelden([C, Danach = MoveTemp(Danach)](bool b) mutable
	{
		FKzOnline& X = Get();
		if (!b || !X.I || !X.I->Hilfe || C == X.Offen) { Danach(FString()); return; }
		TSharedPtr<FKzSuchRuf> R = MakeShared<FKzSuchRuf>();
		R->Danach = MoveTemp(Danach);
		EOS_Lobby_CreateLobbySearchOptions O = {}; O.ApiVersion = EOS_LOBBY_CREATELOBBYSEARCH_API_LATEST; O.MaxResults = 1;
		if (EOS_Lobby_CreateLobbySearch(X.I->Lobby(), &O, &R->Suche) != EOS_EResult::EOS_Success)
		{
			R->Fertig(FString()); return;
		}
		const FTCHARToUTF8 Id(*KzLobbyId(C)); EOS_LobbySearch_SetLobbyIdOptions L = {}; L.ApiVersion = EOS_LOBBYSEARCH_SETLOBBYID_API_LATEST; L.LobbyId = Id.Get();
		if (EOS_LobbySearch_SetLobbyId(R->Suche, &L) != EOS_EResult::EOS_Success)
		{
			EOS_LobbySearch_Release(R->Suche); R->Suche = nullptr; R->Fertig(FString()); return;
		}
		EOS_LobbySearch_FindOptions F = {}; F.ApiVersion = EOS_LOBBYSEARCH_FIND_API_LATEST; F.LocalUserId = X.I->Hilfe->Ich;
		KzLobbyFrist(R);
		EOS_LobbySearch_Find(R->Suche, &F, new TSharedPtr<FKzSuchRuf>(R), [](const EOS_LobbySearch_FindCallbackInfo* E)
		{
			if (!EOS_EResult_IsOperationComplete(E->ResultCode)) return;
			TUniquePtr<TSharedPtr<FKzSuchRuf>> Besitz(static_cast<TSharedPtr<FKzSuchRuf>*>(E->ClientData));
			const TSharedPtr<FKzSuchRuf> Q = *Besitz;
			FString A;
			if (!Q->bFertig && E->ResultCode == EOS_EResult::EOS_Success)
			{
				EOS_LobbySearch_CopySearchResultByIndexOptions K = {}; K.ApiVersion = EOS_LOBBYSEARCH_COPYSEARCHRESULTBYINDEX_API_LATEST;
				EOS_HLobbyDetails D = nullptr;
				if (EOS_LobbySearch_CopySearchResultByIndex(Q->Suche, &K, &D) == EOS_EResult::EOS_Success && D)
				{
					EOS_LobbyDetails_GetLobbyOwnerOptions G = {}; G.ApiVersion = EOS_LOBBYDETAILS_GETLOBBYOWNER_API_LATEST;
					const FString W = KzText(EOS_LobbyDetails_GetLobbyOwner(D, &G));
					if (!W.IsEmpty() && TEXT("EOS:") + W != Get().Adresse()) A = TEXT("EOS:") + W;
					EOS_LobbyDetails_Release(D);
				}
			}
			UE_LOG(LogTemp, Display, TEXT("KZONLINE Suche %s, gefunden %d"), UTF8_TO_TCHAR(EOS_EResult_ToString(E->ResultCode)), !A.IsEmpty());
			EOS_LobbySearch_Release(Q->Suche); Q->Suche = nullptr; Q->Fertig(A);
		});
	});
}
void FKzOnline::Schliesse()
{
	++LobbyRunde;
	const FString C = MoveTemp(Offen);
	Offen.Empty();
	if (!C.IsEmpty()) KzLobbyZu(KzLobbyId(C));
}
void FKzOnline::Ende()
{
	bBeendet = true;
	++Runde;
	Wartet.Reset();
	Schliesse();
	if (!I) return;
	if (I->Ablauf != EOS_INVALID_NOTIFICATIONID) EOS_Connect_RemoveNotifyAuthExpiration(I->Connect(), I->Ablauf);
	if (I->Netz) { I->Netz->Shutdown(); I->Netz.Reset(); }
	delete I; I = nullptr; Zustand = ELage::Aus;
}
