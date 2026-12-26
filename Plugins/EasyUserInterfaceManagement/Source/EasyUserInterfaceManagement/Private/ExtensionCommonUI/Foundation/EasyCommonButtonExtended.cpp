// Copyright Elmarath Studio 2025 All Rights Reserved.

#include "ExtensionCommonUI/Foundation/EasyCommonButtonExtended.h"

#include "CommonActionWidget.h"
#include "ExtensionCommonUI/Foundation/ButtonActions/CommonButtonClickActionBase.h"
#include "Misc/CoreDelegates.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Components/Image.h"
#include "Styling/SlateBrush.h"
#include "CommonButtonBase.h"
#include "Engine/Engine.h"
#include "HAL/IConsoleManager.h"
#include "CommonTextBlock.h"
#include "UObject/UnrealType.h"

namespace
{
	/** Reads the style the text block really has. UCommonTextBlock::Style is private but reflected, so read it through its property. */
	TSubclassOf<UCommonTextStyle> GetTextBlockStyle(const UCommonTextBlock* TextBlock)
	{
		static const FClassProperty* StyleProperty = FindFProperty<FClassProperty>(UCommonTextBlock::StaticClass(), TEXT("Style"));
		return (TextBlock && StyleProperty) ? Cast<UClass>(StyleProperty->GetObjectPropertyValue_InContainer(TextBlock)) : nullptr;
	}
}

#if !UE_BUILD_SHIPPING
static TAutoConsoleVariable<bool> CVarDebugButtonAnimations(
	TEXT("EasyUI.Button.DebugAnimations"),
	false,
	TEXT("Shows every ticking button material animation on screen."),
	ECVF_Cheat);

// Same order as EEasyCommonButtonStates, which has no StaticEnum to take the names from
static const TCHAR* const DebugButtonStateNames[] = {
	TEXT("Normal"), TEXT("Hovered"), TEXT("Pressed"), TEXT("Selected"), TEXT("Disabled")
};
#endif

UEasyCommonButtonExtended::UEasyCommonButtonExtended()
{
	ButtonText = FText::FromString("Button Text");
	ButtonDisplayAsset = nullptr;
	ImageSizeOverride = FVector2D(32.0f, 32.0f);
}

void UEasyCommonButtonExtended::NativePreConstruct()
{
	Super::NativePreConstruct();

	RefreshButton();
}

void UEasyCommonButtonExtended::NativeOnCurrentTextStyleChanged()
{
	Super::NativeOnCurrentTextStyleChanged();

	// CommonUI calls this at the end of every button style update, including BuildStyles, which makes a new
	// single material instance with default values. Pick that instance up and give it the animated values.
	EnsureBackgroundAnimationMaterial();
	RefreshButton();

	// CommonUI also lands here after SetStyle. When the button style changed, play the new style's animations for the
	// states the button is already in. Otherwise a tab list button, which its button group selects before the tab list
	// gives it the tab style, never shows the Selected animation of that style.
	UClass* StyleClass = GetStyle() ? GetStyle()->GetClass() : nullptr;
	if (StyleClass != AnimatedStyleClass)
	{
		AnimatedStyleClass = StyleClass;
		ReplayActiveStateAnimations();
	}
}

void UEasyCommonButtonExtended::ReplayActiveStateAnimations()
{
	if (IsHovered())
	{
		UpdateStateAnimations(EEasyCommonButtonStates::ECB_State_Hovered, false);
	}
	if (GetSelected())
	{
		UpdateStateAnimations(EEasyCommonButtonStates::ECB_State_Selected, false);
	}
	if (bIsButtonDisabled)
	{
		UpdateStateAnimations(EEasyCommonButtonStates::ECB_State_Disabled, false);
	}
}

