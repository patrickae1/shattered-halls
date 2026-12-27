#pragma once

#include "CoreLogic/CoreTypes.h"

namespace ShatteredCore
{

struct EnemyPerceptionInput
{
    double DeltaSeconds = 0.0;
    bool bNightActive = false;
    double ThreatMultiplier = 1.0;

    Vec3 EnemyPos;
    Vec3 PlayerPos;
    Vec3 PlayerCameraForward{1.0, 0.0, 0.0};
    bool bPlayerHasLineOfSightToEnemy = false;
    bool bEnemyHasLineOfSightToPlayer = false;
    bool bPlayerCrouching = false;

    bool bHeardNoise = false;
    Vec3 NoisePos;
    double NoiseStrength = 0.0; // Effective audible radius

    bool bInsideProtectiveWard = false;
    Vec3 WardPos;
    bool bBlockingBarricadeAhead = false;
    std::string BlockingBarricadeId;
    bool bHitSnareTrap = false;
};

struct EnemyDecision
{
    EnemyAIState State = EnemyAIState::Dormant;
    Vec3 MoveTarget;
    double MoveSpeed = 0.0;
    bool bShouldAttackPlayer = false;
    bool bShouldAttackBarricade = false;
    std::string BarricadeId;
    double AttackDamage = 0.0;
    double BarricadeDamage = 0.0;
    bool bEmitVocalCue = false;
};

class HollowBrain
{
public:
    explicit HollowBrain(const EnemyDef& Def);
    EnemyDecision Update(const EnemyPerceptionInput& In);
    EnemyAIState GetState() const { return State; }
    void ForceState(EnemyAIState S) { State = S; }
    void Stagger(double Duration);

private:
    EnemyDef Config;
    EnemyAIState State = EnemyAIState::Dormant;
    Vec3 InvestigateTarget;
    double InvestigateTimer = 0.0;
    double AttackCooldown = 0.0;
    double StaggerTimer = 0.0;
    double TrapTimer = 0.0;
};

class MarionetteBrain
{
public:
    explicit MarionetteBrain(const EnemyDef& Def);
    EnemyDecision Update(const EnemyPerceptionInput& In);
    EnemyAIState GetState() const { return State; }
    void ForceState(EnemyAIState S) { State = S; }
    static bool IsObservedByPlayer(const Vec3& PlayerPos, const Vec3& CamForward, const Vec3& EnemyPos, bool bHasLOS, double CosHalfFov = 0.5);

private:
    EnemyDef Config;
    EnemyAIState State = EnemyAIState::Dormant;
    double AttackCooldown = 0.0;
    double TrapTimer = 0.0;
    double ClackCooldown = 0.0;
};

} // namespace ShatteredCore
