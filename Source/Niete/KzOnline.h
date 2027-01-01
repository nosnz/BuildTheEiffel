// Online-Mehrspieler ueber die Epic Online Services: Anmeldung ohne Konto, kurzer Code, Verbindung auch durch fremde Router
#pragma once
#include "CoreMinimal.h"
class FKzOnline
{
public:
	enum class ELage : uint8 { Aus, Meldet, Bereit, Fehler };
	static FKzOnline& Get();
	/** Zugangsdaten vorhanden? Ohne sie bleibt nur das eigene Netzwerk */
	bool Kann(); ELage Lage() const { return Zustand; }
	/** Meldet dieses Geraet an und ruft danach zurueck, spaetestens nach 20 Sekunden */
	void Anmelden(TFunction<void(bool)> Danach);
	/** Legt einen neuen Code an. Leer bedeutet: hat nicht geklappt */
	void Code(TFunction<void(const FString&)> Danach);
	/** Sucht die Baustelle zu einem Code und liefert ihre Adresse, sonst leer */
	void Suche(const FString& Code, TFunction<void(const FString&)> Danach);
	void Schliesse(); void Ende(); FString Adresse() const; const FString& MeinCode() const { return Offen; }
	/** Macht aus "ab3 k7p" den Code "AB3K7P", sonst leer */
	static FString Lies(const FString& T); static FString Schoen(const FString& C) { return C.Left(3) + TEXT(" ") + C.Mid(3); }
	void Login(); void Fertig(bool b);
	struct FInnen; FInnen* I = nullptr;
private:
	ELage Zustand = ELage::Aus; TArray<TFunction<void(bool)>> Wartet; FString Offen; int32 Runde = 0, LobbyRunde = 0; bool bBeendet = false, bGelesen = false, bDaten = false; FString Daten[5];
	void Login(int32 R);
	friend struct FInnen;
};
