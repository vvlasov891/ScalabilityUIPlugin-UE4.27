#pragma once

#include "CoreMinimal.h"
#include "Modules/ModuleInterface.h"
#include "Modules/ModuleManager.h"

class IScalabilityUIPlugin : public IModuleInterface
{
public:
	static inline IScalabilityUIPlugin& Get()
	{
		return FModuleManager::LoadModuleChecked<IScalabilityUIPlugin>("ScalabilityUIPlugin");
	}

	static inline bool IsAvailable()
	{
		return FModuleManager::Get().IsModuleLoaded("ScalabilityUIPlugin");
	}
};
