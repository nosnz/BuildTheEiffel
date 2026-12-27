D='D:/BuildTheEiffel/Source/Niete/'
d=open('D:/BuildTheEiffel/Werkzeug/sprache/de_fest.txt',encoding='utf8').read().split('\n'); e=[x.split('|',1)[1] for x in open('D:/BuildTheEiffel/Werkzeug/sprache/en.txt',encoding='utf8').read().rstrip('\n').split('\n')]
assert len(d)==len(e)==677
P=list(zip(d,e))+[
('%s Nieten','%s rivets'),('%s Platten','%s plates'),('%s Träger','%s girders'),('%s Bauteile','%s sections'),('%s Bauteil','%s section'),('%s Eisen','%s iron'),('Sprache','Language'),('Deutsch','Deutsch'),('Tasten','Keys'),('Tasten belegen','Change keys'),('Standard wiederherstellen','Restore defaults'),('Taste drücken ...','Press a key ...'),('Klick auf eine Taste und drück dann die neue. Esc bricht ab.','Click a key, then press the new one. Esc cancels.'),('Belegt','Taken'),
('Vorwärts','Forward'),('Rückwärts','Backward'),('Nach links','Left'),('Nach rechts','Right'),('Rennen, Haken senken','Run, lower the hook'),('Springen, bremsen, Haken heben','Jump, brake, raise the hook'),('Arbeiten, benutzen','Work, use'),('Ausbauen, aussteigen','Upgrade, get out'),('Baumodus','Build mode'),('Bauplan bauen','Build from blueprint'),('Werkstück, Farbe wechseln','Switch workpiece or colour'),('Ansicht wechseln','Change view'),('Abbauen (halten)','Demolish (hold)'),('Tafel öffnen','Open the board'),('Nächster Turm','Next tower'),
('Leertaste','Space'),('Umschalt links','Left Shift'),('Umschalt rechts','Right Shift'),('Strg links','Left Ctrl'),('Strg rechts','Right Ctrl'),('Alt links','Left Alt'),('Eingabe','Enter'),('Rücktaste','Backspace'),('Umschalt','Shift'),('Band','Belt'),('Linksklick  bauen     Mausrad  wählen     {X} halten  abbauen     Rechtsklick  zurück     %s','Left click  build     Mouse wheel  choose     hold {X}  demolish     Right click  back     %s'),('RT  bauen     LB und RB  wählen     X halten  abbauen     B  zurück     %s','RT  build     LB and RB  choose     hold X  demolish     B  back     %s'),('%d m höher','%d m higher'),('%d m tiefer','%d m lower'),('Tab','Tab'),('English','English'),('Ansicht','View'),('dem linken Stick','the left stick'),('Steuerkreuz links','D-pad left'),('Steuerkreuz-unten','D-pad down'),
('Goldrausch! Alle Werke mal %s für 25 Sekunden','Gold rush! All machines times %s for 25 seconds'),('Goldene Hände! Handgriffe mal %s für 15 Sekunden','Golden hands! Hand moves times %s for 15 seconds'),('In der Kiste: %s Francs und 20 Sekunden Goldrausch','In the crate: %s francs and a 20-second gold rush'),('Ein Gönner zahlt %s Francs','A patron pays %s francs'),('Die Gäste zahlen %s Francs','The guests pay %s francs'),('%s von %s Bauteilen','%s of %s sections'),('%s Francs, aufstellen','%s francs, place it'),
('%s Francs für %d','%s francs for %d'),('Geladen: %s Erz','Loaded: %s ore'),('Geladen: %s Kohle','Loaded: %s coal')]
S=[]; N=set()
def q(t): return 'TEXT("'+t+'")'
def dop(t): # \n im Quelltext bleibt \n
    return t
for a,b in P:
    if a in('Film/f%05d.png','Bilder','.png'): continue
    if not('%lld' in a or a in(' cm',' km')) or True:
        if a.endswith('-') and b.endswith(' '): a+='%s'; b+='%s'
        else:
            if a.startswith(' ') and not a.startswith('  '): a='%s'+a; b='%s'+b
            if a.endswith(' ') and not a.endswith('  '): a+='%s'; b+='%s'
            if a.startswith('\\n'): a=a[2:]; b=b[2:]
            if a.startswith('  ·  '): a=a[5:]; b=b[5:]
            a=a.strip(); b=b.strip()
    a=a.replace('%lld','%d').replace('%%','%').replace('Halte ','Halte '); b=b.replace('%lld','%d').replace('%%','%')
    if a in N: continue
    N.add(a); S.append('\t{ '+q(a)+', '+q(b)+' },')
