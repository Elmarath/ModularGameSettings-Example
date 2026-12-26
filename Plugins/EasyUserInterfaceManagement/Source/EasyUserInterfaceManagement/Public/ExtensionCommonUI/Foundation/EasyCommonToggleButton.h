// Copyright Elmarath Studio 2025 All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "EasyCommonButtonExtended.h"
#include "EasyCommonToggleButton.generated.h"

/**
 * Toggle button with an On and an Off state that only the button's material shows.
 * On is the CommonUI "Selected" state: a click toggles it, and the button's material (the style's Single Material Brush)
 * gets a scalar parameter ("Control Parameter Param") that fades 0 -> 1 when the button turns On and back to 0 when it turns Off.
 * There are no other visuals. The Selected entry of the style's animation maps is not used on this button, leave it empty.
 */
UCLASS()
class EASYUSERINTERFACEMANAGEMENT_API UEasyCommonToggleButton : public UEasyCommonButtonExtended
{
	GENERATED_BODY()

public:
	UEasyCommonToggleButton();

	DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnToggleChanged, bool, bIsOn);
	/** Called when the button turns On (true) or Off (false) */
	UPROPERTY(BlueprintAssignable, Category = "Toggle")
	FOnToggleChanged OnToggleChanged;

	/** Called when the button turns On (true) or Off (false), for Blueprint children of this class */
	UFUNCTION(BlueprintImplementableEvent, Category = "Toggle", meta = (DisplayName = "On Toggle Changed"))
	void OnToggleChanged_BP(bool bIsOn);

	/** @return True if the button is On */
	UFUNCTION(BlueprintPure, Category = "Toggle")
	bool IsOn() const;

	/**
	 * Turns the button On or Off.
	 * @param bOn The new state.
	 * @param bGiveClickFeedback If true, the click sound and feedback play.
	 */
	UFUNCTION(BlueprintCallable, Category = "Toggle")
	void SetIsOn(bool bOn, bool bGiveClickFeedback = false);

	/** Turns the button Off when it is On, and On when it is Off */
	UFUNCTION(BlueprintCallable, Category = "Toggle")
	void ToggleOn();

public:
	/** Name of the scalar parameter on the button's material (the style's Single Material Brush). 0 = Off, 1 = On. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Toggle", meta = (DisplayName = "Control Parameter Param"))
	FName ControlParameterParam;

	/** Seconds the parameter takes to go from 0 to 1 when the button turns On */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Toggle", meta = (UIMin = "0.0", ClampMin = "0.0", Units = "s"))
	float OnDuration = 0.25f;

	/** Seconds the parameter takes to go from 1 to 0 when the button turns Off */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Toggle", meta = (UIMin = "0.0", ClampMin = "0.0", Units = "s"))
	float OffDuration = 0.25f;

	/** If true, a button that starts On shows On right away. If false, it fades in when the widget is built. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Toggle")
	bool bSnapInitialState = true;

protected:
	virtual void NativeConstruct() override;
	virtual void NativeOnSelected(bool bBroadcast) override;
	virtual void NativeOnDeselected(bool bBroadcast) override;

	/** The Selected state is the toggle's own animation: it drives Control Parameter Param. Other states are left to the base class. */
	virtual void PlayAnimationForState_Implementation(EEasyCommonButtonStates UpdatedState, bool bHasRemovedTheState) override;

	/** The toggle drives the material itself, so any style with "Single Material" works, not only an Easy button style */
	virtual bool ShouldAnimateBackgroundMaterial() override;

private:
	// False until the button has shown its first state. The first state can snap instead of fading.
	bool bToggleInitialized = false;
	// The state the material was last told to show (true = On)
	bool bShownOn = false;
};
