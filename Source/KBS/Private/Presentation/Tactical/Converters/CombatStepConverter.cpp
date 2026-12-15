#include "Presentation/Tactical/Converters/CombatStepConverter.h"
#include "GameplayTypes/Tags/Audio/AudioTags.h"
#include "Presentation/KBSPresentationLog.h"
#include "Presentation/Assets/AbilityPresentationAsset.h"
#include "Presentation/Tactical/TacticalPresentationBuilderConfig.h"
#include "Presentation/Tactical/Actions/DeliveryPresentationAction.h"
#include "GameMechanics/Tactical/Grid/Subsystems/Logs/TacLogAbilitySteps.h"
#include "GameMechanics/Tactical/Grid/Subsystems/Logs/TacLogPayloads.h"
#include "GameMechanics/Tactical/Grid/Subsystems/TacGridSubsystem.h"
#include "GameMechanics/Units/Unit.h"
#include "GameMechanics/Units/UnitGridMetadata.h"
#include "GameMechanics/Units/Components/UnitVisualsComponent.h"
#include "GameplayTypes/Tags/Visual/UnitVisualTags.h"
#include "Presentation/Tactical/Actions/FloatingTextPresentationAction.h"
#include "Presentation/Tactical/Converters/CombatSoundActions.h"
#include "Presentation/Tactical/Converters/VisualCueActions.h"
#include "Presentation/Tactical/Actions/TacticalMontagePresentationAction.h"
#include "Presentation/Core/Actions/MontagePresentationAction.h"
#include "Presentation/Core/Actions/MovePresentationAction.h"
#include "GameplayTypes/TacticalMovementConstants.h"
#include "Presentation/Tactical/Actions/AoEReactionPresentationAction.h"
#include "Math/RandomStream.h"
#include "NiagaraSystem.h"
#include "Sound/SoundBase.h"

namespace
{
	FAoEReactionStep MakeReactionStep(AUnit* Actor, FGameplayTag Tag, float Timeout, bool bMarksActorDead)
	{
		FAoEReactionStep Step;
		Step.Context.Actor = Actor;
		Step.Context.MontageTag = Tag;
		Step.TimeoutDuration = Timeout;
		Step.bMarksActorDead = bMarksActorDead;
		return Step;
	}

	UMontagePresentationAction* MakeMontageAction(AUnit* Actor, FGameplayTag Tag, FName EarlyExitNotifyName = NAME_None)
	{
		if (!Actor->GetVisualsComponent()->HasMontage(Tag))
		{
			if (CVarDumpSequence.GetValueOnGameThread())
			{
				UE_LOG(LogKBSPresentation, Warning,
					TEXT("[PresentationDump] MakeMontageAction: no montage for tag '%s' on unit '%s' - slot skipped"),
					*Tag.ToString(), *Actor->GetName());
			}
			return nullptr;
		}

		UTacticalMontagePresentationAction* Action = NewObject<UTacticalMontagePresentationAction>();
		Action->Context.Actor = Actor;
		Action->Context.MontageTag = Tag;
		Action->Context.EarlyExitNotifyName = EarlyExitNotifyName;
		return Action;
	}

	UMovePresentationAction* MakeSnapRotationAction(AUnit* Actor, const FVector& Location, const FRotator& Rotation)
	{
		UMovePresentationAction* Action = NewObject<UMovePresentationAction>();
		Action->Context.Actor = Actor;
		Action->Context.Path.Add(FPresentationMoveSegment(Location, Location, 0.f, Rotation));
		Action->Context.FinalRotation = Rotation;
		return Action;
	}

