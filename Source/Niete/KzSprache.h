// Anzeigesprache und Tastennamen
#pragma once
#include "CoreMinimal.h"
namespace Kz { extern bool bEnglisch, bFehltMelden; extern int32 SpracheNr; extern TFunction<FString(const FString&)> TasteName; FString Sprich(const FString& T); void SpracheNeu(); bool SystemEnglisch(); }