void UEasyCommonButtonExtended::NativeOnClicked()
{
	Super::NativeOnClicked();

	if (ButtonClickAction)
	{
		ButtonClickAction->ExecuteAction(this);
	}
}
UObject* UEasyCommonButtonExtended::GetMetadataWithID(FName MetadataID) const
{
	if (MetadataID.IsNone())
	{
		return nullptr;
	}

	if (MetadataMap.Contains(MetadataID))
	{
		return MetadataMap[MetadataID];
	}

	return nullptr;
}

void UEasyCommonButtonExtended::SetMetadataWithID(FName MetadataID, UObject* MetadataObject)
{
	if (MetadataID.IsNone())
	{
		return;
	}

	MetadataMap.Add(MetadataID, MetadataObject);
}

void UEasyCommonButtonExtended::RemoveMetadataWithID(FName MetadataID)
{
	if (MetadataID.IsNone())
	{
		return;
	}

	MetadataMap.Remove(MetadataID);
}

void UEasyCommonButtonExtended::NativeOnPressed()
{
	Super::NativeOnPressed();
	UpdateStateAnimations(EEasyCommonButtonStates::ECB_State_Pressed, false);
}

void UEasyCommonButtonExtended::NativeOnReleased()
{
	// Broadcast the hold-cancelled delegates/events first so Blueprints can react.
	OnHoldCancelled.Broadcast();
	OnHoldCancelled_BP();

	Super::NativeOnReleased();
	UpdateStateAnimations(EEasyCommonButtonStates::ECB_State_Pressed, true);
}

void UEasyCommonButtonExtended::NativeOnHovered()
{
	Super::NativeOnHovered();
	UpdateStateAnimations(EEasyCommonButtonStates::ECB_State_Hovered, false);
}

void UEasyCommonButtonExtended::NativeOnUnhovered()
{
	Super::NativeOnUnhovered();
	UpdateStateAnimations(EEasyCommonButtonStates::ECB_State_Hovered, true);
}

void UEasyCommonButtonExtended::NativeOnSelected(bool bBroadcast)
{
	Super::NativeOnSelected(bBroadcast);
	UpdateStateAnimations(EEasyCommonButtonStates::ECB_State_Selected, false);
}

void UEasyCommonButtonExtended::NativeOnDeselected(bool bBroadcast)
{
	Super::NativeOnDeselected(bBroadcast);
	UpdateStateAnimations(EEasyCommonButtonStates::ECB_State_Selected, true);
}

void UEasyCommonButtonExtended::NativeOnDisabled()
{
	bIsButtonDisabled = true;
	Super::NativeOnDisabled();
	UpdateStateAnimations(EEasyCommonButtonStates::ECB_State_Disabled, false);
}

void UEasyCommonButtonExtended::NativeOnEnabled()
{
	bIsButtonDisabled = false;
	Super::NativeOnEnabled();
	UpdateStateAnimations(EEasyCommonButtonStates::ECB_State_Disabled, true);
}

void UEasyCommonButtonExtended::NativeConstruct()
{
	Super::NativeConstruct();
	
	// Building the widget rebuilt the button styles and materials. Pick the new instances up and give them the
	// current animated values, so a button that is already selected (or hovered, disabled) keeps its look.
	EnsureBackgroundAnimationMaterial();
	EnsureTextAnimationMaterial();
	EnsureImageAnimationMaterial();
}

UMaterialInstanceDynamic* UEasyCommonButtonExtended::EnsureTextAnimationMaterial()
{
	const UEasyCommonButtonStyle* EasyStyle = Cast<UEasyCommonButtonStyle>(GetStyle());
	if (!ButtonTextWidget || !EasyStyle || !EasyStyle->bAnimateTextMaterialOnStateChange)
	{
		return nullptr;
	}

	UMaterialInterface* FontMaterial = Cast<UMaterialInterface>(ButtonTextWidget->GetFont().FontMaterial);
	if (!FontMaterial)
	{
		return nullptr;
	}

	// Already using our instance
	if (FontMaterial == CachedTextAnimationMaterial)
	{
		return CachedTextAnimationMaterial;
	}

	// The text style put its own material back. Keep our instance if it was made from that material,
	// otherwise make a new one and carry the animated values over, so the text does not jump.
	if (!CachedTextAnimationMaterial || CachedTextAnimationMaterial->Parent != FontMaterial)
	{
		CachedTextAnimationMaterial = UMaterialInstanceDynamic::Create(FontMaterial, this);
		if (!CachedTextAnimationMaterial)
		{
			return nullptr;
		}

		for (const TPair<FName, float>& Parameter : TextAnimationParameterValues)
		{
			CachedTextAnimationMaterial->SetScalarParameterValue(Parameter.Key, Parameter.Value);
		}
	}

	ButtonTextWidget->SetFontMaterial(CachedTextAnimationMaterial);
	return CachedTextAnimationMaterial;
}

