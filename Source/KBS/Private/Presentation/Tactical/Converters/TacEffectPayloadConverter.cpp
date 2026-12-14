#include "Presentation/Tactical/Converters/TacEffectPayloadConverter.h"
#include "GameMechanics/Tactical/Grid/Subsystems/Logs/TacLogPayloads.h"
#include "GameMechanics/Units/Unit.h"
#include "GameMechanics/Units/BattleEffects/BattleEffectDataAsset.h"
#include "Presentation/Core/Actions/VfxPresentationAction.h"
#include "Presentation/Tactical/Converters/CombatSoundActions.h"
#include "Sound/SoundBase.h"
#include "Algo/AnyOf.h"
#include "Engine/AssetManager.h"
#include "NiagaraSystem.h"

void TacticalLogConverters::ConvertTacEffectPayload(const FTacEffectPayload& Payload, const FPresentationBuildContext& Context,
                                                    TArray<TObjectPtr<UPresentationSequenceAction>>& OutActions)
{
	AUnit* const* FoundUnit = Context.UnitLookup->Find(Payload.OwnerUnitId);
	checkf(FoundUnit, TEXT("Effect trigger payload references unit %s - unit is present in UnitLookup"), *Payload.OwnerUnitId.ToString());

	const UBattleEffectDataAsset* EffectAsset = Cast<UBattleEffectDataAsset>(
		UAssetManager::Get().GetPrimaryAssetObject(Payload.EffectAssetId));
	if (!EffectAsset)
	{
		return; // not every effect trigger has an asset (e.g. innate statuses)
	}

	AUnit* OwnerUnit = *FoundUnit;

	// An effect also activates when applied; only a tick deals damage, and the apply sound is the spawn step's.
	const bool bIsTick = Algo::AnyOf(Payload.Steps, [](const TInstancedStruct<FTacLogStepBase>& Step)
	{
		return Step.GetPtr<FTacLogCombatStep>() != nullptr;
	});
	if (bIsTick)
	{
		AppendSoundAction(OwnerUnit, EffectAsset->TickSFX, OutActions);
	}

	UNiagaraSystem* Vfx = EffectAsset->AppliedVFX.LoadSynchronous();
	if (!Vfx)
	{
		return;
	}

	UVfxPresentationAction* Action = NewObject<UVfxPresentationAction>();
	Action->Context.Actor = OwnerUnit;
	Action->Context.System = Vfx;
	Action->Context.Duration = EffectAsset->VFXDuration;
	Action->Context.ZOffset = OwnerUnit->GetSimpleCollisionHalfHeight();
	OutActions.Add(Action);
}
