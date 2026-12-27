#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "CraftingComponent.generated.h"

UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class SHATTEREDHALLS_API UCraftingComponent : public UActorComponent
{
    GENERATED_BODY()

public:
    UCraftingComponent();

    UFUNCTION(BlueprintCallable, Category="Crafting")
    bool TryCraftRecipe(const FString& RecipeId, FString& OutMessage);

    UFUNCTION(BlueprintPure, Category="Crafting")
    bool IsNearWorkbench() const;

    UFUNCTION(BlueprintPure, Category="Crafting")
    bool IsNearCookingStation() const;
};
