#include "GameMechanics/Units/Components/Config/UnitVisualDefinition.h"

EDataValidationResult UUnitVisualDefinition::IsDataValid(FDataValidationContext& Context) const
{
	EDataValidationResult Result = Super::IsDataValid(Context);

	const bool bCropInside = PortraitCenter.X - PortraitRadius >= 0.0 && PortraitCenter.X + PortraitRadius <= 1.0
		&& PortraitCenter.Y - PortraitRadius >= 0.0 && PortraitCenter.Y + PortraitRadius <= 1.0;
	if (!bCropInside)
	{
		Context.AddError(FText::Format(
			NSLOCTEXT("UnitVisualValidation", "PortraitCropOutside",
				"'{0}': portrait crop circle (center + radius) must lie inside the 0..1 texture space."),
			FText::FromString(GetName())));
		Result = EDataValidationResult::Invalid;
	}
	return Result;
}
