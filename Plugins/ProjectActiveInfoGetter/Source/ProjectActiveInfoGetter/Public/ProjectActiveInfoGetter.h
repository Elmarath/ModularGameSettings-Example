// Copyright Elmarath Studio 2025

#pragma once

#include "Modules/ModuleManager.h"

class FProjectActiveInfoGetterModule : public IModuleInterface
{
public:

	/** IModuleInterface implementation */
	virtual void StartupModule() override;
	virtual void ShutdownModule() override;
};
