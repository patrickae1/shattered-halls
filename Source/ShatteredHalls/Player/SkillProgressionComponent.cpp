#include "Player/SkillProgressionComponent.h"
#include "Player/ShatteredHallsCharacter.h"

USkillProgressionComponent::USkillProgressionComponent()
{
    PrimaryComponentTick.bCanEverTick = false;
}

void USkillProgressionComponent::GrantXP(ShatteredCore::SkillType Skill, int32 Amount)
{
    int32 NewLevel = 1;
    if (Skills.AddXP(Skill, Amount, &NewLevel))
    {
        const FString Name = UTF8_TO_TCHAR(ShatteredCore::SkillDisplayName(Skill).c_str());
        OnSkillLeveledUp.Broadcast(Name, NewLevel);
        if (AShatteredHallsCharacter* Char = Cast<AShatteredHallsCharacter>(GetOwner()))
        {
            Char->PushNotification(FString::Printf(TEXT("Skill Up! %s reached Level %d"), *Name, NewLevel));
        }
    }
}
