// Copyright Elmarath Studio 2025 All Rights Reserved.


#include "EasyUserInterfaceManagement/EasyUserInterfaceManager.h"

#include "CommonInputSubsystem.h"
#include "CommonInputTypeEnum.h"
#include "EasyUserInterfaceManagement.h"
#include "Engine/AssetManager.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/LocalPlayer.h"
#include "Engine/StreamableManager.h"
#include "GameFramework/PlayerController.h"
#include "UObject/UObjectGlobals.h"
#include "ExtensionCommonUI/EasyUserInterfaceRootWidget.h"
#include "Input/CommonUIActionRouterBase.h"
#include "Framework/Application/SlateApplication.h"
#include "Framework/Application/NavigationConfig.h"

int32 UEasyUserInterfaceManager::InputSuspensions = 0;

UEasyUserInterfaceManager* UEasyUserInterfaceManager::Get(ULocalPlayer* LocalPlayer)
{
	if (!LocalPlayer)
	{
		UE_LOG(LogEasyUserInterfaceManagement, Error, TEXT("Invalid LocalPlayer provided to Get EasyUserInterfaceManager."));
		return nullptr;
	}

	if (UEasyUserInterfaceManager* ExistingManager = LocalPlayer->GetSubsystem<UEasyUserInterfaceManager>())
	{
		return ExistingManager;
	}

	// If we don't have an existing manager, create one
	return NewObject<UEasyUserInterfaceManager>(LocalPlayer);
}

void UEasyUserInterfaceManager::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	// This subsystem outlives level travel, so it has to let go of the root widget of the world being left itself.
	PreLoadMapHandle = FCoreUObjectDelegates::PreLoadMapWithContext.AddUObject(this, &UEasyUserInterfaceManager::HandlePreLoadMap);
}

void UEasyUserInterfaceManager::Deinitialize()
{
	FCoreUObjectDelegates::PreLoadMapWithContext.Remove(PreLoadMapHandle);
	PreLoadMapHandle.Reset();

	ClearRootWidget();

	Super::Deinitialize();
}

void UEasyUserInterfaceManager::HandlePreLoadMap(const FWorldContext& WorldContext, const FString& MapName)
{
	const ULocalPlayer* LocalPlayer = GetLocalPlayer();
	if (!LocalPlayer || WorldContext.OwningGameInstance != LocalPlayer->GetGameInstance())
	{
		// Another world context (for example another PIE instance) is travelling.
		return;
	}

	ClearRootWidget();
}

void UEasyUserInterfaceManager::ClearRootWidget()
{
	if (PendingRootWidgetHandle.IsValid())
	{
		PendingRootWidgetHandle->CancelHandle();
		PendingRootWidgetHandle.Reset();
	}

	if (RootWidget)
	{
		if (IsValid(RootWidget))
		{
			RootWidget->RemoveFromParent();
		}
		RootWidget = nullptr;
	}
}

