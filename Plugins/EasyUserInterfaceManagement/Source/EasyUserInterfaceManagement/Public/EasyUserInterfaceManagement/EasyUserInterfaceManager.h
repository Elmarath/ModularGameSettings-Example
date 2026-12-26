// Copyright Elmarath Studio 2025 All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "CommonInputModeTypes.h"
#include "GameplayTagContainer.h"
#include "ExtensionCommonUI/EasyUserInterfaceRootWidget.h"
#include "ExtensionCommonUI/Notification/EasyNotificationWidget.h"
#include "ExtensionCommonUI/PromptQuestion/EasyPromptQuestion.h"
#include "Framework/Application/NavigationConfig.h"
#include "InputCoreTypes.h"
#include "Subsystems/LocalPlayerSubsystem.h"
#include "EasyUserInterfaceManager.generated.h"

struct FStreamableHandle;
struct FWorldContext;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnRootWidgetAddedToViewport, UEasyUserInterfaceRootWidget*, RootWidget);
DECLARE_DYNAMIC_DELEGATE_TwoParams(FOnNotificationAddedToPanel, FGameplayTag, LayerTag, UEasyNotificationWidget*, NotificationWidget);
DECLARE_DYNAMIC_DELEGATE(FOnWidgetAnimationFinishedDelegate);

DECLARE_DYNAMIC_DELEGATE_TwoParams(FPromtResultEventDelegate, UEasyPromptQuestion*, PromptWidget, EPromptQuestionResult, Result);

/**
 * Holds all configurable fields of FNavigationConfig, exposed to Blueprints so that
 * Slate navigation behaviour can be changed at runtime without touching C++.
 */
USTRUCT(BlueprintType)
struct FEasySlateNavigationSettings
{
	GENERATED_BODY()

	FEasySlateNavigationSettings()
	{
		bTabNavigation = true;
		bKeyNavigation = true;
		bAnalogNavigation = true;
		bIgnoreModifiersForNavigationActions = true;
		AnalogNavigationHorizontalThreshold = 0.50f;
		AnalogNavigationVerticalThreshold   = 0.50f;
		AnalogHorizontalKey = EKeys::Gamepad_LeftX;
		AnalogVerticalKey   = EKeys::Gamepad_LeftY;

		KeyEventRules.Emplace(EKeys::Left,               EUINavigation::Left);
		KeyEventRules.Emplace(EKeys::Gamepad_DPad_Left,  EUINavigation::Left);
		KeyEventRules.Emplace(EKeys::Right,              EUINavigation::Right);
		KeyEventRules.Emplace(EKeys::Gamepad_DPad_Right, EUINavigation::Right);
		KeyEventRules.Emplace(EKeys::Up,                 EUINavigation::Up);
		KeyEventRules.Emplace(EKeys::Gamepad_DPad_Up,    EUINavigation::Up);
		KeyEventRules.Emplace(EKeys::Down,               EUINavigation::Down);
		KeyEventRules.Emplace(EKeys::Gamepad_DPad_Down,  EUINavigation::Down);

		// By default, enter, space, and gamepad accept are all counted as accept
		KeyActionRules.Emplace(EKeys::Enter,    EUINavigationAction::Accept);
		KeyActionRules.Emplace(EKeys::SpaceBar, EUINavigationAction::Accept);
		KeyActionRules.Emplace(EKeys::Virtual_Gamepad_Accept.GetVirtualKey(), EUINavigationAction::Accept);

		// By default, escape and gamepad back count as leaving current scope
		KeyActionRules.Emplace(EKeys::Escape,  EUINavigationAction::Back);
		KeyActionRules.Emplace(EKeys::Virtual_Gamepad_Back.GetVirtualKey(), EUINavigationAction::Back);
	}

	/** Should the Tab key perform next and previous style navigation. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Navigation")
	bool bTabNavigation = true;

	/** Should we respect keys (arrow keys etc.) for navigation. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Navigation")
	bool bKeyNavigation = true;

	/** Should we respect the analog stick for navigation. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Navigation")
	bool bAnalogNavigation = true;

	/** If false, only unmodified keys will be processed for navigation actions. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Navigation")
	bool bIgnoreModifiersForNavigationActions = true;

	/** Horizontal analog threshold to trigger navigation. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Navigation|Analog")
	float AnalogNavigationHorizontalThreshold = 0.50f;

	/** Vertical analog threshold to trigger navigation. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Navigation|Analog")
	float AnalogNavigationVerticalThreshold = 0.50f;

	/** Which axis key controls horizontal navigation. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Navigation|Analog")
	FKey AnalogHorizontalKey = EKeys::Gamepad_LeftX;

	/** Which axis key controls vertical navigation. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Navigation|Analog")
	FKey AnalogVerticalKey = EKeys::Gamepad_LeftY;

	/** Maps keys to UI navigation directions (Left/Right/Up/Down). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Navigation|Keys")
	TMap<FKey, EUINavigation> KeyEventRules;

	/** Maps keys to UI navigation actions (Accept/Back). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Navigation|Keys")
	TMap<FKey, EUINavigationAction> KeyActionRules;
};

/**
 * Manager for the Easy User Interface system, responsible for managing root widgets and their stacks.
 */
UCLASS()
class EASYUSERINTERFACEMANAGEMENT_API UEasyUserInterfaceManager : public ULocalPlayerSubsystem
{
	GENERATED_BODY()
	
public:
	static UEasyUserInterfaceManager* Get(ULocalPlayer* LocalPlayer);

