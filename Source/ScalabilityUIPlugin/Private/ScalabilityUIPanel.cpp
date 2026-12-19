#include "ScalabilityUIPanel.h"
#include "Widgets/SWindow.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SSlider.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SSpacer.h"
#include "Styling/CoreStyle.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/GameUserSettings.h"
#include "Interfaces/IPluginManager.h"
#include "IImageWrapper.h"
#include "IImageWrapperModule.h"
#include "Misc/FileHelper.h"

#define LOCTEXT_NAMESPACE "ScalabilityUIPanel"

void SScalabilityUIPanel::Construct(const FArguments& InArgs)
{
	ParentWindowPtr = InArgs._ParentWindow;

	// Загружаем текущие настройки качества
	if (GEngine && GEngine->GetGameUserSettings())
	{
		GEngine->GetGameUserSettings()->LoadSettings(true);
		QualityLevels = GEngine->GetGameUserSettings()->ScalabilityQuality;
	}
	else
	{
		QualityLevels = Scalability::GetQualityLevels();
	}

	// Вспомогательная лямбда для загрузки PNG из папки Resources плагина
	FString PluginBaseDir = IPluginManager::Get().FindPlugin(TEXT("ScalabilityUIPlugin"))->GetBaseDir();
	IImageWrapperModule& ImageWrapperModule = FModuleManager::LoadModuleChecked<IImageWrapperModule>(FName("ImageWrapper"));

	auto LoadPluginBrush = [&](const FString& RelativePath, ESlateBrushDrawType::Type DrawType, ESlateBrushTileType::Type TileType, FMargin Margin = FMargin(0.0f)) -> TSharedPtr<FSlateDynamicImageBrush>
	{
		FString FullPath = PluginBaseDir / RelativePath;
		TArray<uint8> RawFileData;
		if (FFileHelper::LoadFileToArray(RawFileData, *FullPath))
		{
			TSharedPtr<IImageWrapper> ImageWrapper = ImageWrapperModule.CreateImageWrapper(EImageFormat::PNG);
			if (ImageWrapper.IsValid() && ImageWrapper->SetCompressed(RawFileData.GetData(), RawFileData.Num()))
			{
				TArray<uint8> UncompressedBGRA;
				if (ImageWrapper->GetRaw(ERGBFormat::BGRA, 8, UncompressedBGRA))
				{
					TSharedPtr<FSlateDynamicImageBrush> NewBrush = FSlateDynamicImageBrush::CreateWithImageData(
						FName(*FullPath),
						FVector2D(ImageWrapper->GetWidth(), ImageWrapper->GetHeight()),
						UncompressedBGRA
					);
					if (NewBrush.IsValid())
					{
						NewBrush->DrawAs = DrawType;
						NewBrush->Tiling = TileType;
						NewBrush->Margin = Margin;
					}
					return NewBrush;
				}
			}
		}
		return nullptr;
	};

	// Загружаем баннер, повторяющийся фон и рамку
	BannerBrush = LoadPluginBrush(TEXT("Resources/Banner.png"), ESlateBrushDrawType::Image, ESlateBrushTileType::NoTile);
	BackgroundBrush = LoadPluginBrush(TEXT("Resources/WindowBackground.png"), ESlateBrushDrawType::Image, ESlateBrushTileType::Both);
	BorderBrush = LoadPluginBrush(TEXT("Resources/WindowBorder.png"), ESlateBrushDrawType::Border, ESlateBrushTileType::NoTile, FMargin(0.25f));

	FSlateFontInfo LabelFont = FCoreStyle::GetDefaultFontStyle("Bold", 10);
	FSlateFontInfo ButtonFont = FCoreStyle::GetDefaultFontStyle("Regular", 10);

	auto MakeCategoryRow = [&](const FText& Label, int32 CategoryIndex, bool bIsViewDistance = false) -> TSharedRef<SWidget>
	{
		const TCHAR* NamesStandard[4] = { TEXT("Low"), TEXT("Medium"), TEXT("High"), TEXT("Epic") };
		const TCHAR* NamesDistance[4] = { TEXT("Near"), TEXT("Medium"), TEXT("Far"), TEXT("Epic") };

		TSharedRef<SHorizontalBox> Row = SNew(SHorizontalBox)
			+ SHorizontalBox::Slot()
			.FillWidth(1.0f)
			.VAlign(VAlign_Center)
			[
				SNew(STextBlock)
				.Text(Label)
				.Font(LabelFont)
				.ColorAndOpacity(FLinearColor::White)
			];

		for (int32 Level = 0; Level < 4; ++Level)
		{
			FText BtnText = FText::FromString(bIsViewDistance ? NamesDistance[Level] : NamesStandard[Level]);
			Row->AddSlot()
				.AutoWidth()
				.Padding(2.0f, 1.0f)
				[
					SNew(SButton)
					.ButtonColorAndOpacity(this, &SScalabilityUIPanel::GetButtonColor, CategoryIndex, Level)
					.OnClicked(this, &SScalabilityUIPanel::OnQualitySettingClicked, CategoryIndex, Level)
					.ContentPadding(FMargin(8.0f, 2.0f))
					[
						SNew(STextBlock)
						.Text(BtnText)
						.Font(ButtonFont)
						.ColorAndOpacity(FLinearColor::White)
					]
				];
		}

		return SNew(SBorder)
			.BorderImage(FCoreStyle::Get().GetBrush("ToolPanel.GroupBorder"))
			.Padding(FMargin(6.0f, 2.0f))
			[
				Row
			];
	};

	ChildSlot
	[
		// Нижний слой: повторяющийся фон WindowBackground.png
		SNew(SBorder)
		.BorderImage(BackgroundBrush.IsValid() ? BackgroundBrush.Get() : FCoreStyle::Get().GetBrush("ToolPanel.GroupBorder"))
		.Padding(0.0f)
		[
			// Верхний слой: рамка WindowBorder.png по периметру окна
			SNew(SBorder)
			.BorderImage(BorderBrush.IsValid() ? BorderBrush.Get() : FCoreStyle::Get().GetBrush("NoBorder"))
			.Padding(8.0f)
			[
				SNew(SVerticalBox)

				// Верхний баннер
				+ SVerticalBox::Slot()
				.FillHeight(1.0f)
				.Padding(0.0f, 0.0f, 0.0f, 8.0f)
				[
					BannerBrush.IsValid()
					? StaticCastSharedRef<SWidget>(SNew(SImage).Image(BannerBrush.Get()))
					: StaticCastSharedRef<SWidget>(SNew(SSpacer))
				]

				// Общий пресет Quality
				+ SVerticalBox::Slot()
				.AutoHeight()
				.Padding(0.0f, 2.0f)
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot()
					.FillWidth(1.0f)
					.VAlign(VAlign_Center)
					[
						SNew(STextBlock)
						.Text(LOCTEXT("QualityLabel", "Quality"))
						.Font(LabelFont)
						.ColorAndOpacity(FLinearColor::White)
					]
					+ SHorizontalBox::Slot().AutoWidth().Padding(2.0f, 0.0f)
					[
						SNew(SButton).OnClicked(this, &SScalabilityUIPanel::OnOverallQualityClicked, 0)
						[ SNew(STextBlock).Text(LOCTEXT("Low", "Low")).Font(ButtonFont) ]
					]
					+ SHorizontalBox::Slot().AutoWidth().Padding(2.0f, 0.0f)
					[
						SNew(SButton).OnClicked(this, &SScalabilityUIPanel::OnOverallQualityClicked, 1)
						[ SNew(STextBlock).Text(LOCTEXT("Medium", "Medium")).Font(ButtonFont) ]
					]
					+ SHorizontalBox::Slot().AutoWidth().Padding(2.0f, 0.0f)
					[
						SNew(SButton).OnClicked(this, &SScalabilityUIPanel::OnOverallQualityClicked, 2)
						[ SNew(STextBlock).Text(LOCTEXT("High", "High")).Font(ButtonFont) ]
					]
					+ SHorizontalBox::Slot().AutoWidth().Padding(2.0f, 0.0f)
					[
						SNew(SButton).OnClicked(this, &SScalabilityUIPanel::OnOverallQualityClicked, 3)
						[ SNew(STextBlock).Text(LOCTEXT("Epic", "Epic")).Font(ButtonFont) ]
					]
				]

				// Ползунок Pixels Per DisplayPixel (ResolutionQuality)
				+ SVerticalBox::Slot()
				.AutoHeight()
				.Padding(0.0f, 6.0f, 0.0f, 4.0f)
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot()
					.FillWidth(1.0f)
					.VAlign(VAlign_Center)
					[
						SNew(STextBlock)
						.Text(LOCTEXT("ResScaleLabel", "Pixels Per DisplayPixel"))
						.Font(LabelFont)
						.ColorAndOpacity(FLinearColor::White)
					]
					+ SHorizontalBox::Slot()
					.AutoWidth()
					.VAlign(VAlign_Center)
					[
						SNew(SBox)
						.WidthOverride(180.0f)
						[
							SNew(SSlider)
							.MinValue(0.25f)
							.MaxValue(1.0f)
							.Value(this, &SScalabilityUIPanel::GetResolutionScale)
							.OnValueChanged(this, &SScalabilityUIPanel::OnResolutionScaleChanged)
						]
					]
					+ SHorizontalBox::Slot()
					.AutoWidth()
					.VAlign(VAlign_Center)
					.Padding(6.0f, 0.0f, 0.0f, 0.0f)
					[
						SNew(STextBlock)
						.Text(this, &SScalabilityUIPanel::GetResolutionScaleText)
						.Font(ButtonFont)
						.ColorAndOpacity(FLinearColor::White)
					]
				]

				// Отдельные категории настроек
				+ SVerticalBox::Slot().AutoHeight() [ MakeCategoryRow(LOCTEXT("AA", "Anti-Aliasing"), 0) ]
				+ SVerticalBox::Slot().AutoHeight() [ MakeCategoryRow(LOCTEXT("PP", "Post Processing"), 1) ]
				+ SVerticalBox::Slot().AutoHeight() [ MakeCategoryRow(LOCTEXT("Shadows", "Shadows"), 2) ]
				+ SVerticalBox::Slot().AutoHeight() [ MakeCategoryRow(LOCTEXT("Textures", "Textures"), 3) ]
				+ SVerticalBox::Slot().AutoHeight() [ MakeCategoryRow(LOCTEXT("Effects", "Effects"), 4) ]
				+ SVerticalBox::Slot().AutoHeight() [ MakeCategoryRow(LOCTEXT("ViewDist", "View Distance"), 5, true) ]

				// Нижние кнопки Play! и Quit
				+ SVerticalBox::Slot()
				.AutoHeight()
				.Padding(0.0f, 8.0f, 0.0f, 0.0f)
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot()
					.FillWidth(1.0f)
					[
						SNew(SSpacer)
					]
					+ SHorizontalBox::Slot()
					.AutoWidth()
					.Padding(4.0f, 0.0f)
					[
						SNew(SButton)
						.OnClicked(this, &SScalabilityUIPanel::OnPlayClicked)
						.ContentPadding(FMargin(12.0f, 4.0f))
						[
							SNew(STextBlock)
							.Text(LOCTEXT("PlayBtn", "Play!"))
							.Font(LabelFont)
						]
					]
					+ SHorizontalBox::Slot()
					.AutoWidth()
					.Padding(4.0f, 0.0f, 0.0f, 0.0f)
					[
						SNew(SButton)
						.OnClicked(this, &SScalabilityUIPanel::OnQuitClicked)
						.ContentPadding(FMargin(12.0f, 4.0f))
						[
							SNew(STextBlock)
							.Text(LOCTEXT("QuitBtn", "Quit"))
							.Font(LabelFont)
						]
					]
				]
			]
		]
	];
}