void UEasyUserInterfaceManager::AddRootWidgetToViewport(TSoftClassPtr<UEasyUserInterfaceRootWidget> InRootWidget, int32 ZOrder, FEasySlateNavigationSettings InSlateNavigationSettings)
{
	if (!InRootWidget.ToSoftObjectPath().IsValid())
	{
		UE_LOG(LogEasyUserInterfaceManagement, Error, TEXT("Invalid root widget class provided."));
		return;
	}

	// A load for the root widget is already running, it will add the widget when it is done.
	if (PendingRootWidgetHandle.IsValid() && PendingRootWidgetHandle->IsLoadingInProgress())
	{
		UE_LOG(LogEasyUserInterfaceManagement, Verbose, TEXT("Root widget is already being loaded. Ignoring the new request."));
		return;
	}

	if (IsValid(RootWidget))
	{
		if (RootWidget->IsInViewport() && RootWidget->GetWorld() == GetWorld())
		{
			// Already live in the current world, nothing to do.
			UE_LOG(LogEasyUserInterfaceManagement, Verbose, TEXT("Root widget is already in the viewport. Nothing to add."));
			return;
		}

		// Left over from a previous world (level travel). Discard it and create a fresh one for this world.
		UE_LOG(LogEasyUserInterfaceManagement, Log, TEXT("Discarding the stale root widget before adding a new one."));
	}
	ClearRootWidget();

	FStreamableManager& Streamable = UAssetManager::GetStreamableManager();

	PendingRootWidgetHandle = Streamable.RequestAsyncLoad(
		InRootWidget.ToSoftObjectPath(),
		FStreamableDelegate::CreateWeakLambda(
			this,
			[this, InRootWidget, ZOrder, InSlateNavigationSettings]()
			{
				PendingRootWidgetHandle.Reset();

				// At this point, the asset is loaded; get the loaded class via the soft pointer.
				UClass* LoadedClass = InRootWidget.Get();
				if (!LoadedClass)
				{
					UE_LOG(LogEasyUserInterfaceManagement, Error, TEXT("Failed to load root widget class."));
					return;
				}

				if (IsValid(RootWidget))
				{
					// Another request finished first, keep that one.
					return;
				}

				APlayerController* OwningController = GetLocalPlayer() ? GetLocalPlayer()->GetPlayerController(GetWorld()) : nullptr;
				if (!OwningController)
				{
					UE_LOG(LogEasyUserInterfaceManagement, Warning, TEXT("No player controller in the current world yet. Root widget was not created."));
					return;
				}

				// Create the widget instance
				RootWidget = CreateWidget<UEasyUserInterfaceRootWidget>(OwningController, LoadedClass);
				RootWidget->AddToViewport(ZOrder);

				// The navigation config is applied every time a root widget is added, so it also survives level travel.
				SetSlateNavigationConfig(InSlateNavigationSettings);

				OnRootWidgetAddedToViewport.Broadcast(RootWidget);
			}
		)
	);

	if (!PendingRootWidgetHandle.IsValid())
	{
		UE_LOG(LogEasyUserInterfaceManagement, Error, TEXT("Failed to start async load for root widget class."));
	}
}

UEasyUserInterfaceRootWidget* UEasyUserInterfaceManager::GetRootWidget()
{
	return RootWidget;
}

bool UEasyUserInterfaceManager::PushWidgetToStackAsync(FGameplayTag LayerTag,
	TSoftClassPtr<UCommonActivatableWidget> InWidget, FOnWidgetUpdatedOnStack OnWidgetAdded,
	bool bSuspendInputUntilWidgetAdded)
{
	if (!RootWidget)
	{
		UE_LOG(LogEasyUserInterfaceManagement, Error, TEXT("Root widget is not registered. Cannot push widget to stack."));
		return false;
	}
	
	RootWidget->PushWidgetToStackAsync(LayerTag, InWidget, OnWidgetAdded, bSuspendInputUntilWidgetAdded);
	return true;
}

UCommonActivatableWidgetStack* UEasyUserInterfaceManager::GetWidgetStackFromRoot(FGameplayTag LayerTag) const
{
	if (!RootWidget)
	{
		UE_LOG(LogEasyUserInterfaceManagement, Error, TEXT("Root widget is not registered. Cannot get widget stack."));
		return nullptr;
	}

	if (UCommonActivatableWidgetStack* FoundStackPtr = RootWidget->GetWidgetStack(LayerTag))
	{
		return FoundStackPtr;
	}

	UE_LOG(LogEasyUserInterfaceManagement, Warning, TEXT("Widget stack not found for LayerTag: %s"), *LayerTag.ToString());
	return nullptr;
}