UMaterialInstanceDynamic* UEasyCommonButtonExtended::EnsureImageAnimationMaterial()
{
	const UEasyCommonButtonStyle* EasyStyle = Cast<UEasyCommonButtonStyle>(GetStyle());
	if (!ButtonImageWidget || !EasyStyle || !EasyStyle->bAnimateImageMaterialOnStateChange)
	{
		return nullptr;
	}

	// A plain texture brush has no material to animate
	UMaterialInterface* BrushMaterial = Cast<UMaterialInterface>(ButtonImageWidget->GetBrush().GetResourceObject());
	if (!BrushMaterial)
	{
		return nullptr;
	}

	// Already using our instance
	if (BrushMaterial == CachedImageAnimationMaterial)
	{
		return CachedImageAnimationMaterial;
	}

	if (UMaterialInstanceDynamic* ExistingDynamic = Cast<UMaterialInstanceDynamic>(BrushMaterial))
	{
		// The brush already has a dynamic instance, for example the one the lazy image makes to put a texture into
		// "Material Texture Param Name". Animate that one, so the texture it holds stays.
		CachedImageAnimationMaterial = ExistingDynamic;
	}
	else
	{
		// The original material is back on the brush. Keep our instance if it was made from that material, otherwise make a new one.
		if (!CachedImageAnimationMaterial || CachedImageAnimationMaterial->Parent != BrushMaterial)
		{
			CachedImageAnimationMaterial = UMaterialInstanceDynamic::Create(BrushMaterial, this);
			if (!CachedImageAnimationMaterial)
			{
				return nullptr;
			}
		}

		// Only swaps the brush resource; unlike SetBrushFromMaterial, this keeps the lazy image's "Material Texture Param Name"
		ButtonImageWidget->SetBrushResourceObject(CachedImageAnimationMaterial);
	}

	// Carry the animated values over, so the image does not jump back to the material defaults
	for (const TPair<FName, float>& Parameter : ImageAnimationParameterValues)
	{
		CachedImageAnimationMaterial->SetScalarParameterValue(Parameter.Key, Parameter.Value);
	}

	return CachedImageAnimationMaterial;
}

UMaterialInstanceDynamic* UEasyCommonButtonExtended::GetAnimationMaterial(EAnimationTarget Target) const
{
	switch (Target)
	{
	case EAnimationTarget::Text:	return CachedTextAnimationMaterial;
	case EAnimationTarget::Image:	return CachedImageAnimationMaterial;
	default:						return CachedAnimationMaterial;
	}
}

void UEasyCommonButtonExtended::SetAnimationParameter(EAnimationTarget Target, FName ParameterName, float Value)
{
	if (ParameterName.IsNone())
	{
		return;
	}

	// Record every value: all three materials get replaced (style rebuild, text style change, display asset reload)
	// and the new instance needs them
	switch (Target)
	{
	case EAnimationTarget::Text:	TextAnimationParameterValues.Add(ParameterName, Value); break;
	case EAnimationTarget::Image:	ImageAnimationParameterValues.Add(ParameterName, Value); break;
	default:						BackgroundAnimationParameterValues.Add(ParameterName, Value); break;
	}

	if (UMaterialInstanceDynamic* Material = GetAnimationMaterial(Target))
	{
		Material->SetScalarParameterValue(ParameterName, Value);
	}
}

