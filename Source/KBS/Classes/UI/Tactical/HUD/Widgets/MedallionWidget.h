#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "UI/Common/Widgets/MedallionTypes.h"
#include "MedallionWidget.generated.h"

class UImage;
class UTextBlock;
class UWidget;
class UBattleEffectSlotSnapshot;
class UMaterialInstanceDynamic;

// Unit medallion: circular portrait with team frame and four corner sockets
// (act state, health, buff, debuff). Dumb view: hooks to nothing, panel calls ApplySetup on refresh.
// Empty sockets are collapsed. Layout (SizeBox/Overlay) lives in the Blueprint subclass.
UCLASS(Blueprintable)
class KBS_API UMedallionWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	// Must be called once before the first ApplySetup
	UFUNCTION(BlueprintCallable, Category = "Medallion")
	void Configure(const FMedallionStyle& NewStyle, const FActStateColors& NewActColors, const FEffectSlotStyle& BadgeStyle, const FMedallionConfig& NewConfig);

	// Swaps the corner sockets left/right (flow direction) and flips the portrait image; text is not flipped
	void SetMirrored(bool bMirrored);

	UFUNCTION(BlueprintCallable, Category = "Medallion")
	void ApplySetup(const FMedallionSetup& Setup);

protected:
	// Current look, supplied through SetStyle before the first ApplySetup
	UPROPERTY(Transient)
	FMedallionStyle Style;

	UPROPERTY(Transient)
	FActStateColors ActColors;

	UPROPERTY(Transient)
	FMedallionConfig Config;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidget))
	TObjectPtr<UImage> PortraitImage;

	// Porcelain plate behind the portrait, untinted
	UPROPERTY(BlueprintReadOnly, meta = (BindWidget))
	TObjectPtr<UImage> FrameImage;

	// Team-coloured ring over the portrait edge, below the sockets
	UPROPERTY(BlueprintReadOnly, meta = (BindWidget))
	TObjectPtr<UImage> PortraitRing;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidget))
	TObjectPtr<UImage> ActBackground;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidget))
	TObjectPtr<UImage> ActGlyph;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidget))
	TObjectPtr<UTextBlock> FlankDelayText;

	// Names the counter while ActGlyph shows another state
	UPROPERTY(BlueprintReadOnly, meta = (BindWidget))
	TObjectPtr<UImage> FlankGlyph;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidget))
	TObjectPtr<UImage> HealthBackground;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidget))
	TObjectPtr<UTextBlock> CurrentHealthText;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidget))
	TObjectPtr<UTextBlock> MaxHealthText;

	// Whole socket widgets, collapsed when empty
	UPROPERTY(BlueprintReadOnly, meta = (BindWidget))
	TObjectPtr<UWidget> BuffSocket;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidget))
	TObjectPtr<UImage> BuffBackground;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidget))
	TObjectPtr<UBattleEffectSlotSnapshot> BuffBadge;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidget))
	TObjectPtr<UWidget> DebuffSocket;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidget))
	TObjectPtr<UImage> DebuffBackground;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidget))
	TObjectPtr<UBattleEffectSlotSnapshot> DebuffBadge;

private:
	void ApplyPortrait(const FMedallionSetup& Setup) const;
	void ApplyAct(const FMedallionSetup& Setup) const;
	void ApplyHealth(const FMedallionSetup& Setup) const;
	static void ApplyBadge(UWidget* Socket, UImage* Background, UBattleEffectSlotSnapshot* BadgeWidget,
		bool bPresent, const FEffectBadgeSetup& Badge, const FLinearColor& BackgroundColor);

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> PortraitMaterial;
};