bool UEasyUserInterfaceManager::AddNotificationToPanel(
	FGameplayTag LayerTag,
	TSoftClassPtr<UEasyNotificationWidget> NotificationWidgetClass,
	const FEasyNotificationWidgetInfo& NotificationInfo,
	FOnNotificationAddedToPanel OnNotificationAdded)
{
	if (!RootWidget)
	{
		UE_LOG(LogEasyUserInterfaceManagement, Error, TEXT("Root widget is not registered. Cannot add notification to panel."));
		return false;
	}

	// Make a copy of the soft class pointer so we can resolve it inside the lambda
	TSoftClassPtr<UEasyNotificationWidget> ClassToLoad = NotificationWidgetClass;

	FStreamableManager& Streamable = UAssetManager::GetStreamableManager();
	Streamable.RequestAsyncLoad(
		ClassToLoad.ToSoftObjectPath(),
		FStreamableDelegate::CreateWeakLambda(this, [this, ClassToLoad, LayerTag, NotificationInfo, OnNotificationAdded]()
		{
			if (!IsValid(RootWidget))
			{
				UE_LOG(LogEasyUserInterfaceManagement, Error, TEXT("Root widget is not registered. Cannot add notification to panel."));
				return;
			}

			UClass* LoadedClass = ClassToLoad.Get(); // Loaded class now available

			if (IsValid(LoadedClass))
			{
				UEasyNotificationWidget* NotificationWidget = CreateWidget<UEasyNotificationWidget>(GetLocalPlayer()->GetPlayerController(GetWorld()), LoadedClass);
				RootWidget->AddNotificationWidgetToPanel(LayerTag, NotificationWidget, NotificationInfo);
				OnNotificationAdded.ExecuteIfBound(LayerTag, NotificationWidget);
				return;
			}
			else
			{
				UE_LOG(LogEasyUserInterfaceManagement, Warning, TEXT("Failed to load notification widget class for tag %s"), *LayerTag.ToString());
			}
		})
	);
	return true;
}

UEasyPromptQuestion* UEasyUserInterfaceManager::PushQuestionPromptToLayer(
	TSubclassOf<UEasyPromptQuestion> PromptWidgetClass, FGameplayTag StackLayer,
	const FPromptQuestionBodyInfo& InQuestionBodyInfo, FPromtResultEventDelegate OnPromptResult)
{
	if (!IsValid(PromptWidgetClass))
	{
		UE_LOG(LogEasyUserInterfaceManagement, Error, TEXT("Invalid PromptWidgetClass provided while pushing question prompt to layer."));
		return nullptr;
	}
	
	if (UEasyUserInterfaceRootWidget* CurrentRootWidget = GetRootWidget())
	{
		if (UCommonActivatableWidgetStack* Stack = CurrentRootWidget->GetWidgetStack(StackLayer))
		{
			if (IsValid(PromptWidgetClass))
			{
				UEasyPromptQuestion* PromptWidget = CreateWidget<UEasyPromptQuestion>(GetLocalPlayer()->GetPlayerController(GetWorld()), PromptWidgetClass);
				if (!PromptWidget)
				{
					UE_LOG(LogEasyUserInterfaceManagement, Error, TEXT("Failed to create PromptWidget of class %s"), *PromptWidgetClass->GetName());
					return nullptr;
				}
				PromptWidget->QuestionBodyInfo = InQuestionBodyInfo;
				PromptWidget->RefreshWidget();

				PromptWidget->OnPromptQuestionResult.Add(OnPromptResult);

				Stack->AddWidgetInstance(*PromptWidget);
				
				return PromptWidget;
			}
		}
	}

	UE_LOG(LogEasyUserInterfaceManagement, Error, TEXT("Failed to push question prompt to layer: %s. Stack or Root Widget not found."), *StackLayer.ToString());
	return nullptr;
}


