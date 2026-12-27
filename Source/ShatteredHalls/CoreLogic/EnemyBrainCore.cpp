#include "CoreLogic/EnemyBrainCore.h"
#include <algorithm>

namespace ShatteredCore
{

HollowBrain::HollowBrain(const EnemyDef& Def)
    : Config(Def)
{
}

void HollowBrain::Stagger(double Duration)
{
    StaggerTimer = std::max(StaggerTimer, Duration);
}

EnemyDecision HollowBrain::Update(const EnemyPerceptionInput& In)
{
    EnemyDecision Out;
    const double Dt = std::max(0.0, In.DeltaSeconds);
    AttackCooldown = std::max(0.0, AttackCooldown - Dt);
    StaggerTimer = std::max(0.0, StaggerTimer - Dt);
    TrapTimer = std::max(0.0, TrapTimer - Dt);

    if (!In.bNightActive)
    {
        State = EnemyAIState::Dormant;
        Out.State = State;
        return Out;
    }

    if (In.bHitSnareTrap)
    {
        TrapTimer = 5.0;
    }
    if (TrapTimer > 0.0 || StaggerTimer > 0.0)
    {
        State = EnemyAIState::Trapped;
        Out.State = State;
        return Out;
    }

    if (In.bInsideProtectiveWard)
    {
        State = EnemyAIState::WardRepelled;
        Vec3 Away = (In.EnemyPos - In.WardPos).Normalized();
        if (Away.LengthSquared() < 0.01) Away = {1.0, 0.0, 0.0};
        Out.State = State;
        Out.MoveTarget = In.WardPos + Away * (Config.WardRepelRadius + 240.0);
        Out.MoveSpeed = Config.InvestigateSpeed;
        Out.bEmitVocalCue = true;
        return Out;
    }

    const double DistToPlayer = In.EnemyPos.Distance(In.PlayerPos);
    const double EffectiveSight = Config.SightRadius * (In.bPlayerCrouching ? 0.55 : 1.0) * In.ThreatMultiplier;

    if (In.bEnemyHasLineOfSightToPlayer && DistToPlayer <= EffectiveSight)
    {
        State = EnemyAIState::Hunt;
        InvestigateTarget = In.PlayerPos;
        InvestigateTimer = 6.0;
    }
    else if (In.bHeardNoise)
    {
        const double NoiseDist = In.EnemyPos.Distance(In.NoisePos);
        const double Audible = std::min(Config.HearingRadius * In.ThreatMultiplier, In.NoiseStrength);
        if (NoiseDist <= Audible)
        {
            InvestigateTarget = In.NoisePos;
            InvestigateTimer = 8.0;
            if (State != EnemyAIState::Hunt)
            {
                State = EnemyAIState::InvestigateSound;
                Out.bEmitVocalCue = true;
            }
        }
    }

    if (State == EnemyAIState::Hunt && In.bBlockingBarricadeAhead && !In.BlockingBarricadeId.empty())
    {
        State = EnemyAIState::AttackBarricade;
        Out.State = State;
        Out.BarricadeId = In.BlockingBarricadeId;
        if (AttackCooldown <= 0.0)
        {
            Out.bShouldAttackBarricade = true;
            Out.BarricadeDamage = Config.BarricadeDamage * In.ThreatMultiplier;
            AttackCooldown = 1.6;
        }
        return Out;
    }

    if (State == EnemyAIState::Hunt)
    {
        Out.MoveTarget = In.PlayerPos;
        Out.MoveSpeed = Config.HuntSpeed * std::min(1.3, 0.8 + 0.2 * In.ThreatMultiplier);
        if (DistToPlayer <= 135.0 && AttackCooldown <= 0.0 && In.bEnemyHasLineOfSightToPlayer)
        {
            Out.bShouldAttackPlayer = true;
            Out.AttackDamage = Config.AttackDamage;
            AttackCooldown = 1.5;
        }
        if (!In.bEnemyHasLineOfSightToPlayer)
        {
            InvestigateTimer -= Dt;
            if (InvestigateTimer <= 0.0) State = EnemyAIState::Patrol;
        }
    }
    else if (State == EnemyAIState::InvestigateSound)
    {
        Out.MoveTarget = InvestigateTarget;
        Out.MoveSpeed = Config.InvestigateSpeed * std::min(1.25, In.ThreatMultiplier);
        InvestigateTimer -= Dt;
        if (In.EnemyPos.Distance(InvestigateTarget) < 120.0 || InvestigateTimer <= 0.0)
        {
            State = EnemyAIState::Patrol;
        }
    }
    else
    {
        State = EnemyAIState::Patrol;
        Out.MoveSpeed = Config.PatrolSpeed;
        Out.MoveTarget = In.EnemyPos;
    }

    Out.State = State;
    return Out;
}

MarionetteBrain::MarionetteBrain(const EnemyDef& Def)
    : Config(Def)
{
}

bool MarionetteBrain::IsObservedByPlayer(const Vec3& PlayerPos, const Vec3& CamForward, const Vec3& EnemyPos, bool bHasLOS, double CosHalfFov)
{
    if (!bHasLOS) return false;
    const Vec3 ToEnemy = (EnemyPos - PlayerPos).Normalized();
    const Vec3 Fwd = CamForward.Normalized();
    return Fwd.Dot(ToEnemy) >= CosHalfFov;
}

EnemyDecision MarionetteBrain::Update(const EnemyPerceptionInput& In)
{
    EnemyDecision Out;
    const double Dt = std::max(0.0, In.DeltaSeconds);
    AttackCooldown = std::max(0.0, AttackCooldown - Dt);
    TrapTimer = std::max(0.0, TrapTimer - Dt);
    ClackCooldown = std::max(0.0, ClackCooldown - Dt);

    if (!In.bNightActive)
    {
        State = EnemyAIState::Dormant;
        Out.State = State;
        return Out;
    }

    if (In.bHitSnareTrap)
    {
        TrapTimer = 5.5;
    }
    if (TrapTimer > 0.0)
    {
        State = EnemyAIState::Trapped;
        Out.State = State;
        return Out;
    }

    if (In.bInsideProtectiveWard)
    {
        State = EnemyAIState::WardRepelled;
        Vec3 Away = (In.EnemyPos - In.WardPos).Normalized();
        if (Away.LengthSquared() < 0.01) Away = {0.0, 1.0, 0.0};
        Out.State = State;
        Out.MoveTarget = In.WardPos + Away * (Config.WardRepelRadius + 260.0);
        Out.MoveSpeed = Config.InvestigateSpeed;
        return Out;
    }

    // Core signature mechanic: freezes instantly when directly observed
    if (IsObservedByPlayer(In.PlayerPos, In.PlayerCameraForward, In.EnemyPos, In.bPlayerHasLineOfSightToEnemy, 0.45))
    {
        State = EnemyAIState::FrozenObserved;
        Out.State = State;
        Out.MoveSpeed = 0.0;
        Out.MoveTarget = In.EnemyPos;
        return Out;
    }

    const double DistToPlayer = In.EnemyPos.Distance(In.PlayerPos);

    if (In.bBlockingBarricadeAhead && !In.BlockingBarricadeId.empty() && DistToPlayer <= Config.SightRadius)
    {
        State = EnemyAIState::AttackBarricade;
        Out.State = State;
        Out.BarricadeId = In.BlockingBarricadeId;
        if (AttackCooldown <= 0.0)
        {
            Out.bShouldAttackBarricade = true;
            Out.BarricadeDamage = Config.BarricadeDamage;
            AttackCooldown = 1.9;
        }
        return Out;
    }

    if (DistToPlayer <= Config.SightRadius * In.ThreatMultiplier)
    {
        State = EnemyAIState::Hunt;
        Out.MoveSpeed = Config.HuntSpeed * std::min(1.3, 0.85 + 0.15 * In.ThreatMultiplier);
        Out.MoveTarget = In.PlayerPos;
        if (ClackCooldown <= 0.0)
        {
            Out.bEmitVocalCue = true;
            ClackCooldown = 3.2;
        }
        if (DistToPlayer <= 130.0 && AttackCooldown <= 0.0)
        {
            Out.bShouldAttackPlayer = true;
            Out.AttackDamage = Config.AttackDamage;
            AttackCooldown = 1.4;
        }
    }
    else
    {
        State = EnemyAIState::Stalk;
        Out.MoveSpeed = Config.InvestigateSpeed;
        Out.MoveTarget = In.PlayerPos;
    }

    Out.State = State;
    return Out;
}

} // namespace ShatteredCore
