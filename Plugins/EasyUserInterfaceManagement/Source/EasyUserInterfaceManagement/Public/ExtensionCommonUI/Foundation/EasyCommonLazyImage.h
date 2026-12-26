// Copyright Elmarath Studio 2025 All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "CommonLazyImage.h"
#include "EasyCommonLazyImage.generated.h"

/**
 * Common Lazy Image with additional features.
 */
UCLASS()
class EASYUSERINTERFACEMANAGEMENT_API UEasyCommonLazyImage : public UCommonLazyImage
{
	GENERATED_BODY()
	
public:
	/**
	 * This texture will be automatically set using "SetBrushFromLazyTexture" when the widget gets constructed.
	 * You can use the material approach and give a lazy texture to apply to that material automatically.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "EasyCommonLazyImage")
	TSoftObjectPtr<class UTexture2D> LazyTexture;
	
protected:
	virtual void SynchronizeProperties() override;
	
};
