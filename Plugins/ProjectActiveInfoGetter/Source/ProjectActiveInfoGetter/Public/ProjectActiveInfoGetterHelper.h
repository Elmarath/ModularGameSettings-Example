// Copyright Elmarath Studio 2025

#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "ProjectActiveInfoGetterHelper.generated.h"

USTRUCT(BlueprintType)
struct FProjectActiveAboutInfo
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Project Info")
	FString Description;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Project Info")
	FString ProjectID;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Project Info")
	FString ProjectName;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Project Info")
	FString ProjectVersion;

	FProjectActiveAboutInfo()
		: Description(TEXT("")),
		  ProjectID(TEXT("")),
		  ProjectName(TEXT("")),
		  ProjectVersion(TEXT(""))
	{
	}
};

USTRUCT(BlueprintType)
struct FProjectActivePublisherInfo
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Project Info")
	FString CompanyName;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Project Info")
	FString CompanyDistinguishedName;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Project Info")
	FString Homepage;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Project Info")
	FString SupportContact;

	FProjectActivePublisherInfo()
		: CompanyName(TEXT("")),
		  CompanyDistinguishedName(TEXT("")),
		  Homepage(TEXT("")),
		  SupportContact(TEXT(""))
	{
	}
};

USTRUCT(BlueprintType)
struct FProjectActiveLegalInfo
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Project Info")
	FString CopyrightNotice;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Project Info")
	FString LicensingTerms;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Project Info")
	FString PrivacyPolicy;

	FProjectActiveLegalInfo()
		: CopyrightNotice(TEXT("")),
		  LicensingTerms(TEXT("")),
		  PrivacyPolicy(TEXT(""))
	{
		
	}
};

UENUM(BlueprintType)
enum ProjectActivePlayMode
{
	/** An untyped world, in most cases this will be the vestigial worlds of streamed in sub-levels */
	PAPM_None UMETA(DisplayName = "None"),

	/** The game world */
	PAPM_Game UMETA(DisplayName = "Game"),

	/** A world being edited in the editor */
	PAPM_Editor UMETA(DisplayName = "Editor"),

	/** A Play In Editor world */
	PAPM_PIE UMETA(DisplayName = "Play In Editor"),

	/** A preview world for an editor tool */
	PAPM_EditorPreview UMETA(DisplayName = "Editor Preview"),

	/** A preview world for a game */
	PAPM_GamePreview UMETA(DisplayName = "Game Preview"),

	/** A minimal RPC world for a game */
	PAPM_GameRPC UMETA(DisplayName = "Game RPC"),

	/** An editor world that was loaded but not currently being edited in the level editor */
	PAPM_Inactive UMETA(DisplayName = "Inactive"),

	/** A unknown world type */
	PAPM_Unknown UMETA(DisplayName = "Unknown")
};

/**
 * 
 */
UCLASS()
class PROJECTACTIVEINFOGETTER_API UProjectActiveInfoGetterHelper : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintPure, Category = "Project Info")
	static FProjectActiveAboutInfo GetProjectActiveAboutInfo();

	UFUNCTION(BlueprintPure, Category = "Project Info")
	static FProjectActivePublisherInfo GetProjectActivePublisherInfo();

	UFUNCTION(BlueprintPure, Category = "Project Info")
	static FProjectActiveLegalInfo GetProjectActiveLegalInfo();

	UFUNCTION(BlueprintPure, Category = "Project Info", meta = (WorldContext = "WorldContextObject"))
	static ProjectActivePlayMode GetCurrentPlayMode(UObject* WorldContextObject);
	
};