bool UEasyCommonButtonExtended::ShouldAnimateBackgroundMaterial()
{
	const UEasyCommonButtonStyle* EasyStyle = Cast<UEasyCommonButtonStyle>(GetStyle());
	return EasyStyle && EasyStyle->bSingleMaterial && EasyStyle->bAnimateMaterialOnStateChange;
}

UMaterialInstanceDynamic* UEasyCommonButtonExtended::EnsureBackgroundAnimationMaterial()
{
	if (!ShouldAnimateBackgroundMaterial())
	{
		return nullptr;
	}

	// CommonUI makes this instance from the style's Single Material Brush and puts it on every state brush.
	// It makes a new one each time the styles are built, so follow it instead of keeping the first one.
	UMaterialInstanceDynamic* StyleMaterial = GetSingleMaterialStyleMID();
	if (StyleMaterial && StyleMaterial != CachedAnimationMaterial)
	{
		for (const TPair<FName, float>& Parameter : BackgroundAnimationParameterValues)
		{
			StyleMaterial->SetScalarParameterValue(Parameter.Key, Parameter.Value);
		}
	}
	CachedAnimationMaterial = StyleMaterial;
	return CachedAnimationMaterial;
}

void UEasyCommonButtonExtended::NativeDestruct()
{
	StopAnimationTicking();

	// Finish the running fades, so a reused button is not left half way and can start them again
	for (const FActiveAnimation& Anim : ActiveAnimations)
	{
		SetAnimationParameter(Anim.Target, Anim.MaterialParameterName, Anim.bIsFadingIn ? 1.0f : 0.0f);
	}
	ActiveAnimations.Reset();

	Super::NativeDestruct();
}

void UEasyCommonButtonExtended::PlayAnimationForState_Implementation(EEasyCommonButtonStates UpdatedState, bool bHasRemovedTheState)
{
	// Check if it's an EasyCommonButtonStyle
	const UEasyCommonButtonStyle* EasyStyle = Cast<UEasyCommonButtonStyle>(GetStyle());
	if (!EasyStyle || !bAnimateUsingButtonStyle || !EasyStyle->bSingleMaterial)
	{
		return;
	}
	
	const bool bFadeIn = !bHasRemovedTheState;

	// Background: the single material brush
	if (EasyStyle->bSingleMaterial && EasyStyle->bAnimateMaterialOnStateChange)
	{
		if (const FEasyCommonButtonAutoAnimationData* AnimData = EasyStyle->AutoAnimationPerState.Find(UpdatedState))
		{
			QueueStateAnimation(EAnimationTarget::Background, UpdatedState, *AnimData, bFadeIn);
		}
	}

	// Text: the font material of the current text style
	if (EasyStyle->bAnimateTextMaterialOnStateChange)
	{
		if (const FEasyCommonButtonAutoAnimationData* AnimData = EasyStyle->TextAutoAnimationPerState.Find(UpdatedState))
		{
			QueueStateAnimation(EAnimationTarget::Text, UpdatedState, *AnimData, bFadeIn);
		}
	}

	// Image: the brush material of the button image
	if (EasyStyle->bAnimateImageMaterialOnStateChange)
	{
		if (const FEasyCommonButtonAutoAnimationData* AnimData = EasyStyle->ImageAutoAnimationPerState.Find(UpdatedState))
		{
			QueueStateAnimation(EAnimationTarget::Image, UpdatedState, *AnimData, bFadeIn);
		}
	}
}