	UMovePresentationAction* MakeFaceTargetAction(AUnit* Attacker, const FTacLogCombatStep& Step,
	                                              const FPresentationBuildContext& Context)
	{
		FTacCoordinates FaceCoords = FTacCoordinates::Invalid();
		if (Context.AbilityPayload && Context.AbilityPayload->Command.IsValidCell())
		{
			FaceCoords = Context.AbilityPayload->Command;
		}
		else if (!Step.HitRecords.IsEmpty())
		{
			FaceCoords = Step.HitRecords[0].TargetCoords;
		}
		if (!FaceCoords.IsValidCell())
		{
			return nullptr;
		}

		const FVector From = Context.GridSubsystem->GetCellWorldLocation(Attacker->GetGridMetadata().Coords);
		FVector Direction = Context.GridSubsystem->GetCellWorldLocation(FaceCoords) - From;
		Direction.Z = 0.f;
		if (Direction.IsNearlyZero())
		{
			return nullptr;
		}

		FRotator Facing = Direction.Rotation();
		Facing.Yaw += FTacMovementConstants::ModelForwardOffset;
		return MakeSnapRotationAction(Attacker, From, Facing);
	}

	// Returns the attacker to the orientation its grid metadata owns, undoing the face-target turn.
	UMovePresentationAction* MakeRestoreOrientationAction(AUnit* Attacker, const FPresentationBuildContext& Context)
	{
		const FUnitGridMetadata& Metadata = Attacker->GetGridMetadata();
		const FVector From = Context.GridSubsystem->GetCellWorldLocation(Metadata.Coords);
		return MakeSnapRotationAction(Attacker, From, UUnitVisualsComponent::OrientationToRotation(Metadata.Orientation));
	}

	UFloatingTextPresentationAction* MakeHitText(AUnit* Target, const FTacLogHitRecord& Hit,
	                                             const UTacticalPresentationBuilderConfig* Config)
	{
		UFloatingTextPresentationAction* Action = NewObject<UFloatingTextPresentationAction>();
		Action->Context.Actor = Target;

		switch (Hit.Outcome)
		{
		case EHitOutcome::Hit:
			if (Hit.IsHeal())
			{
				Action->Context.Text = FText::FromString(FString::Printf(TEXT("+%d"), Hit.DamageResult.Damage));
				Action->Context.Color = Config ? Config->HealColor : FLinearColor::Green;
				return Action;
			}
			Action->Context.Text = FText::AsNumber(Hit.DamageResult.Damage);
			Action->Context.Color = Config ? Config->DamageColor : FLinearColor::Red;
			return Action;
		case EHitOutcome::Miss:
			Action->Context.Text = NSLOCTEXT("CombatStepConverter", "Miss", "Miss");
			Action->Context.Color = Config ? Config->MissColor : FLinearColor::Gray;
			return Action;
		case EHitOutcome::Immune:
			Action->Context.Text = NSLOCTEXT("CombatStepConverter", "Immune", "Immune");
			Action->Context.Color = Config ? Config->ImmuneColor : FLinearColor::Blue;
			return Action;
		case EHitOutcome::Warded:
			Action->Context.Text = NSLOCTEXT("CombatStepConverter", "Warded", "Warded");
			Action->Context.Color = Config ? Config->WardedColor : FLinearColor(0.f, 0.8f, 0.8f);
			return Action;
		default:
			// Cancelled - nothing happened, nothing to show.
			return nullptr;
		}
	}

	// The ability-level manifest when set, else the weapon's one snapshotted in the step. May be null.
	const UAbilityPresentationAsset* ResolveManifest(const FTacLogCombatStep& Step,
	                                                 const FPresentationBuildContext& Context)
	{
		if (!Context.Manifest && !Step.WeaponDeliveryManifest.IsNull())
		{
			return Cast<UAbilityPresentationAsset>(Step.WeaponDeliveryManifest.ResolveObject());
		}
		return Context.Manifest;
	}

	// Sound of a hit landing without a delivery (a delivery plays its own on arrival). Null means silence.
	USoundBase* ResolveMeleeImpact(const FTacLogCombatStep& Step, const FPresentationBuildContext& Context)
	{
		// No attacker actor (e.g. DoT): nothing struck the target.
		if (!Context.UnitLookup->Contains(Step.AttackerId))
		{
			return nullptr;
		}
		const UAbilityPresentationAsset* Manifest = ResolveManifest(Step, Context);
		if (Manifest && !Manifest->Combat.IsEmpty())
		{
			return nullptr;
		}
		if (Manifest && Manifest->Combat.ImpactSFX)
		{
			return Manifest->Combat.ImpactSFX;
		}
		return TacticalLogConverters::FindCombatSound(Context, TAG_AUDIO_COMBAT_IMPACT);
	}

