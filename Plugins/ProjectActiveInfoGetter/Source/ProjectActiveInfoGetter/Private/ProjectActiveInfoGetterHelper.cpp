// Copyright Elmarath Studio 2025


#include "ProjectActiveInfoGetterHelper.h"
#include "Engine/World.h"
#include "Engine/Engine.h"
#include "Misc/ConfigCacheIni.h"
#include "Engine/EngineTypes.h"

FProjectActiveAboutInfo UProjectActiveInfoGetterHelper::GetProjectActiveAboutInfo()
{
	FProjectActiveAboutInfo AboutInfo;
	
	GConfig->GetString(
		TEXT("/Script/EngineSettings.GeneralProjectSettings"),
		TEXT("Description"),
		AboutInfo.Description,
		GGameIni
	);
	GConfig->GetString(
		TEXT("/Script/EngineSettings.GeneralProjectSettings"),
		TEXT("ProjectID"),
		AboutInfo.ProjectID,
		GGameIni
	);
	GConfig->GetString(
		TEXT("/Script/EngineSettings.GeneralProjectSettings"),
		TEXT("ProjectName"),
		AboutInfo.ProjectName,
		GGameIni
	);
	GConfig->GetString(
		TEXT("/Script/EngineSettings.GeneralProjectSettings"),
		TEXT("ProjectVersion"),
		AboutInfo.ProjectVersion,
		GGameIni
	);
	return AboutInfo;
}

FProjectActivePublisherInfo UProjectActiveInfoGetterHelper::GetProjectActivePublisherInfo()
{
	FProjectActivePublisherInfo PublisherInfo;

	GConfig->GetString(
		TEXT("/Script/EngineSettings.GeneralProjectSettings"),
		TEXT("CompanyName"),
		PublisherInfo.CompanyName,
		GGameIni
	);
	GConfig->GetString(
		TEXT("/Script/EngineSettings.GeneralProjectSettings"),
		TEXT("CompanyDistinguishedName"),
		PublisherInfo.CompanyDistinguishedName,
		GGameIni
	);
	GConfig->GetString(
		TEXT("/Script/EngineSettings.GeneralProjectSettings"),
		TEXT("Homepage"),
		PublisherInfo.Homepage,
		GGameIni
	);
	GConfig->GetString(
		TEXT("/Script/EngineSettings.GeneralProjectSettings"),
		TEXT("SupportContact"),
		PublisherInfo.SupportContact,
		GGameIni
	);
	return PublisherInfo;
}

FProjectActiveLegalInfo UProjectActiveInfoGetterHelper::GetProjectActiveLegalInfo()
{
	FProjectActiveLegalInfo LegalInfo;

	GConfig->GetString(
		TEXT("/Script/EngineSettings.GeneralProjectSettings"),
		TEXT("CopyrightNotice"),
		LegalInfo.CopyrightNotice,
		GGameIni
	);
	GConfig->GetString(
		TEXT("/Script/EngineSettings.GeneralProjectSettings"),
		TEXT("LicensingTerms"),
		LegalInfo.LicensingTerms,
		GGameIni
	);
	GConfig->GetString(
		TEXT("/Script/EngineSettings.GeneralProjectSettings"),
		TEXT("PrivacyPolicy"),
		LegalInfo.PrivacyPolicy,
		GGameIni
	);
	return LegalInfo;
}

ProjectActivePlayMode UProjectActiveInfoGetterHelper::GetCurrentPlayMode(UObject* WorldContextObject)
{
	UWorld* World = GEngine->GetWorldFromContextObject(WorldContextObject, EGetWorldErrorMode::ReturnNull);

	if (!World)
	{
		return ProjectActivePlayMode::PAPM_Unknown;
	}

	TEnumAsByte<ProjectActivePlayMode> PlayMode = ProjectActivePlayMode::PAPM_Unknown;
	
	switch (World->WorldType)
	{
	case EWorldType::None:
		PlayMode = ProjectActivePlayMode::PAPM_None;
		break;
	case EWorldType::Game:
		PlayMode = ProjectActivePlayMode::PAPM_Game;
		break;
	case EWorldType::Editor:
		PlayMode = ProjectActivePlayMode::PAPM_Editor;
		break;
	case EWorldType::PIE:
		PlayMode = ProjectActivePlayMode::PAPM_PIE;
		break;
	case EWorldType::EditorPreview:
		PlayMode = ProjectActivePlayMode::PAPM_EditorPreview;
		break;
	case EWorldType::GamePreview:
		PlayMode = ProjectActivePlayMode::PAPM_GamePreview;
		break;
	case EWorldType::GameRPC:
		PlayMode = ProjectActivePlayMode::PAPM_GameRPC;
	case EWorldType::Inactive:
		PlayMode = ProjectActivePlayMode::PAPM_Inactive;
		break;
	default:
		PlayMode = ProjectActivePlayMode::PAPM_Unknown;
		break;
	}
	return PlayMode;
}