void UEasyUserInterfaceManager::SetCommonInputMode(APlayerController* PlayerController, ECommonInputMode CommonInputMode, EMouseCaptureMode MouseCaptureMode, bool bHideMouse)
{
	check(PlayerController);

	const ULocalPlayer* LocalPlayer = PlayerController->GetLocalPlayer();
	if (!LocalPlayer)
	{
		UE_LOG(LogTemp, Error, TEXT("Cannot SetInputMode for non-local player [%s]"), *PlayerController->GetName());
		return;
	}

	UCommonUIActionRouterBase* ActionRouter = LocalPlayer->GetSubsystem<UCommonUIActionRouterBase>();
	if (!ActionRouter)
	{
		UE_LOG(LogTemp, Error, TEXT("CommonUIActionRouter is not available, cannot SetInputMode"));
		return;
	}

	FUIInputConfig InputConfig;
	if (CommonInputMode == ECommonInputMode::Game)
	{
		// Game mode means invisible mouse, permanently captured
		bool bHideCursorDuringViewportCapture = true;
		InputConfig = FUIInputConfig(CommonInputMode, EMouseCaptureMode::CapturePermanently, bHideCursorDuringViewportCapture);
	}
	else if (CommonInputMode == ECommonInputMode::All)
	{
		// Menu or All modes mean visible mouse, not permanently captured
		bool bHideCursorDuringViewportCapture = bHideMouse;
		InputConfig = FUIInputConfig(CommonInputMode, MouseCaptureMode, bHideCursorDuringViewportCapture);
	}
	else
	{
		// means we are in the MENU
		bool bHideCursorDuringViewportCapture = false;
		InputConfig = FUIInputConfig(CommonInputMode, EMouseCaptureMode::NoCapture, bHideCursorDuringViewportCapture);
	}

	ActionRouter->SetActiveUIInputConfig(InputConfig);
}

ECommonInputMode UEasyUserInterfaceManager::GetCurrentCommonInputMode(const APlayerController* PlayerController) const
{
	check(PlayerController);

	const ULocalPlayer* LocalPlayer = PlayerController->GetLocalPlayer();
	if (!LocalPlayer)
	{
		UE_LOG(LogTemp, Error, TEXT("Cannot GetInputMode for non-local player [%s]"), *PlayerController->GetName());
		return ECommonInputMode::All;
	}

	const UCommonUIActionRouterBase* ActionRouter = LocalPlayer->GetSubsystem<UCommonUIActionRouterBase>();
	if (!ActionRouter)
	{
		UE_LOG(LogTemp, Error, TEXT("CommonUIActionRouter is not available, cannot GetInputMode"));
		return ECommonInputMode::All;
	}

	return ActionRouter->GetActiveInputMode();
}

FName UEasyUserInterfaceManager::SuspendInputForPlayer(FName SuspendReason, bool bCreateUnuniqueToken)
{
	if (UCommonInputSubsystem* CommonInputSubsystem = UCommonInputSubsystem::Get(GetLocalPlayer()))
	{
		if (bCreateUnuniqueToken)
		{
			InputSuspensions++;
			SuspendReason.SetNumber(InputSuspensions);
		}
		
		FName SuspendToken = SuspendReason;
		SuspendToken.SetNumber(InputSuspensions);

		UE_LOG(LogEasyUserInterfaceManagement, Display, TEXT("Suspending input for player [%s] with reason [%s], total suspensions: %d"), *GetLocalPlayer()->GetName(), *SuspendReason.ToString(), InputSuspensions);
		
		CommonInputSubsystem->SetInputTypeFilter(ECommonInputType::MouseAndKeyboard, SuspendToken, true);
		CommonInputSubsystem->SetInputTypeFilter(ECommonInputType::Gamepad, SuspendToken, true);
		CommonInputSubsystem->SetInputTypeFilter(ECommonInputType::Touch, SuspendToken, true);

		return SuspendToken;
	}

	return NAME_None;
}


void UEasyUserInterfaceManager::ResumeInputForPlayer(FName SuspendToken)
{
	if (UCommonInputSubsystem* CommonInputSubsystem = UCommonInputSubsystem::Get(GetLocalPlayer()))
	{
		UE_LOG(LogEasyUserInterfaceManagement, Display, TEXT("Resuming input for player with token: %s"), *SuspendToken.ToString());
		
		CommonInputSubsystem->SetInputTypeFilter(ECommonInputType::MouseAndKeyboard, SuspendToken, false);
		CommonInputSubsystem->SetInputTypeFilter(ECommonInputType::Gamepad, SuspendToken, false);
		CommonInputSubsystem->SetInputTypeFilter(ECommonInputType::Touch, SuspendToken, false);
	}
}

