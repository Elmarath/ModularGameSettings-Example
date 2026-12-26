// Copyright Elmarath Studio 2025 All Rights Reserved.

#include "ExtensionCommonUI/Foundation/EasyCommonToggleButton.h"

UEasyCommonToggleButton::UEasyCommonToggleButton()
{
	// A click turns the button On, and a click on an On button turns it Off
	bSelectable = true;
	bToggleable = true;
}

bool UEasyCommonToggleButton::IsOn() const
{
	return GetSelected();
}

void UEasyCommonToggleButton::SetIsOn(bool bOn, bool bGiveClickFeedback)
{
	SetIsSelected(bOn, bGiveClickFeedback);
}

void UEasyCommonToggleButton::ToggleOn()
{
	SetIsSelected(!GetSelected(), false);
}

void UEasyCommonToggleButton::NativeConstruct()
{
	Super::NativeConstruct();

	// Building the widget made a new material instance. Without a state change before this point, the material still
	// has its own default for the parameter, so write the first state now.
	if (!bToggleInitialized)
	{
		bToggleInitialized = true;
		bShownOn = false;
		SetAnimationParameter(EAnimationTarget::Background, ControlParameterParam, 0.0f);

		if (GetSelected())
		{
			if (bSnapInitialState)
			{
				bShownOn = true;
				SetAnimationParameter(EAnimationTarget::Background, ControlParameterParam, 1.0f);
			}
			else
			{
				UpdateStateAnimations(EEasyCommonButtonStates::ECB_State_Selected, false);
			}
		}
	}
}

void UEasyCommonToggleButton::NativeOnSelected(bool bBroadcast)
{
	Super::NativeOnSelected(bBroadcast);

	if (bBroadcast)
	{
		OnToggleChanged.Broadcast(true);
		OnToggleChanged_BP(true);
	}
}

void UEasyCommonToggleButton::NativeOnDeselected(bool bBroadcast)
{
	Super::NativeOnDeselected(bBroadcast);

	if (bBroadcast)
	{
		OnToggleChanged.Broadcast(false);
		OnToggleChanged_BP(false);
	}
}

bool UEasyCommonToggleButton::ShouldAnimateBackgroundMaterial()
{
	const UCommonButtonStyle* ButtonStyle = GetStyle();
	return ButtonStyle && ButtonStyle->bSingleMaterial;
}

void UEasyCommonToggleButton::PlayAnimationForState_Implementation(EEasyCommonButtonStates UpdatedState, bool bHasRemovedTheState)
{
	if (UpdatedState != EEasyCommonButtonStates::ECB_State_Selected)
	{
		Super::PlayAnimationForState_Implementation(UpdatedState, bHasRemovedTheState);
		return;
	}

	if (ControlParameterParam.IsNone() || !ShouldAnimateBackgroundMaterial())
	{
		return;
	}

	// The base class also plays the Selected state again when the style changes. Nothing to do if the material already shows it.
	const bool bTurnOn = !bHasRemovedTheState;
	if (bToggleInitialized && bShownOn == bTurnOn)
	{
		return;
	}

	const bool bSnap = (!bToggleInitialized && bSnapInitialState);
	const float Duration = bTurnOn ? OnDuration : OffDuration;
	bToggleInitialized = true;
	bShownOn = bTurnOn;

	if (bSnap || Duration <= 0.0f)
	{
		SetAnimationParameter(EAnimationTarget::Background, ControlParameterParam, bTurnOn ? 1.0f : 0.0f);
		return;
	}

	FEasyCommonButtonAutoAnimationData AnimData;
	AnimData.AnimationDuration = Duration;
	AnimData.MaterialParameterName = ControlParameterParam;
	QueueStateAnimation(EAnimationTarget::Background, UpdatedState, AnimData, bTurnOn);
}
