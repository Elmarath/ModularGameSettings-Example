// Copyright Elmarath Studio 2025 All Rights Reserved.


#include "ExtensionCommonUI/Foundation/EasyCommonLazyImage.h"

void UEasyCommonLazyImage::SynchronizeProperties()
{
	Super::SynchronizeProperties();

	if (LazyTexture.ToSoftObjectPath().IsValid())
	{
		SetBrushFromLazyTexture(LazyTexture);
	}
}