void UEasyUserInterfaceManager::SetSlateNavigationConfig(const FEasySlateNavigationSettings& SlateNavigationSettings)
{
	if (!FSlateApplication::IsInitialized())
	{
		UE_LOG(LogEasyUserInterfaceManagement, Warning, TEXT("SetSlateNavigationConfig: Slate application is not initialized."));
		return;
	}

	TSharedRef<FNavigationConfig> Navigation = FSlateApplication::Get().GetNavigationConfig();
	Navigation->bTabNavigation                       = SlateNavigationSettings.bTabNavigation;
	Navigation->bKeyNavigation                       = SlateNavigationSettings.bKeyNavigation;
	Navigation->bAnalogNavigation                    = SlateNavigationSettings.bAnalogNavigation;
	Navigation->bIgnoreModifiersForNavigationActions = SlateNavigationSettings.bIgnoreModifiersForNavigationActions;
	Navigation->AnalogNavigationHorizontalThreshold  = SlateNavigationSettings.AnalogNavigationHorizontalThreshold;
	Navigation->AnalogNavigationVerticalThreshold    = SlateNavigationSettings.AnalogNavigationVerticalThreshold;
	Navigation->AnalogHorizontalKey                  = SlateNavigationSettings.AnalogHorizontalKey;
	Navigation->AnalogVerticalKey                    = SlateNavigationSettings.AnalogVerticalKey;
	Navigation->KeyEventRules                        = SlateNavigationSettings.KeyEventRules;
	Navigation->KeyActionRules                       = SlateNavigationSettings.KeyActionRules;
	FSlateApplication::Get().SetNavigationConfig(Navigation);
}

FEasySlateNavigationSettings UEasyUserInterfaceManager::GetSlateNavigationConfig() const
{
	FEasySlateNavigationSettings Settings;
	if (!FSlateApplication::IsInitialized())
	{
		UE_LOG(LogEasyUserInterfaceManagement, Warning, TEXT("GetSlateNavigationConfig: Slate application is not initialized. Returning default settings."));
		return Settings;
	}

	const TSharedRef<FNavigationConfig> Navigation = FSlateApplication::Get().GetNavigationConfig();
	Settings.bTabNavigation                       = Navigation->bTabNavigation;
	Settings.bKeyNavigation                       = Navigation->bKeyNavigation;
	Settings.bAnalogNavigation                    = Navigation->bAnalogNavigation;
	Settings.bIgnoreModifiersForNavigationActions = Navigation->bIgnoreModifiersForNavigationActions;
	Settings.AnalogNavigationHorizontalThreshold  = Navigation->AnalogNavigationHorizontalThreshold;
	Settings.AnalogNavigationVerticalThreshold    = Navigation->AnalogNavigationVerticalThreshold;
	Settings.AnalogHorizontalKey                  = Navigation->AnalogHorizontalKey;
	Settings.AnalogVerticalKey                    = Navigation->AnalogVerticalKey;
	Settings.KeyEventRules                        = Navigation->KeyEventRules;
	Settings.KeyActionRules                       = Navigation->KeyActionRules;
	return Settings;
}

void UEasyUserInterfaceManager::BindToWidgetAnimationHandle(FWidgetAnimationHandle AnimationHandle, FOnWidgetAnimationFinishedDelegate OnAnimationFinished)
{
	if (!AnimationHandle.GetAnimationState())
	{
		UE_LOG(LogEasyUserInterfaceManagement, Warning, TEXT("BindToWidgetAnimationHandle: AnimationState is invalid."));
		return;
	}

	AnimationHandle.GetAnimationState()->GetOnWidgetAnimationFinished().AddWeakLambda(this, [OnAnimationFinished](auto&&...)
	{
		(void)OnAnimationFinished.ExecuteIfBound();
	});
}

