#include "UI/Tactical/HUD/Slots/PassiveAbilitySlot.h"
#include "UI/Tactical/ViewModels/PassiveAbilityViewModel.h"
#include "Components/Image.h"

void UPassiveAbilitySlot::Show(const UPassiveAbilityViewModel& Passive)
{
	Bindings.Reset();
	Followed = nullptr;
	AbilityIcon->SetBrushFromTexture(Passive.GetIcon());
	SetToolTipText(Passive.GetTooltip());
}

void UPassiveAbilitySlot::Follow(UPassiveAbilityViewModel& Passive)
{
	Show(Passive);
	Followed = &Passive;
	ShownProcCount = Passive.GetProcCount();
	Bindings.Bind(&Passive, UPassiveAbilityViewModel::FFieldNotificationClassDescriptor::ProcCount, this, &ThisClass::HandleProcCount);
}

void UPassiveAbilitySlot::NativeDestruct()
{
	Bindings.Reset();
	Super::NativeDestruct();
}

void UPassiveAbilitySlot::HandleProcCount()
{
	const int32 ProcCount = Followed->GetProcCount();
	if (ProcCount != ShownProcCount && ProcFlash)
	{
		PlayAnimation(ProcFlash);
	}
	ShownProcCount = ProcCount;
}
