// Copyright Elmarath Studio 2025 All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "CommonButtonBase.h"
#include "CommonTextBlock.h"
#include "CommonLazyImage.h"
#include "Style/EasyCommonButtonStyle.h"
#include "EasyCommonButtonExtended.generated.h"

/**
 * Extended Common Button with additional features such as metadata storage, customizable text and image, and button click actions.
 */
UCLASS()
class EASYUSERINTERFACEMANAGEMENT_API UEasyCommonButtonExtended : public UCommonButtonBase
{
	GENERATED_BODY()

public:
	UEasyCommonButtonExtended();
	virtual void NativePreConstruct() override;
	virtual void NativeOnCurrentTextStyleChanged() override;

public:
	virtual void NativeOnClicked() override;
protected:
	virtual void NativeOnPressed() override;
	virtual void NativeOnReleased() override;
	virtual void NativeOnHovered() override;
	virtual void NativeOnUnhovered() override;
	virtual void NativeOnSelected(bool bBroadcast) override;
	virtual void NativeOnDeselected(bool bBroadcast) override;
	virtual void NativeOnDisabled() override;
	virtual void NativeOnEnabled() override;

public:
	/** Map to hold metadata objects (arbitrary data) associated with this button */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Meta Data", meta = (DisplayName = "Metadata"), Instanced)
	TMap<FName, TObjectPtr<UObject>> MetadataMap;
	
	/** Retrieves the metadata object associated with the given ID.
	 * @param MetadataID The ID of the metadata to retrieve.
	 * @return The metadata object associated with the given ID, or nullptr if not found.
	 */
	UFUNCTION(BlueprintPure, Category = "Metadata")
	UObject* GetMetadataWithID(FName MetadataID) const;
	/**
	 * Sets the metadata object for the given ID.
	 * @param MetadataID The ID of the metadata to set.
	 * @param MetadataObject The metadata object to associate with the given ID.
	 */
	UFUNCTION(BlueprintCallable, Category = "Metadata")
	void SetMetadataWithID(FName MetadataID, UObject* MetadataObject);
	/**
	 * Removes the metadata object associated with the given ID.
	 * @param MetadataID The ID of the metadata to remove.
	 */
	UFUNCTION(BlueprintCallable, Category = "Metadata")
	void RemoveMetadataWithID(FName MetadataID);
	
public:
	/** Actions To Execute when this button is clicked, this instance objects could be created in Blueprints to further enhance modularity*/
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Button", Instanced, meta = (DisplayName = "Button Click Action", ExposeOnSpawn))
	TObjectPtr<UCommonButtonClickActionBase> ButtonClickAction;

public:
	// Custom event for cancelled holds
	DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnHoldCancelled);
	UPROPERTY(BlueprintAssignable, Category = "Button")
	FOnHoldCancelled OnHoldCancelled;
	UFUNCTION(BlueprintImplementableEvent, Category = "Button", meta = (DisplayName = "On Hold Cancelled"))
	void OnHoldCancelled_BP();
	
protected:
	/**
	 * Plays the appropriate animation based on the button's state change. (Call parent if you want to keep the default animation behavior)
	 * Can be overriden for additional animations or custom behavior when states are added or removed. (hovered, unhovered etc.)
	 * @param UpdatedState The button state that was updated (added or removed).
	 * @param bHasRemovedTheState Indicates whether the state was removed (true) or added (false). This can be used to determine the direction of the animation (e.g., fade in when added, fade out when removed).
	 */
	UFUNCTION(BlueprintNativeEvent, Category = "Button|Animation")
	void PlayAnimationForState(EEasyCommonButtonStates UpdatedState, bool bHasRemovedTheState);
	/**
	 * Updates the animation progress for the given button state. This can be used to create custom animations that respond to the button's state changes.
	 * @param UpdatedState The button state that is being updated (added or removed).
	 * @param bHasRemovedTheState Indicates whether the state was removed (true) or added (false). This can be used to determine the direction of the animation (e.g., fade in when added, fade out when removed).
	 */
	UFUNCTION(BlueprintNativeEvent, Category = "Button|Animation")
	void UpdateStateAnimations(EEasyCommonButtonStates UpdatedState, bool bHasRemovedTheState);

	/** Which material an animation drives */
	enum class EAnimationTarget : uint8
	{
		Background,
		Text,
		Image,
	};

	/** Starts, or reverses, the animation of one state on one target */
	void QueueStateAnimation(EAnimationTarget Target, EEasyCommonButtonStates UpdatedState, const FEasyCommonButtonAutoAnimationData& AnimData, bool bFadeIn);
	/** Sets a parameter on the target's material; the value is recorded so it survives material resets */
	void SetAnimationParameter(EAnimationTarget Target, FName ParameterName, float Value);

	/**
	 * Whether the background (single material) animations run. The base class needs an Easy button style with
	 * "Single Material" and "Animate Material On State Change". Child classes that drive the material themselves can relax this.
	 */
	virtual bool ShouldAnimateBackgroundMaterial();

