#include "UI/Common/Widgets/FloatingTextWidget.h"
#include "Components/TextBlock.h"
#include "Framework/Application/SlateApplication.h"
#include "Fonts/FontMeasure.h"
#include "Rendering/SlateRenderer.h"

void UFloatingTextWidget::SetupText(const FText& Text, const FLinearColor& Color)
{
	TextBlock->SetText(Text);
	TextBlock->SetColorAndOpacity(FSlateColor(Color));
}

FVector2D UFloatingTextWidget::GetTextDesiredSize() const
{
	// Measured from the font directly: the Slate widget may not be prepassed yet when Init runs.
	const TSharedRef<FSlateFontMeasure> FontMeasure = FSlateApplication::Get().GetRenderer()->GetFontMeasureService();
	return FVector2D(FontMeasure->Measure(TextBlock->GetText(), TextBlock->GetFont()));
}

void UFloatingTextWidget::SetFadeColor(const FLinearColor& Color)
{
	TextBlock->SetColorAndOpacity(FSlateColor(Color));
}