	// How the hit's outcome sounds on the target. MeleeImpact is only for a hit that actually took health.
	void AppendOutcomeSound(AUnit* Target, const FTacLogHitRecord& Hit, USoundBase* MeleeImpact,
	                        const FPresentationBuildContext& Context,
	                        TArray<TObjectPtr<UPresentationSequenceAction>>& OutActions)
	{
		using namespace TacticalLogConverters;

		switch (ClassifyHitSound(Hit))
		{
		case EHitSoundKind::Miss:   AppendCombatSound(Target, TAG_AUDIO_COMBAT_MISS, Context, OutActions); break;
		case EHitSoundKind::Impact: AppendSoundAction(Target, MeleeImpact, OutActions); break;
		case EHitSoundKind::Heal:   AppendCombatSound(Target, TAG_AUDIO_COMBAT_HEAL, Context, OutActions); break;
		case EHitSoundKind::Ward:   AppendCombatSound(Target, TAG_AUDIO_COMBAT_WARD, Context, OutActions); break;
		case EHitSoundKind::Immune: AppendCombatSound(Target, TAG_AUDIO_COMBAT_IMMUNE, Context, OutActions); break;
		case EHitSoundKind::None:   break;
		}
	}

	// Builds the delivery action for this combat step.
	// Returns nullptr when no manifest is available or topology is None.
	UDeliveryPresentationAction* MakeDeliveryAction(const FTacLogCombatStep& Step,
	                                                const FPresentationBuildContext& Context)
	{
		const UAbilityPresentationAsset* Manifest = ResolveManifest(Step, Context);
		if (!Manifest || Manifest->Combat.IsEmpty())
		{
			return nullptr;
		}

		const FDeliveryPresentation& Delivery = Manifest->Combat;

		AUnit* const* FoundAttacker = Context.UnitLookup->Find(Step.AttackerId);
		if (!FoundAttacker)
		{
			// No attacker actor on field (e.g. DoT) - delivery requires a source position.
			return nullptr;
		}
		AActor* WorldContextActor = *FoundAttacker;
		const FVector AttackerPos = (*FoundAttacker)->GetVisualsComponent()->GetAnchorSocketLocation(Delivery.MuzzleSocket);

		UNiagaraSystem* TrailVFX  = Delivery.TrailVFX.Get();
		UNiagaraSystem* ImpactVFX = Delivery.ImpactVFX.Get();
		USoundBase*     LaunchSFX = Delivery.LaunchSFX.Get();
		USoundBase*     TrailSFX  = Delivery.TrailSFX.Get();
		USoundBase*     ImpactSFX = Delivery.ImpactSFX.Get();

		UDeliveryPresentationAction* Action = NewObject<UDeliveryPresentationAction>();

		switch (Delivery.Topology)
		{
		case EDeliveryTopology::OnePerTarget:
		{
			for (int32 HitIdx = 0; HitIdx < Step.HitRecords.Num(); ++HitIdx)
			{
				const FTacLogHitRecord& Hit = Step.HitRecords[HitIdx];
				const FVector TargetPos = Context.GridSubsystem->GetCellCenterWorldLocation(Hit.TargetCoords);

				FProjectileActionContext Proj;
				Proj.WorldContextActor = WorldContextActor;
				Proj.StartLocation     = AttackerPos;
				Proj.EndLocation       = TargetPos;
				Proj.Speed             = Delivery.Speed;
				Proj.LaunchSFX         = LaunchSFX;
				Proj.TrailVFX          = TrailVFX;
				Proj.TrailSFX          = TrailSFX;
				Proj.ImpactVFX         = ImpactVFX;
				Proj.ImpactSFX         = TacticalLogConverters::ClassifyHitSound(Hit) == TacticalLogConverters::EHitSoundKind::Impact ? ImpactSFX : nullptr;
				Proj.ActorClass        = Delivery.ActorClass;
				Action->ProjectileContexts.Add(Proj);

				// Reproducible per-chain delay seeded from EventId + target index.
				if (Delivery.MaxStaggerDelay > 0.f)
				{
					FRandomStream Stream(HashCombine(GetTypeHash(Context.EventId), (uint32)HitIdx));
					Action->ChainStartDelays.Add(Stream.FRandRange(0.f, Delivery.MaxStaggerDelay));
				}
				else
				{
					Action->ChainStartDelays.Add(0.f);
				}
			}
			break;
		}

		case EDeliveryTopology::SingleToPoint:
		{
			checkf(Context.AbilityPayload,
				TEXT("SingleToPoint delivery requires an ability-use payload for the Command coordinate"));
			const FVector TargetPos = Context.GridSubsystem->GetCellCenterWorldLocation(Context.AbilityPayload->Command);

			FProjectileActionContext Proj;
			Proj.WorldContextActor = WorldContextActor;
			Proj.StartLocation     = AttackerPos;
			Proj.EndLocation       = TargetPos;
			Proj.Speed             = Delivery.Speed;
			Proj.LaunchSFX         = LaunchSFX;
			Proj.TrailVFX          = TrailVFX;
			Proj.TrailSFX          = TrailSFX;
			Proj.ImpactVFX         = ImpactVFX;
			Proj.ImpactSFX         = ImpactSFX;
			Proj.ActorClass        = Delivery.ActorClass;
			Action->ProjectileContexts.Add(Proj);
			Action->ChainStartDelays.Add(0.f);
			break;
		}

		case EDeliveryTopology::PerTargetVfx:
		{
			for (int32 HitIdx = 0; HitIdx < Step.HitRecords.Num(); ++HitIdx)
			{
				const FTacLogHitRecord& Hit = Step.HitRecords[HitIdx];
				FDeliveryVfxChain VfxChain;
				VfxChain.Location         = Context.GridSubsystem->GetCellCenterWorldLocation(Hit.TargetCoords);
				VfxChain.ImpactVFX        = ImpactVFX;
				VfxChain.ImpactSFX        = TacticalLogConverters::ClassifyHitSound(Hit) == TacticalLogConverters::EHitSoundKind::Impact ? ImpactSFX : nullptr;
				VfxChain.WorldContextActor = WorldContextActor;
				Action->VfxChains.Add(VfxChain);

				if (Delivery.MaxStaggerDelay > 0.f)
				{
					FRandomStream Stream(HashCombine(GetTypeHash(Context.EventId), (uint32)HitIdx));
					Action->ChainStartDelays.Add(Stream.FRandRange(0.f, Delivery.MaxStaggerDelay));
				}
				else
				{
					Action->ChainStartDelays.Add(0.f);
				}
			}
			break;
		}

		default:
			return nullptr;
		}

		const bool bHasChains = !Action->ProjectileContexts.IsEmpty() || !Action->VfxChains.IsEmpty();
		return bHasChains ? Action : nullptr;
	}
}

