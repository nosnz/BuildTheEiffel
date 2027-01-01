// Continuous skill training at the actual exercise stations. Rewards are incremental XP.
#pragma once
#include "CoreMinimal.h"
class SWidget;

class FKzTraining
{
public:
	static constexpr int32 MaxLevel = 25;
	bool Start(bool bLaufband, int32 Level);
	void Tick(float Dt, bool W, bool S, bool Lift, bool Escape, bool bAllowed = true);
	void SetProgress(int32 Level, int32 XP, int32 Goal);
	void Cancel();
	int32 TakeXP() { const int32 Result = Pending; Pending = 0; return Result; }
	bool Aktiv() const { return bAktiv; }
	bool Running() const { return bAktiv && !bErgebnis; }
	bool Laufband() const { return bLauf; } bool Controller() const { return bController; } void SetController(bool bPad) { bController=bPad; }
	bool Ergebnis() const { return bErgebnis; }
	bool Erfolg() const { return Rang >= MaxLevel; }
	int32 Stufe() const { return Rang; }
	int32 Treffer() const { return Punkt; }
	int32 Fehler() const { return Fehl; }
	int32 Serie() const { return Kette; }
	int32 Feedback() const { return FeedbackT > 0 ? Letzt : 0; }
	int32 TrefferTon(int32 Vorher) const { return !bLauf && Punkt>Vorher && Feedback()>0 ? Feedback() : 0; }
	int32 SessionXP() const { return GesamtXP; }
	int32 LevelXP() const { return RangXP; }
	int32 GoalXP() const { return ZielXP; }
	float Anteil() const { return FMath::Clamp(float(RangXP) / FMath::Max(1, ZielXP), 0.f, 1.f); }
	float Marke() const;
	float ZielMitte() const { return Mittelpunkt; }
	float Fenster() const { return FMath::Max(.055f, .155f - .0025f * Rang - .0040f * FMath::Min(Kette,40)); } // only the current uninterrupted streak raises difficulty
	FString ComboText() const;
	float Takt() const { return 2.2f; } // marker always moves at the same speed
	float LiftPose() const;
	float BeltSpeed() const { return QASpeed>=0?QASpeed:BSpeed; }
	float BeltPosition() const { return QAPosition>=0?QAPosition:Position; }
	float Distance() const { return Distanz; }
	float Countdown() const { return Anlauf; }
	TSharedRef<SWidget> Overlay();
	// Only the opt-in -KzBilder scene runner uses these deterministic presentation poses.
	void QASetPose(float Lift,float BeltPos=-1,float Speed=-1){QALift=Lift;QAPosition=BeltPos;QASpeed=Speed;}
private:
	void EndResult();
	void Award(int32 XP);
	void Miss();
	void ZielWechseln();
	bool bAktiv = false, bLauf = false, bErgebnis = false, bScharf = false;
	bool bAltW = false, bAltLift = false, bNeueMitte = false, bController = false;
	int32 Rang = 0, RangXP = 0, ZielXP = 100, Punkt = 0, Fehl = 0, Kette = 0, Letzt = 0, LetzterSchwung = -1, Pending = 0, GesamtXP = 0;
	float Zeit = 0, RestAnzeige = 0, FeedbackT = 0, LetzterSchritt = -10, LiftTime = -10;
	float Anlauf = 2.8f, BSpeed = 1.4f, Position = .82f, Distanz = 0, XPFrac = 0, MarkerPhase = 0, Mittelpunkt = .5f;
	float QALift=-1,QAPosition=-1,QASpeed=-1;
};