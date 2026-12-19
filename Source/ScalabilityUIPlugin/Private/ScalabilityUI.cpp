/* #### 7. `Source/ScalabilityUIPlugin/Private/ScalabilityUI.cpp`
Модуль проверяет, что игра запущена не в режиме редактора (`!GIsEditor`), и при инициализации движка (`OnPostEngineInit`) открывает модальное/отдельное окно лаунчера перед входом в игру:
```cpp */
#include "ScalabilityUIPrivatePCH.h"
#include "ScalabilityUIPanel.h"
#include "Framework/Application/SlateApplication.h"
#include "Widgets/SWindow.h"
#include "Misc/CoreDelegates.h"

class FScalabilityUIPlugin : public IScalabilityUIPlugin
{
public:
	virtual void StartupModule() override
	{
		// Запускаем окно только в собранной игре или Standalone-режиме (не внутри редактора)
		if (!GIsEditor && !IsRunningDedicatedServer() && !IsRunningCommandlet())
		{
			FCoreDelegates::OnPostEngineInit.AddRaw(this, &FScalabilityUIPlugin::OnPostEngineInit);
		}
	}

	virtual void ShutdownModule() override
	{
		FCoreDelegates::OnPostEngineInit.RemoveAll(this);
	}

private:
	void OnPostEngineInit()
	{
		if (FSlateApplication::IsInitialized())
		{
			TSharedRef<SWindow> LauncherWindow = SNew(SWindow)
				.Title(FText::FromString(TEXT("Graphics Settings")))
				.ClientSize(FVector2D(480.0f, 430.0f))
				.SupportsMaximize(false)
				.SupportsMinimize(false)
				.SizingRule(ESizingRule::FixedSize);

			LauncherWindow->SetContent(
				SNew(SScalabilityUIPanel)
				.ParentWindow(LauncherWindow)
			);

			// Показываем модально, чтобы игра ждала нажатия "Play!" перед стартом
			FSlateApplication::Get().AddModalWindow(LauncherWindow, nullptr);
		}
	}
};

IMPLEMENT_MODULE(FScalabilityUIPlugin, ScalabilityUIPlugin)