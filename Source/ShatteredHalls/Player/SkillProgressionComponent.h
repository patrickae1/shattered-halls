#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "CoreLogic/SkillSystem.h"
#include "SkillProgressionComponent.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnSkillLeveledUp, FString, SkillName, int32, NewLevel);

UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class SHATTEREDHALLS_API USkillProgressionComponent : public UActorComponent
{
    GENERATED_BODY()

public:
    USkillProgressionComponent();

    UPROPERTY(BlueprintAssignable, Category="Skills")
    FOnSkillLeveledUp OnSkillLeveledUp;

    void GrantXP(ShatteredCore::SkillType Skill, int32 Amount);
    int32 GetLevel(ShatteredCore::SkillType Skill) const { return Skills.GetLevel(Skill); }

    const ShatteredCore::SkillSystem& GetCoreSystem() const { return Skills; }
    ShatteredCore::SkillSystem& GetMutableCoreSystem() { return Skills; }

private:
    ShatteredCore::SkillSystem Skills;
};