void UEasyCommonButtonExtended::QueueStateAnimation(EAnimationTarget Target, EEasyCommonButtonStates UpdatedState,
	const FEasyCommonButtonAutoAnimationData& AnimData, bool bFadeIn)
{
	// Skip if duration is zero or parameter name is invalid
	if (AnimData.AnimationDuration <= 0.0f || AnimData.MaterialParameterName.IsNone())
	{
		return;
	}

	const bool bNewIsFadingIn = bFadeIn;

	// Check if we already have an animation for this state on this target
	FActiveAnimation* ExistingAnim = ActiveAnimations.FindByPredicate([UpdatedState, Target](const FActiveAnimation& Anim)
	{
		return Anim.State == UpdatedState && Anim.Target == Target;
	});

	if (ExistingAnim)
	{
		// If the animation direction is the same, do nothing (already animating in that direction)
		if (ExistingAnim->bIsFadingIn == bNewIsFadingIn)
		{
			return;
		}

		// Reverse the animation direction and adjust the time to continue from current progress
		// Calculate current progress (0 to 1)
		float CurrentProgress = FMath::Clamp(ExistingAnim->CurrentTime / ExistingAnim->Duration, 0.0f, 1.0f);
		
		// Flip the direction
		ExistingAnim->bIsFadingIn = bNewIsFadingIn;
		
		// Update duration if it changed
		ExistingAnim->Duration = AnimData.AnimationDuration;
		
		// Set the new time to continue from the opposite progress
		// If we were at 0.5 progress fading in, we should start at 0.5 progress fading out
		ExistingAnim->CurrentTime = (1.0f - CurrentProgress) * ExistingAnim->Duration;
	}
	else
	{
		// Create new animation starting from the beginning
		FActiveAnimation NewAnim;
		NewAnim.State = UpdatedState;
		NewAnim.Target = Target;
		NewAnim.CurrentTime = 0.0f;
		NewAnim.Duration = AnimData.AnimationDuration;
		NewAnim.bIsFadingIn = bNewIsFadingIn;
		NewAnim.MaterialParameterName = AnimData.MaterialParameterName;

		ActiveAnimations.Add(NewAnim);
	}

	// Start ticking if not already
	StartAnimationTicking();
}

void UEasyCommonButtonExtended::UpdateStateAnimations_Implementation(EEasyCommonButtonStates UpdatedState, bool bHasRemovedTheState)
{
	PlayAnimationForState(UpdatedState, bHasRemovedTheState);
}

bool UEasyCommonButtonExtended::CustomTick(float DeltaTime)
{
	// Validate widget is still valid
	if (!IsValid(this))
	{
		return false;
	}

	// If no animations are playing, stop ticking
	if (ActiveAnimations.Num() == 0)
	{
		StopAnimationTicking();
		return false;
	}

	// Update all active animations
	UpdateAnimationProgress(DeltaTime);
	
	// Continue ticking
	return true;
}

void UEasyCommonButtonExtended::StartAnimationTicking()
{
	if (bIsAnimationTicking)
	{
		return;
	}

	bIsAnimationTicking = true;
	
	TWeakObjectPtr<UEasyCommonButtonExtended> WeakThis(this);
	FTickerDelegate TickDelegate = FTickerDelegate::CreateLambda([WeakThis](float DeltaTime) -> bool
	{
		if (!WeakThis.IsValid())
		{
			return false;
		}
		return WeakThis->CustomTick(DeltaTime);
	});

	TickDelegateHandle = FTSTicker::GetCoreTicker().AddTicker(TickDelegate);
}

void UEasyCommonButtonExtended::StopAnimationTicking()
{
	if (!bIsAnimationTicking)
	{
		return;
	}

	bIsAnimationTicking = false;
	
	if (TickDelegateHandle.IsValid())
	{
		FTSTicker::GetCoreTicker().RemoveTicker(TickDelegateHandle);
		TickDelegateHandle.Reset();
	}
}