void TacticalLogConverters::ConvertCombatStep(const FTacLogCombatStep& Step,
                                              const FPresentationBuildContext& Context,
                                              TArray<TObjectPtr<UPresentationSequenceAction>>& OutActions)
{
	const bool bDump = CVarDumpSequence.GetValueOnGameThread() != 0;
	const int32 BaseActionCount = OutActions.Num();

	const FName ImpactNotify = Context.Config ? Context.Config->ImpactNotifyName : FName("Impact");
	const float HitReactionTimeout = Context.Config ? Context.Config->HitReactionTimeout : 1.5f;
	const float DeathTimeout       = Context.Config ? Context.Config->DeathTimeout       : 4.f;

	// Phase 1: Attacker turns to the target, then swing montage.
	bool bAttackerTurned = false;
	if (AUnit* const* FoundAttacker = Context.UnitLookup->Find(Step.AttackerId))
	{
		if (UMovePresentationAction* TurnAction = MakeFaceTargetAction(*FoundAttacker, Step, Context))
		{
			OutActions.Add(TurnAction);
			bAttackerTurned = true;
		}

		AppendVisualCueActions(*FoundAttacker, Step.WeaponAnimTag, ImpactNotify, OutActions);
	}

	// Phase 2: Delivery (projectile or per-target VFX).
	if (UDeliveryPresentationAction* DeliveryAction = MakeDeliveryAction(Step, Context))
	{
		OutActions.Add(DeliveryAction);
	}

	// Phase 3: Per-hit floating text labels.
	TArray<FAoEReactionChain> Chains;
	USoundBase* MeleeImpact = ResolveMeleeImpact(Step, Context);

	for (const FTacLogHitRecord& Hit : Step.HitRecords)
	{
		AUnit* const* FoundTarget = Context.UnitLookup->Find(Hit.TargetId);
		checkf(FoundTarget, TEXT("Combat step references unit %s - unit is present in UnitLookup"), *Hit.TargetId.ToString());
		AUnit* Target = *FoundTarget;

		if (UFloatingTextPresentationAction* HitText = MakeHitText(Target, Hit, Context.Config))
		{
			OutActions.Add(HitText);
		}
		AppendOutcomeSound(Target, Hit, MeleeImpact, Context, OutActions);

		if (!Hit.CausesHitReaction())
		{
			continue;
		}

		// Phase 4: Reaction chain entry for this target.
		FAoEReactionChain Chain;

		if (Target->GetVisualsComponent()->HasMontage(TAG_ANIM_HIT_REACTION))
		{
			Chain.Steps.Add(MakeReactionStep(Target, TAG_ANIM_HIT_REACTION, HitReactionTimeout, false));
		}

		if (Hit.bKilledTarget && Target->GetVisualsComponent()->HasMontage(TAG_ANIM_DEATH))
		{
			// bMarksActorDead pushes bIsDead to the AnimBP once the montage finishes, so the
			// state machine holds the dead pose. Timeout is a safety net for errored assets.
			Chain.Steps.Add(MakeReactionStep(Target, TAG_ANIM_DEATH, DeathTimeout, true));
		}

		if (!Chain.Steps.IsEmpty())
		{
			Chains.Add(MoveTemp(Chain));
		}
	}

	// Phase 4: AoE reaction chains (all hit targets in parallel).
	if (!Chains.IsEmpty())
	{
		UAoEReactionPresentationAction* ReactionAction = NewObject<UAoEReactionPresentationAction>();
		ReactionAction->Chains = MoveTemp(Chains);
		OutActions.Add(ReactionAction);
	}

	// Phase 5: Attacker flourish - one montage action when at least one hit killed its target.
	const bool bAnyKilled = !Step.HitRecords.IsEmpty() &&
		Step.HitRecords.ContainsByPredicate([](const FTacLogHitRecord& R) { return R.bKilledTarget; });
	if (bAnyKilled)
	{
		if (AUnit* const* FoundAttacker = Context.UnitLookup->Find(Step.AttackerId))
		{
			if (UMontagePresentationAction* FlourishAction = MakeMontageAction(*FoundAttacker, TAG_ANIM_FLOURISH))
			{
				OutActions.Add(FlourishAction);
			}
		}
	}

	// Phase 6: A surviving attacker turns back to its grid orientation (only if Phase 1 turned it).
	if (AUnit* const* FoundAttacker = Context.UnitLookup->Find(Step.AttackerId);
		FoundAttacker && bAttackerTurned && !(*FoundAttacker)->IsDead())
	{
		OutActions.Add(MakeRestoreOrientationAction(*FoundAttacker, Context));
	}

	if (bDump)
	{
		const int32 Added  = OutActions.Num() - BaseActionCount;
		const FString EventStr = Context.EventId.IsValid() ? Context.EventId.ToString() : TEXT("(no event)");
		UE_LOG(LogKBSPresentation, Log,
			TEXT("[PresentationDump] CombatStep event=%s attacker=%s: +%d actions"),
			*EventStr, *Step.AttackerId.ToString(), Added);
	}
}