	//~ Begin USubsystem Interface
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;
	//~ End USubsystem Interface

public:
	/** Adds the specified root widget to the viewport.
	 * This manager lives as long as the local player, so it outlives level travel. If a root widget is already
	 * alive in the current world it is kept; a stale one (left over from a previous world) is discarded and replaced.
	 * @param InRootWidget The root widget class to be added to the viewport.
	 * @param ZOrder The Z-order for the widget in the viewport.
	 * @param InSlateNavigationSettings The slate navigation settings to be applied.
	 */
	UFUNCTION()
	void AddRootWidgetToViewport(TSoftClassPtr<UEasyUserInterfaceRootWidget> InRootWidget, int32 ZOrder = 0, FEasySlateNavigationSettings InSlateNavigationSettings = FEasySlateNavigationSettings());

public:
	/** Retrieves the current root widget.
	 * @return The current root widget.
	 */
	UFUNCTION(BlueprintPure, Category = "Easy User Interface Management")
	UEasyUserInterfaceRootWidget* GetRootWidget();

public:
	/** Event triggered when the root widget is added to the viewport. */
	UPROPERTY(BlueprintAssignable, Category = "Easy User Interface Management")
	FOnRootWidgetAddedToViewport OnRootWidgetAddedToViewport;

public:
	/**
	 * Pushes a widget to the specified stack while asynchronously loading it.
	 * If any widget is already being loaded for the specified LayerTag and has the same class, it will skip the request.
	 * @param LayerTag The tag representing the activatable widget stack.
	 * @param InWidget The widget soft class to be pushed onto the stack.
	 * @param OnWidgetAdded Delegate to call when a widget is added to the stack.
	 * @param bSuspendInputUntilWidgetAdded Whether to suspend input until the widget is added to the stack. To prevent unwanted input during the loading time, it's recommended to set this to true.
	 * @return True if the request to load and push the widget was initiated, false otherwise. (May fail if the root widget not yet registered or invalid class provided)
	 */
	UFUNCTION(BlueprintCallable, BlueprintCosmetic, Category = "Easy User Interface Management|Activatable Widget", meta = (Categories = "UI.Layer"))
	bool PushWidgetToStackAsync(FGameplayTag LayerTag, TSoftClassPtr<UCommonActivatableWidget> InWidget, FOnWidgetUpdatedOnStack OnWidgetAdded, bool bSuspendInputUntilWidgetAdded = true);

