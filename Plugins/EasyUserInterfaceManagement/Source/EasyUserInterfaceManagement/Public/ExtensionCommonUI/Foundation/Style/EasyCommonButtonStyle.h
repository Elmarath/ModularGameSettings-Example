// Copyright Elmarath Studio 2025 All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "CommonButtonBase.h"
#include "EasyCommonButtonStyle.generated.h"

class UCommonButtonClickActionBase;
class UWidgetAnimation;

UENUM(BlueprintType)
enum EEasyCommonButtonStates
{
	ECB_State_Normal    UMETA(DisplayName = "Normal"),
	ECB_State_Hovered   UMETA(DisplayName = "Hovered"),
	ECB_State_Pressed   UMETA(DisplayName = "Pressed"),
	ECB_State_Selected  UMETA(DisplayName = "Selected"),
	ECB_State_Disabled  UMETA(DisplayName = "Disabled"),
};

USTRUCT(BlueprintType)
struct FEasyCommonButtonAutoAnimationData
{
	GENERATED_BODY()
public:
	/** Duration of the animation when transitioning to this state.*/
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Animation", meta = (UIMin = "0.0"))
	float AnimationDuration;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Animation")
	/** Name of the material parameter to animate for this state. Material is the "SingleMaterialBrush" on the style.*/
	FName MaterialParameterName ;
	
	FEasyCommonButtonAutoAnimationData()
	{
		AnimationDuration = 0.25f;
		MaterialParameterName = NAME_None;
	}
};


/**
 * Extended Common Button Style with additional animation features for state changes. Only used with "EasyCommonButtonExtended".
 */
UCLASS()
class EASYUSERINTERFACEMANAGEMENT_API UEasyCommonButtonStyle : public UCommonButtonStyle
{
	GENERATED_BODY()

public:
	/** Whether to animate material parameters on state changes.*/
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Easy Common Button Style|Animation", meta=(EditCondition="bSingleMaterial"))
	bool bAnimateMaterialOnStateChange = true;
	/** Animation data for each button state when animating material parameters on state changes.*/
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Easy Common Button Style|Animation", meta=(EditCondition="bSingleMaterial&&bAnimateMaterialOnStateChange", TitleProperty="{MaterialParameterName} over {AnimationDuration}s"))
	TMap<TEnumAsByte<EEasyCommonButtonStates>, FEasyCommonButtonAutoAnimationData> AutoAnimationPerState;

	/**
	 * Whether to animate scalar parameters of the button text's font material on state changes.
	 * The material is the Font Material of the current text style. The button gives the text a dynamic instance of it and
	 * keeps that instance across text style changes, which a UMG material track on a CommonTextBlock cannot do
	 * (CommonTextBlock reapplies its style's font on every property sync and drops the animated material).
	 * Needs "ButtonTextWidget" on the button. Does not need "Single Material".
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Easy Common Button Style|Text Animation")
	bool bAnimateTextMaterialOnStateChange = false;
	/** Animation data for each button state when animating the text's font material parameters. Each parameter goes 0 -> 1 when the state is added and back to 0 when it is removed. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Easy Common Button Style|Text Animation", meta=(EditCondition="bAnimateTextMaterialOnStateChange", TitleProperty="{MaterialParameterName} over {AnimationDuration}s"))
	TMap<TEnumAsByte<EEasyCommonButtonStates>, FEasyCommonButtonAutoAnimationData> TextAutoAnimationPerState;

	/**
	 * Whether to animate scalar parameters of the button image's material on state changes.
	 * Works when the image brush uses a material: a material "Button Display Asset", or a texture shown through the
	 * lazy image's "Material Texture Param Name". A plain texture has no material and is not animated.
	 * The button keeps its dynamic instance on the image across display asset reloads, which a UMG material track cannot do
	 * (the button reloads the display asset on state changes and that puts the original material back).
	 * Needs "ButtonImageWidget" on the button. Does not need "Single Material".
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Easy Common Button Style|Image Animation")
	bool bAnimateImageMaterialOnStateChange = false;
	/** Animation data for each button state when animating the image's material parameters. Each parameter goes 0 -> 1 when the state is added and back to 0 when it is removed. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Easy Common Button Style|Image Animation", meta=(EditCondition="bAnimateImageMaterialOnStateChange", TitleProperty="{MaterialParameterName} over {AnimationDuration}s"))
	TMap<TEnumAsByte<EEasyCommonButtonStates>, FEasyCommonButtonAutoAnimationData> ImageAutoAnimationPerState;
};
