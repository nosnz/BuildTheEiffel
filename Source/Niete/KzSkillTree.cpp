#include "KzSkillTree.h"
#include "KzLogik.h"
using namespace Kz;
const TArray<FSkillNode> Kz::Skills = {
 {TEXT("Niethammer"),TEXT("Dein erstes Werkzeug. Kann alle grundlegenden Arbeiten ausführen."),0,0,{},SkillTool,0,1,0,1},
 {TEXT("Vorschlaghammer"),TEXT("Doppelt so viel Erz, Kohle, Eisen und Platten."),0,1,{SKTool0},SkillTool,1,1,0,1},
 {TEXT("Nietzange"),TEXT("Zweieinhalbmal so viele Nieten."),0,2,{SKTool1},SkillTool,2,1,0,1},
 {TEXT("Schraubenschlüssel"),TEXT("Doppelte Träger- und Montageleistung."),0,3,{SKTool2},SkillTool,3,1,0,1},
 {TEXT("Drucklufthammer"),TEXT("50 % mehr Leistung und kürzerer Arbeitstakt."),0,4,{SKTool3},SkillTool,4,1,0,1},
 {TEXT("Schneidbrenner"),TEXT("Dreifache Leistung bei Materialarbeiten."),0,5,{SKTool4},SkillTool,5,1,0,1},
 {TEXT("Goldener Niethammer"),TEXT("Dreifache Leistung bei schnellerem Arbeitstakt."),0,6,{SKTool5},SkillTool,6,1,0,1},
 {TEXT("Schaufeltechnik"),TEXT("Tiefer und schneller graben: vier Werkzeugstufen."),1,0,{},SkillGear,GSchaufel,4,0,1},
 {TEXT("Gesteinsabbau"),TEXT("Spitzhacke, Presslufthammer und Gesteinsbohrer."),1,1,{SKShovel},SkillGear,GHacke,4,0,1},
 {TEXT("Stirnlampe"),TEXT("Befestigte Stirnlampe, mit L ein- und ausschalten."),1,2,{SKShovel},SkillGear,GHelm,1,0,1},
 {TEXT("Arbeitslampen"),TEXT("Portable Lampen kaufen und mit J aufstellen."),1,3,{SKHeadlamp},SkillGear,GLampe,16,0,1},
 {TEXT("Erzaufzug"),TEXT("Erz und Kohle aus dem Schacht per Frachtkorb nach oben schicken (H)."),1,4,{SKPick,SKLamp},SkillGear,GFrachtLift,1,0,1},
 {TEXT("Erzexperte"),TEXT("Pro Stufe 8 % mehr Erz und Kohle pro Treffer."),1,5,{SKPick},SkillPassive,0,5,700,2.1},
 {TEXT("Tiefenbergbau"),TEXT("Pro Stufe weitere 6 % mehr Ausbeute."),1,6,{SKLift,SKOre},SkillPassive,0,5,1800,2.4},
 {TEXT("Rucksack"),TEXT("Jede Stufe erhöht die Traglast um 35 %."),2,0,{},SkillGear,GRucksack,6,0,1},
 {TEXT("Stärkere Ente"),TEXT("40 % mehr Nutzlast je Stufe."),2,1,{SKBag},SkillGear,GAuto,12,0,1},
 {TEXT("Motorumbau"),TEXT("Schneller fahren und besser anziehen."),2,2,{SKVan},SkillGear,GMotor,6,0,1},
 {TEXT("Anhänger"),TEXT("60 % mehr Zuladung je Stufe."),2,3,{SKVan},SkillGear,GHaenger,6,0,1},
 {TEXT("Elektrokarren"),TEXT("Lagerkapazität erhöhen und Material verteilen."),2,4,{SKTrailer},SkillGear,GKarren,12,0,1},
 {TEXT("Lagerlogistik"),TEXT("10 % mehr Lagerkapazität je Stufe."),2,5,{SKCart},SkillPassive,0,5,400,2.0},
 {TEXT("Lastenträger"),TEXT("8 % mehr Rucksackkapazität je Stufe."),2,6,{SKBag,SKStorage},SkillPassive,0,5,900,2.2},
 {TEXT("Krafttraining"),TEXT("An der Langhantel den Zielbereich treffen. Mehr Nutz- und Abbaugeschwindigkeit."),3,0,{},SkillTrain,0,25,0,1},
 {TEXT("Lauftraining"),TEXT("W auf dem Laufband wiederholt antippen. Erhöht das Gehtempo."),3,1,{},SkillTrain,1,25,0,1},
 {TEXT("Kraftstufe 5"),TEXT("Erreiche Kraftstufe 5 für zusätzliche 5 % Handtempo."),3,2,{SKStrength},SkillMilestone,0,5,0,1},
 {TEXT("Ausdauerstufe 5"),TEXT("Erreiche Laufstufe 5 für zusätzliche 5 % Gehtempo."),3,3,{SKSpeed},SkillMilestone,1,5,0,1},
 {TEXT("Kraftstufe 15"),TEXT("Erreiche Kraftstufe 15 für weitere 5 % Handtempo."),3,4,{SKStrength5},SkillMilestone,0,15,0,1},
 {TEXT("Ausdauerstufe 15"),TEXT("Erreiche Laufstufe 15 für weitere 5 % Gehtempo."),3,5,{SKSpeed5},SkillMilestone,1,15,0,1},
 {TEXT("Trainingsmeister"),TEXT("Beide Trainingsarten auf Stufe 25: zusätzliche 10 % Hand- und Gehtempo."),3,6,{SKStrength15,SKSpeed15},SkillMilestone,2,25,0,1},
 {TEXT("Fördertechnik"),TEXT("Förderbänder achtmal schneller je Stufe."),4,0,{},SkillGear,GBand,25,0,1},
 {TEXT("Sortierweichen"),TEXT("Material sortieren und Fertigung beschleunigen."),4,1,{SKBelt},SkillGear,GWeiche,25,0,1},
 {TEXT("Druckluft"),TEXT("Bauteile schneller zur Montage befördern."),4,2,{SKSort},SkillGear,GSchleuder,25,0,1},
 {TEXT("Kranführer"),TEXT("Kran automatisch bedienen und Montage beschleunigen."),4,3,{SKSling},SkillGear,GKran,25,0,1},
 {TEXT("Drohnen"),TEXT("Drohnen versorgen die Montage automatisch."),4,4,{SKCrane},SkillGear,GNest,25,0,1},
 {TEXT("Stromversorgung"),TEXT("15 % schnellere Werke je Aggregatstufe."),4,5,{SKDrone},SkillGear,GStrom,25,0,1},
 {TEXT("Industriespezialist"),TEXT("6 % mehr Fabrikleistung pro Stufe."),4,6,{SKPower},SkillPassive,0,5,2000,2.5},
 {TEXT("Handwerkskunst"),TEXT("6 % mehr Ertrag pro Handgriff und Stufe."),5,0,{},SkillPassive,0,5,100,2},
 {TEXT("Bauverträge"),TEXT("Je Stufe 5 % mehr Francs pro Bauteil."),5,1,{SKCraft},SkillPassive,0,5,300,2.1},
 {TEXT("Produktionsplanung"),TEXT("Je Stufe 5 % schneller arbeitende Werke."),5,2,{SKContract},SkillPassive,0,5,650,2.2},
 {TEXT("Großlager"),TEXT("Je Stufe weitere 8 % Lagerkapazität."),5,3,{SKProduction},SkillPassive,0,5,1000,2.3},
 {TEXT("Goldgespür"),TEXT("Je Stufe 5 % kürzere Wartezeit auf goldene Nieten."),5,4,{SKWarehouse},SkillPassive,0,5,1500,2.3},
 {TEXT("Transportmeister"),TEXT("Je Stufe 5 % mehr Nutzlast für das Fahrzeug."),5,5,{SKGold},SkillPassive,0,5,2100,2.5},
 {TEXT("Baumeister"),TEXT("Je Stufe 8 % mehr Handertrag und Fabrikleistung."),5,6,{SKTransport,SKIndustry},SkillPassive,0,5,3500,2.8},
 {TEXT("Werktechnik"),TEXT("Jeder Handgriff schafft 30 % mehr. Separat vom Krafttraining."),0,1,{SKTool0},SkillVerb,VHand,9999,0,1},
 {TEXT("Patent"),TEXT("Alle Werke arbeiten 40 % schneller je Stufe."),4,2,{SKBelt},SkillVerb,VPatent,9999,0,1},
 {TEXT("Bauvertrag"),TEXT("20 % mehr Francs pro Bauteil je Stufe."),5,1,{SKCraft},SkillVerb,VLohn,9999,0,1},
 {TEXT("Schwung"),TEXT("Wer am Stück arbeitet, wird um weitere 25 % schneller."),0,3,{SKTool1},SkillVerb,VSchwung,20,0,1},
 {TEXT("Goldgräber"),TEXT("Goldene Nieten kommen 6 % öfter."),5,4,{SKVerbLohn},SkillVerb,VGold,15,0,1},
 {TEXT("Arbeitsrhythmus"),TEXT("7 % allgemeiner Tempo-Bonus; unabhängig von den beiden Trainingslevels."),2,2,{SKBag},SkillVerb,VTempo,15,0,1},
 {TEXT("Abbauteam"),TEXT("Stelle pro Stufe einen Bergarbeiter ein. Er erschließt echte Vorkommen und lädt Erz und Kohle auf deine Ente in der Mine."),1,7,{SKPick,SKOre},SkillPassive,0,5,900,2.1},
 {TEXT("Dynamitabbau"),TEXT("Spielerischer Gesteins-Burst: das Team gewinnt je Arbeitszyklus zusätzliche Erzbrocken aus vorhandenen Vorkommen."),1,8,{SKMineWorkers,SKMine},SkillPassive,0,3,2400,2.5},
 {TEXT("Automatischer Erztransport"),TEXT("Liefert Erz und Kohle aus deiner Ente in der Mine ins Baustellenlager. Am Hochofen mit E einfüllen. Mehr Stufen = schneller."),1,9,{SKMineWorkers,SKLift},SkillPassive,0,3,1800,2.4},
 {TEXT("Schaufelbreite"),TEXT("Pro Stufe 15 % größerer Grabungsradius; auch die Startschaufel wird verbessert."),1,10,{},SkillPassive,0,5,40,2.0},
 {TEXT("Schaufelschwung"),TEXT("Pro Stufe 12 % schneller graben, unabhängig von Modell und Abbaugeschwindigkeit."),1,11,{},SkillPassive,0,5,50,2.1}
};
int32 FKzStand::SkillLevel(int32 I) const {
 if(!Skills.IsValidIndex(I)) return 0; const FSkillNode& N=Skills[I];
 switch(N.Art){case SkillTool:return (Zeug & (1<<N.Ziel))?1:0;case SkillGear:return Ger[N.Ziel];case SkillVerb:return Up[N.Ziel];case SkillTrain:return Train[N.Ziel];case SkillMilestone:return (N.Ziel==2?FMath::Min(Train[0],Train[1]):Train[N.Ziel])>=N.Max?1:0;default:return SkillRanks[I];}
}
int32 FKzStand::SkillMax(int32 I) const {return Skills.IsValidIndex(I)?(Skills[I].Art==SkillMilestone?1:Skills[I].Max):0;}
bool FKzStand::SkillTraining(int32 I) const {return Skills.IsValidIndex(I)&&(Skills[I].Art==SkillTrain||Skills[I].Art==SkillMilestone);}
bool FKzStand::SkillFrei(int32 I) const {if(!Skills.IsValidIndex(I))return false;for(int32 V:Skills[I].Voraussetzungen)if(SkillLevel(V)<1)return false;return true;}
FKzZahl FKzStand::SkillPreis(int32 I) const {if(!Skills.IsValidIndex(I))return FKzZahl();const auto& N=Skills[I];return N.Art==SkillGear?GerPreis(N.Ziel):N.Art==SkillVerb?VerbPreis(N.Ziel):N.Art==SkillTool?FKzZahl(Kz::Zeug[N.Ziel].Preis):N.Art==SkillPassive?FKzZahl(N.Preis*FMath::Pow(N.Faktor,(double)SkillLevel(I))):FKzZahl();}
bool FKzStand::SkillKaufbar(int32 I) const {return Skills.IsValidIndex(I)&&!SkillTraining(I)&&SkillFrei(I)&&SkillLevel(I)<SkillMax(I)&&Geld>=SkillPreis(I);}
bool FKzStand::SkillKaufen(int32 I){if(!SkillKaufbar(I))return false;const auto& N=Skills[I];if(N.Art==SkillTool)return KaufeZeug(N.Ziel);if(N.Art==SkillGear)return KaufeGeraet(N.Ziel);if(N.Art==SkillVerb)return KaufeVerb(N.Ziel);const FKzZahl P=SkillPreis(I);Geld=Geld-P;++SkillRanks[I];return true;}
int32 FKzStand::TrainXPGoal(int32 I) const {return I>=0&&I<2?FKzPlayerTraining::Goal(Train[I]):1;}
int32 FKzStand::TrainXPAdd(int32 I,int32 XP){if(I<0||I>1)return 0;return FKzPlayerTraining::Add(Train[I],TrainXP[I],XP);}
bool FKzStand::TrainGain(int32 I){if(I<0||I>1||Train[I]>=25)return false;++Train[I];return true;}
double FKzStand::GehTempo() const{return (1+.5*(Tempo()-1))*(1+.035*Train[1]+.05*(Train[1]>=5)+.05*(Train[1]>=15)+.10*(Train[1]>=25&&Train[0]>=25));}
double FKzStand::HandTempo() const{return FMath::Min(4.0,FMath::Min(1.6,Tempo())*(1+.045*Train[0]+.05*(Train[0]>=5)+.05*(Train[0]>=15)+.10*(Train[1]>=25&&Train[0]>=25)));}