void UEasyCommonButtonExtended::UpdateAnimationProgress(float DeltaTime)
{
	// Get each target's material once per tick. For text and image this also puts our instance back if something
	// (a style change, a display asset reload, or a property sync in the designer) reset the material since the last tick.
	bool bHasBackgroundAnimation = false;
	bool bHasTextAnimation = false;
	bool bHasImageAnimation = false;
	for (const FActiveAnimation& Anim : ActiveAnimations)
	{
		switch (Anim.Target)
		{
		case EAnimationTarget::Text:	bHasTextAnimation = true; break;
		case EAnimationTarget::Image:	bHasImageAnimation = true; break;
		default:						bHasBackgroundAnimation = true; break;
		}
	}
	if (bHasBackgroundAnimation)
	{
		EnsureBackgroundAnimationMaterial();
	}
	if (bHasTextAnimation)
	{
		EnsureTextAnimationMaterial();
	}
	if (bHasImageAnimation)
	{
		EnsureImageAnimationMaterial();
	}

	// Process all animations
	for (int32 i = ActiveAnimations.Num() - 1; i >= 0; --i)
	{
		FActiveAnimation& Anim = ActiveAnimations[i];
#if !UE_BUILD_SHIPPING
		const TCHAR* TargetName = Anim.Target == EAnimationTarget::Text ? TEXT("Text") : Anim.Target == EAnimationTarget::Image ? TEXT("Image") : TEXT("Background");
#endif

		// No material for this target yet (e.g. the button was selected before it was built): keep running anyway.
		// SetAnimationParameter records the values, and the material gets them as soon as it exists.
#if !UE_BUILD_SHIPPING
		if (!GetAnimationMaterial(Anim.Target) && GEngine && CVarDebugButtonAnimations.GetValueOnGameThread())
		{
			GEngine->AddOnScreenDebugMessage(static_cast<uint64>(GetUniqueID()) << 8 | (0xFF - static_cast<uint8>(Anim.Target)), 1.0f, FColor::Yellow,
				FString::Printf(TEXT("%s: %s %s animation has no material yet, values are stored"),
					*GetName(), TargetName, DebugButtonStateNames[Anim.State]));
		}
#endif

		Anim.CurrentTime += DeltaTime;

		// Calculate progress (0 to 1)
		float Progress = FMath::Clamp(Anim.CurrentTime / Anim.Duration, 0.0f, 1.0f);
		
		// Apply easing (optional - using smooth step for now)
		Progress = FMath::SmoothStep(0.0f, 1.0f, Progress);

		// Calculate final value based on fade direction
		float ParameterValue = Anim.bIsFadingIn ? Progress : (1.0f - Progress);

		// Set material parameter
		SetAnimationParameter(Anim.Target, Anim.MaterialParameterName, ParameterValue);

#if !UE_BUILD_SHIPPING
		if (GEngine && CVarDebugButtonAnimations.GetValueOnGameThread())
		{
			// One line per button, target and state, so a running animation updates in place
			const uint64 MessageKey = static_cast<uint64>(GetUniqueID()) << 8 | static_cast<uint8>(Anim.Target) << 4 | static_cast<uint8>(Anim.State);
			GEngine->AddOnScreenDebugMessage(MessageKey, 1.0f, Anim.bIsFadingIn ? FColor::Green : FColor::Orange,
				FString::Printf(TEXT("%s | %s %s | %s | %.2f / %.2fs | %s = %.2f"),
					*GetName(),
					TargetName,
					DebugButtonStateNames[Anim.State],
					Anim.bIsFadingIn ? TEXT("in") : TEXT("out"),
					FMath::Min(Anim.CurrentTime, Anim.Duration),
					Anim.Duration,
					*Anim.MaterialParameterName.ToString(),
					ParameterValue));
		}
#endif

		// Remove animation if complete
		if (Progress >= 1.0f)
		{
			ActiveAnimations.RemoveAt(i);
		}
	}
}

void UEasyCommonButtonExtended::RefreshButton()
{
	SetButtonText(ButtonText);
	SetButtonImageBrushFromLazyDisplayAsset(ButtonDisplayAsset, bMatchImageSizeByDefault);
}