	/**
	 * Retrieves the widget stack associated with the specified layer tag.
	 * @param LayerTag The tag representing the activatable widget stack.
	 * @return The widget stack associated with the specified layer tag, or nullptr if not found.
	 */
	UFUNCTION(BlueprintPure, Category = "Easy User Interface Management|Activatable Widget", meta = (Categories = "UI.Layer"))
	UCommonActivatableWidgetStack* GetWidgetStackFromRoot(FGameplayTag LayerTag) const;

public:
	/**
	 * Adds a notification widget to the specified panel layer asynchronously.
	 * @param LayerTag The tag representing the notification panel layer.
	 * @param NotificationWidgetClass The class of the notification widget to be added.
	 * @param NotificationInfo The information to be displayed in the notification.
	 * @param OnNotificationAdded Delegate to call when the notification is added to the panel.
	 * @return True if the request to load and add the notification was initiated, false otherwise. (May fail if the root widget not yet registered or invalid class provided)
	 */
	UFUNCTION(BlueprintCallable, BlueprintCosmetic, Category = "Easy User Interface Management|Notification", meta = (Categories = "UI.NotificationType"))
	bool AddNotificationToPanel(FGameplayTag LayerTag, TSoftClassPtr<UEasyNotificationWidget> NotificationWidgetClass, const FEasyNotificationWidgetInfo& NotificationInfo, FOnNotificationAddedToPanel OnNotificationAdded);

public:
	/**
	 * Pushes a question prompt widget to the specified stack layer, in the root widget.
	 * @param PromptWidgetClass The class of the prompt question widget to be pushed.
	 * @param StackLayer The tag representing the activatable widget stack layer.
	 * @param InQuestionBodyInfo The information about the prompt question body.
	 * @param OnPromptResult Delegate to call when the prompt result is available.
	 * @return The created prompt question widget, or nullptr if the operation failed.
	 */
	UFUNCTION(BlueprintCallable, BlueprintCosmetic, Category = "Easy User Interface Management|Prompt Question", meta = (Categories = "UI.Layer"))
	UEasyPromptQuestion* PushQuestionPromptToLayer(TSubclassOf<UEasyPromptQuestion> PromptWidgetClass, FGameplayTag StackLayer, const FPromptQuestionBodyInfo& InQuestionBodyInfo, FPromtResultEventDelegate OnPromptResult);
	
public:
	/**
	 * Sets a common input mode for the specified player controller.
	 * @param PlayerController The player controller to set the input mode for.
	 * @param CommonInputMode The common input mode to be set.
	 * @param MouseCaptureMode The mouse capture mode to be set.
	 * @param bHideMouse Whether to hide the mouse cursor.
	 */
	UFUNCTION(BlueprintCallable, BlueprintCosmetic, Category = "Easy User Interface Management|Input")
	void SetCommonInputMode(APlayerController* PlayerController, ECommonInputMode CommonInputMode, EMouseCaptureMode MouseCaptureMode, bool bHideMouse);
	/**
	 * Retrieves the current common input mode for the specified player controller.
	 * @param PlayerController The player controller to get the input mode from.
	 * @return The current common input mode.
	 */
	UFUNCTION(BlueprintPure, Category = "Easy User Interface Management|Input")
	ECommonInputMode GetCurrentCommonInputMode(const APlayerController* PlayerController) const;
	
public:
	/**
	 * Suspends input for the player, returning a token that can be used to resume input later. They must match for input to be resumed.
	 * This is useful to prevent unwanted input during asynchronous loading of widgets, or during critical UI interactions where player input should be temporarily disabled.
	 * Without proper management of these tokens, there is a risk of input being permanently suspended if a token is lost or not properly handled.
	 * @param SuspendReason A name representing the reason for input suspension. If bCreateUnuniqueToken is true, a unique number will be appended to this name to ensure the token is unique. If false it will be used as token as is.
	 * @param bCreateUnuniqueToken Whether to create a unique token by appending a number to the SuspendReason. 
	 * @return A token that can be used to resume input later. If bCreateUnuniqueToken is true, the token will be the SuspendReason with a unique number appended. If false, the token will be the same as SuspendReason.
	 */
	UFUNCTION(BlueprintCallable, Category = "Easy User Interface Management")
	FName SuspendInputForPlayer(FName SuspendReason, bool bCreateUnuniqueToken = true);

	/**
	 * Resumes input for the player using the provided token. The token must match the one returned by SuspendInputForPlayer for input to be resumed.
	 * @param SuspendToken The token that was returned by SuspendInputForPlayer when input was suspended. This token is used to ensure that only the intended input suspension is resumed, preventing accidental resumption of input if multiple suspensions are in place.
	 */
	UFUNCTION(BlueprintCallable, BlueprintCosmetic, Category = "Easy User Interface Management")
	void ResumeInputForPlayer(FName SuspendToken);

public:
	/**
	 * Applies the given Slate navigation config at runtime.
	 * Allows enabling or disabling tab, analog, key navigation and tuning analog thresholds/keys from Blueprints.
	 * @param SlateNavigationSettings The navigation settings to apply.
	 */
	UFUNCTION(BlueprintCallable, BlueprintCosmetic, Category = "Easy User Interface Management|Navigation")
	void SetSlateNavigationConfig(const FEasySlateNavigationSettings& SlateNavigationSettings);

	/**
	 * Returns the current Slate navigation config as a Blueprint-friendly struct.
	 * Reads directly from the live FNavigationConfig registered with FSlateApplication.
	 * @return The current navigation settings.
	 */
	UFUNCTION(BlueprintPure, Category = "Easy User Interface Management|Navigation")
	FEasySlateNavigationSettings GetSlateNavigationConfig() const;
	
public:
	UFUNCTION(BlueprintCallable, Category = "Easy User Interface Management")
	void BindToWidgetAnimationHandle(FWidgetAnimationHandle AnimationHandle, FOnWidgetAnimationFinishedDelegate OnAnimationFinished);

private:
	static int32 InputSuspensions;

	/** Removes the root widget from the viewport and drops our reference, so the previous world can be garbage collected. */
	void ClearRootWidget();

	/** Called when a map starts loading (level travel). Discards the root widget that belongs to the world being left. */
	void HandlePreLoadMap(const FWorldContext& WorldContext, const FString& MapName);

	FDelegateHandle PreLoadMapHandle;

	/** In-flight async load of the root widget class, kept so it can be cancelled when travel starts. */
	TSharedPtr<FStreamableHandle> PendingRootWidgetHandle;

public:
	/**
	 * Globally accessible root widget managed by this User Interface Manager.
	 */
	UPROPERTY(Transient)
	TObjectPtr<UEasyUserInterfaceRootWidget> RootWidget;
};
