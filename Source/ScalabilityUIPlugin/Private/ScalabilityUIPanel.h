#pragma once

#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"
#include "Widgets/DeclarativeSyntaxSupport.h"
#include "Scalability.h"

class SWindow;

class SScalabilityUIPanel : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SScalabilityUIPanel) {}
		SLATE_ARGUMENT(TWeakPtr<SWindow>, ParentWindow)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

private:
	TWeakPtr<SWindow> ParentWindowPtr;
	Scalability::FQualityLevels QualityLevels;
	TSharedPtr<FSlateDynamicImageBrush> BannerBrush;
	TSharedPtr<FSlateDynamicImageBrush> BackgroundBrush;
	TSharedPtr<FSlateDynamicImageBrush> BorderBrush;


	// Общий пресет качества
	FReply OnOverallQualityClicked(int32 Level);

	// Отдельные настройки
	FReply OnQualitySettingClicked(int32 Category, int32 Level);
	FSlateColor GetButtonColor(int32 Category, int32 Level) const;

	// Масштаб разрешения (Pixels Per DisplayPixel)
	float GetResolutionScale() const;
	void OnResolutionScaleChanged(float NewValue);
	FText GetResolutionScaleText() const;

	// Кнопки Play и Quit
	FReply OnPlayClicked();
	FReply OnQuitClicked();

	void ApplyAndSaveSettings();
};