void UEasyCommonButtonExtended::SetButtonText(const FText& InText)
{
	ButtonText = InText;
	if (ButtonTextWidget)
	{
		ButtonTextWidget->SetText(ButtonText);

		if (const TSubclassOf<UCommonTextStyle> TextStyle = GetCurrentTextStyleClass())
		{	
			// Only update the style if it differs from the one the text block really has.
			// Compare against the text block itself, not a cached copy: a cache can claim a style
			// the text block never got (e.g. a button that starts selected), and then the style is never applied.
			if (GetTextBlockStyle(ButtonTextWidget) != TextStyle)
			{
				ButtonTextWidget->SetStyle(TextStyle);
			}

			// The text style just put its own font material back, so give the text its dynamic instance again
			EnsureTextAnimationMaterial();
		}

		if (ButtonText.IsEmpty())
		{
			ButtonTextWidget->SetVisibility(ESlateVisibility::Collapsed);
		}
		else
		{
			ButtonTextWidget->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
		}
	}

	if (bCollapseSelfIfContentEmpty)
	{
		SetVisibility(ButtonText.IsEmpty() ? ESlateVisibility::Collapsed : ESlateVisibility::SelfHitTestInvisible);
	}
}

/** Whether the brush already draws this material, itself or through a dynamic instance made from it */
static bool IsBrushUsingMaterial(const UObject* BrushResource, const UMaterialInterface* Material)
{
	while (BrushResource && Material)
	{
		if (BrushResource == Material)
		{
			return true;
		}

		const UMaterialInstanceDynamic* Instance = Cast<UMaterialInstanceDynamic>(BrushResource);
		BrushResource = Instance ? Instance->Parent.Get() : nullptr;
	}

	return false;
}

void UEasyCommonButtonExtended::SetButtonImageBrushFromLazyDisplayAsset(const TSoftObjectPtr<UObject>& InDisplayAsset,
	bool bMatchImageSize)
{
	const bool bIsSameAsset = ButtonDisplayAsset == InDisplayAsset;
	ButtonDisplayAsset = InDisplayAsset;
	bMatchImageSizeByDefault = bMatchImageSize;
	if (ButtonImageWidget)
	{
		// This runs again on every hover and unhover (through RefreshButton)
		if (bIsSameAsset && ButtonDisplayAsset.IsNull())
		{
			// No asset on the button, so what was set on the image widget stays
			EnsureImageAnimationMaterial();

			if (!bMatchImageSizeByDefault)
			{
				ButtonImageWidget->SetDesiredSizeOverride(ImageSizeOverride);
			}

			// An image with nothing to draw would show as a white box
			if (!ButtonImageWidget->GetBrush().GetResourceObject())
			{
				ButtonImageWidget->SetVisibility(ESlateVisibility::Collapsed);
			}
			return;
		}

		// Setting the same material again would put the original back and lose what a widget animation set on it
		const UMaterialInterface* Material = Cast<UMaterialInterface>(ButtonDisplayAsset.Get());
		if (!bIsSameAsset || !IsBrushUsingMaterial(ButtonImageWidget->GetBrush().GetResourceObject(), Material))
		{
			ButtonImageWidget->SetBrushFromLazyDisplayAsset(ButtonDisplayAsset, bMatchImageSizeByDefault);
		}

		// An asset that is already loaded is set on the brush right away, putting its original material back,
		// so give the image its dynamic instance again. An asset still streaming is picked up by the animation tick.
		EnsureImageAnimationMaterial();

		if (!bMatchImageSizeByDefault)
		{
			ButtonImageWidget->SetDesiredSizeOverride(ImageSizeOverride);
		}

		if (ButtonDisplayAsset.IsNull())
		{
			ButtonImageWidget->SetVisibility(ESlateVisibility::Collapsed);
		}
		else
		{
			ButtonImageWidget->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
		}
	}
}

void UEasyCommonButtonExtended::SetButtonImageSizeOverride(const FVector2D& InSize)
{
	ImageSizeOverride = InSize;
	if (ButtonImageWidget && !bMatchImageSizeByDefault)
	{
		ButtonImageWidget->SetDesiredSizeOverride(ImageSizeOverride);
	}
}