private:
	// Animation ticker system
	FTSTicker::FDelegateHandle TickDelegateHandle;
	bool bIsAnimationTicking = false;
	
	// The button's single material instance (made by CommonUI), for background animations
	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> CachedAnimationMaterial;

	// Last value written to each animated background parameter. CommonUI makes a new single material instance
	// whenever it builds the button styles (e.g. when the widget is built), and the new one gets these values.
	TMap<FName, float> BackgroundAnimationParameterValues;

	// The button style the state animations were last played for. When the style changes, the states the button
	// is already in (selected, hovered, disabled) are played again with the new style's animations.
	UPROPERTY(Transient)
	TObjectPtr<UClass> AnimatedStyleClass;

	// Set by NativeOnDisabled/NativeOnEnabled. CommonUI keeps its own flag private.
	bool bIsButtonDisabled = false;

	/** Calls UpdateStateAnimations (fade in) for every state the button is currently in */
	void ReplayActiveStateAnimations();

	// Dynamic instance of the text's font material, for text animations
	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> CachedTextAnimationMaterial;

	// Last value written to each animated text parameter. A text style change replaces the font material,
	// and a new dynamic instance gets these values so the text does not jump back to the material defaults.
	TMap<FName, float> TextAnimationParameterValues;

	// Dynamic instance of the image's brush material, for image animations
	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> CachedImageAnimationMaterial;

	// Last value written to each animated image parameter, for the same reason as the text ones:
	// reloading the display asset puts the original material back on the brush.
	TMap<FName, float> ImageAnimationParameterValues;

	/** The dynamic instance the target's animations write to, or nullptr if there is none yet */
	UMaterialInstanceDynamic* GetAnimationMaterial(EAnimationTarget Target) const;

	struct FActiveAnimation
	{
		EEasyCommonButtonStates State;
		EAnimationTarget Target;
		float CurrentTime;
		float Duration;
		bool bIsFadingIn; // true = fading in, false = fading out
		FName MaterialParameterName;

		FActiveAnimation()
			: State(ECB_State_Normal)
			, Target(EAnimationTarget::Background)
			, CurrentTime(0.0f)
			, Duration(0.0f)
			, bIsFadingIn(true)
			, MaterialParameterName(NAME_None)
		{}
	};

	TArray<FActiveAnimation> ActiveAnimations;

	bool CustomTick(float DeltaTime);
	void StartAnimationTicking();
	void StopAnimationTicking();
	void UpdateAnimationProgress(float DeltaTime);

	/**
	 * Follows the single material instance CommonUI puts on the button, and gives a new one the recorded values.
	 * @return The instance, or nullptr if background animation is off or the style has no single material.
	 */
	UMaterialInstanceDynamic* EnsureBackgroundAnimationMaterial();

	/**
	 * Makes the text use the dynamic instance of its current font material, creating it if the font material changed.
	 * Called after every text style change, because CommonTextBlock resets the font material from its style.
	 * @return The dynamic instance, or nullptr if text animation is off or the text has no font material.
	 */
	UMaterialInstanceDynamic* EnsureTextAnimationMaterial();

	/**
	 * Makes the image brush use the dynamic instance of its current material, creating it if the material changed.
	 * Called after every display asset change, because loading the asset puts the original material back on the brush.
	 * @return The dynamic instance, or nullptr if image animation is off or the brush is not a material (a plain texture).
	 */
	UMaterialInstanceDynamic* EnsureImageAnimationMaterial();
	
protected:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

public:
	/** Optional Text Block Widget to display button text */
	UPROPERTY(meta = (BindWidgetOptional), BlueprintReadWrite, Category = "Button")
	TObjectPtr<UCommonTextBlock> ButtonTextWidget;
	/** Optional Lazy Image Widget to display button image */
	UPROPERTY(meta = (BindWidgetOptional), BlueprintReadWrite, Category = "Button")
	TObjectPtr<UCommonLazyImage> ButtonImageWidget;
	/** The text to display on the button */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Button", meta=(ExposeOnSpawn))
	FText ButtonText;

	// should be a texture or a material
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Button", meta=(ExposeOnSpawn), meta = (AllowedClasses = "/Script/Engine.Texture2D,/Script/Engine.MaterialInterface"))
	TSoftObjectPtr<UObject> ButtonDisplayAsset;
	/** If true, the button will collapse itself when the content (text) is empty */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Button", meta=(ExposeOnSpawn))
	bool bCollapseSelfIfContentEmpty = false;
	/** If true, the button image will match the size of the asset by default */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Button", meta = (ExposeOnSpawn, InlineEditConditionToggle))
	bool bMatchImageSizeByDefault = false;
	/** Override size for the button image if not matching the asset size */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Button", meta = (ExposeOnSpawn, EditCondition = "!bMatchImageSizeByDefault"))
	FVector2D ImageSizeOverride;
	/** If true, the button will use the animations defined in its style (Easy Button Style) when its state changes (hovered, selected, disabled, etc.) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Button|Animation", meta = (ExposeOnSpawn))
	bool bAnimateUsingButtonStyle = true;
	
	/** Refreshes the button's text and image based on the current properties */
	UFUNCTION(BlueprintCallable, Category = "Button")
	void RefreshButton();
	/** Sets the button text to the specified value.
	 * @param InText The text to set on the button.
	 */
	UFUNCTION(BlueprintCallable, Category = "Button")
	void SetButtonText(const FText& InText);
	
	/**
	 * Sets the button image from a texture or material asset.
	 * @param InDisplayAsset The asset to use for the button image, can be a Texture2D or MaterialInterface.
	 * @param bMatchImageSize If true, the button image will match the size of the asset.
	 */
	UFUNCTION(BlueprintCallable, Category = "Button")
	void SetButtonImageBrushFromLazyDisplayAsset(const TSoftObjectPtr<UObject>& InDisplayAsset, bool bMatchImageSize = false);
	/**
	 * Sets the button image size override.
	 * @param InSize The size to set for the button image.
	 */
	UFUNCTION(BlueprintCallable, Category = "Button")
	void SetButtonImageSizeOverride(const FVector2D& InSize);
};