FReply SScalabilityUIPanel::OnOverallQualityClicked(int32 Level)
{
	float SavedRes = QualityLevels.ResolutionQuality;
	QualityLevels.SetFromSingleQualityLevel(Level);
	QualityLevels.ResolutionQuality = SavedRes;
	return FReply::Handled();
}

FReply SScalabilityUIPanel::OnQualitySettingClicked(int32 Category, int32 Level)
{
	switch (Category)
	{
	case 0: QualityLevels.AntiAliasingQuality = Level; break;
	case 1: QualityLevels.PostProcessQuality = Level; break;
	case 2: QualityLevels.ShadowQuality = Level; break;
	case 3: QualityLevels.TextureQuality = Level; break;
	case 4: QualityLevels.EffectsQuality = Level; break;
	case 5: QualityLevels.ViewDistanceQuality = Level; break;
	default: break;
	}
	return FReply::Handled();
}

FSlateColor SScalabilityUIPanel::GetButtonColor(int32 Category, int32 Level) const
{
	int32 CurrentVal = -1;
	switch (Category)
	{
	case 0: CurrentVal = QualityLevels.AntiAliasingQuality; break;
	case 1: CurrentVal = QualityLevels.PostProcessQuality; break;
	case 2: CurrentVal = QualityLevels.ShadowQuality; break;
	case 3: CurrentVal = QualityLevels.TextureQuality; break;
	case 4: CurrentVal = QualityLevels.EffectsQuality; break;
	case 5: CurrentVal = QualityLevels.ViewDistanceQuality; break;
	default: break;
	}

	if (CurrentVal == Level)
	{
		return FLinearColor(0.95f, 0.55f, 0.05f, 1.0f);
	}
	return FLinearColor(0.2f, 0.2f, 0.2f, 0.8f);
}

