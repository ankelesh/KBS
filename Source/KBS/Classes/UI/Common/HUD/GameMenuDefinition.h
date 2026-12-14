#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "Audio/KbsAudioChannel.h"
#include "Misc/DataValidation.h"
#include "GameMenuDefinition.generated.h"

class UTacticalHudTheme;

// Texts of the game menu; the look lives in the referenced theme.
UCLASS(BlueprintType)
class KBS_API UGameMenuDefinition : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Theme")
	TObjectPtr<UTacticalHudTheme> Theme = nullptr;

	// Caption of the HUD button that opens the menu
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "HUD")
	FText MenuButtonCaption = NSLOCTEXT("GameMenu", "MenuButton", "Menu");

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Main Page")
	FText Title = NSLOCTEXT("GameMenu", "Title", "Menu");

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Main Page")
	FText ResumeCaption = NSLOCTEXT("GameMenu", "Resume", "Resume");

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Main Page")
	FText SettingsCaption = NSLOCTEXT("GameMenu", "Settings", "Settings");

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Main Page")
	FText ReturnCaption = NSLOCTEXT("GameMenu", "ReturnToPicker", "Return to team setup");

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Main Page")
	FText QuitCaption = NSLOCTEXT("GameMenu", "Quit", "Quit game");

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Settings Page")
	FText SettingsTitle = NSLOCTEXT("GameMenu", "SettingsTitle", "Settings");

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Settings Page")
	FText AudioSection = NSLOCTEXT("GameMenu", "Audio", "Audio");

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Settings Page")
	FText VideoSection = NSLOCTEXT("GameMenu", "Video", "Video");

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Settings Page")
	FText GameSection = NSLOCTEXT("GameMenu", "Game", "Game");

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Settings Page")
	FText BackCaption = NSLOCTEXT("GameMenu", "Back", "Back");

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Settings Page")
	TMap<EKbsAudioChannel, FText> ChannelCaptions = {
		{EKbsAudioChannel::Master, NSLOCTEXT("GameMenu", "ChannelMaster", "Master")},
		{EKbsAudioChannel::Music, NSLOCTEXT("GameMenu", "ChannelMusic", "Music")},
		{EKbsAudioChannel::Ambience, NSLOCTEXT("GameMenu", "ChannelAmbience", "Ambience")},
		{EKbsAudioChannel::Combat, NSLOCTEXT("GameMenu", "ChannelCombat", "Combat")},
		{EKbsAudioChannel::Foley, NSLOCTEXT("GameMenu", "ChannelFoley", "Footsteps and gear")},
		{EKbsAudioChannel::Voice, NSLOCTEXT("GameMenu", "ChannelVoice", "Voice")},
		{EKbsAudioChannel::UI, NSLOCTEXT("GameMenu", "ChannelUI", "Interface")}
	};

	const UTacticalHudTheme& GetTheme() const;
	const FText& GetChannelCaption(EKbsAudioChannel Channel) const { return ChannelCaptions.FindChecked(Channel); }

	virtual EDataValidationResult IsDataValid(FDataValidationContext& Context) const override;
};
