#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "SaveLoadSubsystem.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnSaveOperationComplete, bool, bSuccess, FString, Message);

UCLASS()
class SHATTEREDHALLS_API USaveLoadSubsystem : public UGameInstanceSubsystem
{
    GENERATED_BODY()

public:
    static inline const FString DefaultSlotName = TEXT("ShatteredHalls_Slot0");

    UPROPERTY(BlueprintAssignable, Category="Save")
    FOnSaveOperationComplete OnSaveCompleted;

    UPROPERTY(BlueprintAssignable, Category="Save")
    FOnSaveOperationComplete OnLoadCompleted;

    UFUNCTION(BlueprintCallable, Category="Save")
    bool SaveCurrentGame(const FString& SlotName = TEXT("ShatteredHalls_Slot0"));

    UFUNCTION(BlueprintCallable, Category="Save")
    bool LoadSavedGame(const FString& SlotName = TEXT("ShatteredHalls_Slot0"));

    UFUNCTION(BlueprintPure, Category="Save")
    bool DoesSaveExist(const FString& SlotName = TEXT("ShatteredHalls_Slot0")) const;
};
