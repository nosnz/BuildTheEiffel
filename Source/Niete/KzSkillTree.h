#pragma once
#include "CoreMinimal.h"
namespace Kz {
 enum ESkillKind : uint8 { SkillTool, SkillGear, SkillPassive, SkillTrain, SkillMilestone, SkillVerb };
 enum ESkillID : int32 { SKTool0, SKTool1, SKTool2, SKTool3, SKTool4, SKTool5, SKTool6, SKShovel, SKPick, SKHeadlamp, SKLamp, SKLift, SKOre, SKMine, SKBag, SKVan, SKMotor, SKTrailer, SKCart, SKStorage, SKCarry, SKStrength, SKSpeed, SKStrength5, SKSpeed5, SKStrength15, SKSpeed15, SKTrainingMaster, SKBelt, SKSort, SKSling, SKCrane, SKDrone, SKPower, SKIndustry, SKCraft, SKContract, SKProduction, SKWarehouse, SKGold, SKTransport, SKMaster, SKVerbHand, SKVerbPatent, SKVerbLohn, SKVerbSchwung, SKVerbGold, SKVerbTempo, SKMineWorkers, SKMineBlast, SKMineHaul, SKShovelRadius, SKShovelSpeed, SkillCount };
 struct FSkillNode { const TCHAR* Name; const TCHAR* Beschreibung; int32 Zweig, Reihe; TArray<int32> Voraussetzungen; ESkillKind Art; int32 Ziel, Max; double Preis, Faktor; };
 extern const TArray<FSkillNode> Skills;
}