print(len(S))
C='''// Deutsch und Englisch: Alle Texte entstehen auf Deutsch und werden erst beim Anzeigen uebersetzt. Dazu die Tastennamen in den Hinweisen.
#include "KzSprache.h"
#include "Internationalization/Internationalization.h"
#include "Internationalization/Culture.h"
namespace Kz
{
bool bEnglisch = false; int32 SpracheNr = 1; TFunction<FString(const FString&)> TasteName; bool bFehltMelden = false;
static const TCHAR* const Woerter[][2] = {
'''+'\n'.join(S)+'''
};
struct FSatz { TArray<FString> De; FString En; TArray<TCHAR> Art; int32 Fest = 0; };
static TMap<FString, FString> Fest, Merk; static TArray<FSatz> Saetze;
static void Anfang()
{
	if (Fest.Num()) return;
	for (auto& W : Woerter)
	{
		const FString A = W[0], B = W[1]; FSatz S; FString T; for (int32 I = 0; I < A.Len(); ++I) if (A[I] == '%' && I + 1 < A.Len() && (A[I + 1] == 's' || A[I + 1] == 'd')) { S.De.Add(T); T.Empty(); S.Art.Add(A[++I]); } else { T += A[I]; ++S.Fest; }
		S.De.Add(T); S.En = B; if (S.Art.Num()) Saetze.Add(MoveTemp(S)); else Fest.Add(A, B);
	}
	Saetze.StableSort([](const FSatz& A, const FSatz& B) { return A.Fest > B.Fest; });
}
static bool Ziffer(TCHAR C) { return C >= '0' && C <= '9'; }
static FString Zahlen(const FString& T) // 1.234,5 wird 1,234.5
{
	FString R; for (int32 I = 0; I < T.Len();)
	{
		if (!Ziffer(T[I])) { R += T[I++]; continue; } int32 E = I; while (E < T.Len() && (Ziffer(T[E]) || ((T[E] == '.' || T[E] == ',') && E + 1 < T.Len() && Ziffer(T[E + 1])))) ++E; FString Z = T.Mid(I, E - I); I = E;
		int32 K = INDEX_NONE; const bool bK = Z.FindChar(',', K); const FString G = bK ? Z.Left(K) : Z; TArray<FString> Gr; G.ParseIntoArray(Gr, TEXT("."), false); bool bOk = Gr.Num() && Gr[0].Len() <= 3 || Gr.Num() == 1; for (int32 J = 1; J < Gr.Num(); ++J) bOk &= Gr[J].Len() == 3; if (bK && Z.Mid(K + 1).Contains(TEXT(","))) bOk = false;
		if (bOk) for (TCHAR& C : Z.GetCharArray()) C = C == '.' ? ',' : C == ',' ? '.' : C; R += Z;
	}
	return R;
}
static bool Wort(const FString& T) { int32 N = 0; for (TCHAR C : T) { N = FChar::IsAlpha(C) ? N + 1 : 0; if (N > 2) return true; } return false; }
static FString Ueber(const FString& T, int32 Tiefe);
static bool Passt(const FSatz& S, const FString& T, int32 Nr, int32 Ab, TArray<FString>& Teile) // Platzhalter Nr beginnt bei Ab
{
	const FString& Nach = S.De[Nr + 1]; const bool bLetzt = Nr + 1 == S.Art.Num();
	for (int32 E = Ab + 1; E <= T.Len(); ++E)
	{
		if (S.Art[Nr] == 'd' && !(Ziffer(T[E - 1]) || T[E - 1] == '-')) return false;
		if (bLetzt) { if (E + Nach.Len() < T.Len()) continue; if (E + Nach.Len() == T.Len() && (Nach.IsEmpty() || T.EndsWith(Nach, ESearchCase::CaseSensitive))) { Teile[Nr] = T.Mid(Ab, E - Ab); return true; } return false; }
		if (E + Nach.Len() <= T.Len() && (Nach.IsEmpty() || FCString::Strncmp(*T + E, *Nach, Nach.Len()) == 0)) { Teile[Nr] = T.Mid(Ab, E - Ab); if (Passt(S, T, Nr + 1, E + Nach.Len(), Teile)) return true; }
	}
	return false;
}
static bool Satz(const FString& T, int32 Tiefe, FString& R)
{
	if (const FString* F = Fest.Find(T)) { R = *F; return true; }
	for (const FSatz& S : Saetze)
	{
		if (S.Fest > T.Len() || (S.De[0].Len() && !T.StartsWith(S.De[0], ESearchCase::CaseSensitive))) continue; TArray<FString> Teile; Teile.SetNum(S.Art.Num()); if (!Passt(S, T, 0, S.De[0].Len(), Teile)) continue;
		R.Empty(); int32 N = 0; for (int32 I = 0; I < S.En.Len(); ++I) if (S.En[I] == '%' && I + 1 < S.En.Len() && (S.En[I + 1] == 's' || S.En[I + 1] == 'd')) { R += Ueber(Teile[FMath::Min(N++, Teile.Num() - 1)], Tiefe + 1); ++I; } else R += S.En[I]; return true;
	}
	return false;
}
static FString Ueber(const FString& T, int32 Tiefe)
{
	if (T.IsEmpty() || Tiefe > 6) return T; int32 A = 0, E = T.Len(); while (A < E && FChar::IsWhitespace(T[A])) ++A; while (E > A && FChar::IsWhitespace(T[E - 1])) --E; if (A || E < T.Len()) return A == E ? T : T.Left(A) + Ueber(T.Mid(A, E - A), Tiefe) + T.Mid(E);
	FString R; if (Satz(T, Tiefe, R)) return R; if (!Wort(T)) return Zahlen(T);
	for (const TCHAR* Tr : { TEXT("\\n"), TEXT("  \\u00B7  "), TEXT("]  "), TEXT("   "), TEXT("  "), TEXT(": "), TEXT(", "), TEXT(". ") }) { FString L, Re; if (T.Split(Tr, &L, &Re, ESearchCase::CaseSensitive)) return Ueber(L, Tiefe + 1) + Tr + Ueber(Re, Tiefe + 1); }
	if (bFehltMelden) { static TSet<FString> G; if (!G.Contains(T)) { G.Add(T); UE_LOG(LogTemp, Display, TEXT("KZSPRACHE FEHLT %s"), *T); } } return Zahlen(T);
}
FString Sprich(const FString& T)
{
	if (T.IsEmpty() || (!bEnglisch && !T.Contains(TEXT("{"), ESearchCase::CaseSensitive))) return T; if (const FString* F = Merk.Find(T)) return *F;
	Anfang(); FString R = bEnglisch ? Ueber(T, 0) : T; if (TasteName && R.Contains(TEXT("{"))) for (const TCHAR* K : { TEXT("WASD"), TEXT("LEER"), TEXT("ENTER"), TEXT("TAB"), TEXT("UM"), TEXT("W"), TEXT("A"), TEXT("S"), TEXT("D"), TEXT("E"), TEXT("F"), TEXT("B"), TEXT("P"), TEXT("R"), TEXT("V"), TEXT("X") }) { const FString M = FString::Printf(TEXT("{%s}"), K); if (R.Contains(M, ESearchCase::CaseSensitive)) R.ReplaceInline(*M, *TasteName(K), ESearchCase::CaseSensitive); }
	if (Merk.Num() > 6000) Merk.Reset(); Merk.Add(T, R); return R;
}
void SpracheNeu() { Merk.Reset(); ++SpracheNr; }
bool SystemEnglisch() { return !FInternationalization::Get().GetDefaultCulture()->GetTwoLetterISOLanguageName().Equals(TEXT("de"), ESearchCase::IgnoreCase); }
}
'''
open(D+'KzSprache.cpp','w',encoding='utf-8-sig',newline='\n').write(C)
open(D+'KzSprache.h','w',encoding='utf-8-sig',newline='\n').write('''// Anzeigesprache und Tastennamen
#pragma once
#include "CoreMinimal.h"
namespace Kz { extern bool bEnglisch, bFehltMelden; extern int32 SpracheNr; extern TFunction<FString(const FString&)> TasteName; FString Sprich(const FString& T); void SpracheNeu(); bool SystemEnglisch(); }
''')
