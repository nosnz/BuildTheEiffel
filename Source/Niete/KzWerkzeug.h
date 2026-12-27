// Nur fuer den Import im Editor
#pragma once
#include "Kismet/BlueprintFunctionLibrary.h"
#include "Engine/StaticMesh.h"
#include "KzWerkzeug.generated.h"
UCLASS()
class UKzWerkzeug : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()
public:
	UFUNCTION(BlueprintCallable, Category = "Kz") static void VolleUV(UStaticMesh* M);
};
