#include "UI/Common/Widgets/AudioSettingsWidget.h"
#include "UI/Common/Widgets/VolumeRowWidget.h"
#include "UI/Common/ViewModels/AudioSettingsViewModel.h"
#include "Components/VerticalBox.h"

void UAudioSettingsWidget::NativeDestruct()
{
	Bindings.Reset();
	Super::NativeDestruct();
}

void UAudioSettingsWidget::SetDefinition(const UGameMenuDefinition& Definition)
{
	checkf(RowClass, TEXT("UAudioSettingsWidget: RowClass is not set"));
	checkf(Rows.IsEmpty(), TEXT("UAudioSettingsWidget: SetDefinition called twice"));
	for (int32 Index = 0; Index < static_cast<int32>(EKbsAudioChannel::Count); ++Index)
	{
		const EKbsAudioChannel Channel = static_cast<EKbsAudioChannel>(Index);
		UVolumeRowWidget* Row = CreateWidget<UVolumeRowWidget>(this, RowClass);
		RowList->AddChildToVerticalBox(Row);
		Row->Setup(Channel, Definition);
		Row->OnVolumeChanged.AddUObject(this, &UAudioSettingsWidget::HandleRowChanged);
		Rows.Add(Row);
	}
}

void UAudioSettingsWidget::SetViewModel(UAudioSettingsViewModel* InViewModel)
{
	checkf(InViewModel, TEXT("UAudioSettingsWidget: ViewModel is null"));
	Bindings.Reset();
	ViewModel = InViewModel;
	Bindings.Bind(ViewModel, UAudioSettingsViewModel::FFieldNotificationClassDescriptor::Volumes, this, &ThisClass::HandleVolumesChanged);
}

void UAudioSettingsWidget::HandleVolumesChanged()
{
	const TArray<float>& Volumes = ViewModel->GetVolumes();
	checkf(Volumes.Num() == Rows.Num(), TEXT("UAudioSettingsWidget: SetViewModel before SetDefinition"));
	for (int32 Index = 0; Index < Volumes.Num(); ++Index)
	{
		Rows[Index]->SetVolume(Volumes[Index]);
	}
}

void UAudioSettingsWidget::HandleRowChanged(EKbsAudioChannel Channel, float Volume)
{
	OnVolumeChanged.Broadcast(Channel, Volume);
}