float SScalabilityUIPanel::GetResolutionScale() const
{
	return QualityLevels.ResolutionQuality / 100.0f;
}

void SScalabilityUIPanel::OnResolutionScaleChanged(float NewValue)
{
	QualityLevels.ResolutionQuality = NewValue * 100.0f;
}

FText SScalabilityUIPanel::GetResolutionScaleText() const
{
	return FText::FromString(FString::Printf(TEXT("%.1fx"), QualityLevels.ResolutionQuality / 100.0f));
}

void SScalabilityUIPanel::ApplyAndSaveSettings()
{
	if (GEngine && GEngine->GetGameUserSettings())
	{
		UGameUserSettings* Settings = GEngine->GetGameUserSettings();
		Settings->ScalabilityQuality = QualityLevels;
		Settings->ApplySettings(false);
		Settings->SaveSettings();
	}
	else
	{
		Scalability::SetQualityLevels(QualityLevels);
		Scalability::SaveState(GGameUserSettingsIni);
	}
}

FReply SScalabilityUIPanel::OnPlayClicked()
{
	ApplyAndSaveSettings();

	if (TSharedPtr<SWindow> Window = ParentWindowPtr.Pin())
	{
		Window->RequestDestroyWindow();
	}
	return FReply::Handled();
}
	
FReply SScalabilityUIPanel::OnQuitClicked()
{
	if (TSharedPtr<SWindow> Window = ParentWindowPtr.Pin())
	{
		Window->RequestDestroyWindow();
	}

	FPlatformMisc::RequestExit(false);
	return FReply::Handled();
}
