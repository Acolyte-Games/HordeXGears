// Copyright Acolyte Games. All Rights Reserved.

#include "UI/CoralisPauseMenu.h"

#include "Blueprint/UserWidget.h"
#include "Characters/CoralisPlayerCharacter.h"
#include "Components/InputComponent.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/PlayerController.h"
#include "InputAction.h"
#include "InputMappingContext.h"
#include "Kismet/GameplayStatics.h"
#include "UI/CoralisMenuButtons.h"
#include "UI/CoralisMenuSettings.h"

ACoralisPauseMenu::ACoralisPauseMenu()
{
	// Every machine has its own from the level; nothing is sent.
	bReplicates = false;
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bTickEvenWhenPaused = true;
}

void ACoralisPauseMenu::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (!Player.IsValid())
	{
		SetUpInput();
	}
	if (bOpen)
	{
		UpdatePause();
	}
}

void ACoralisPauseMenu::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	CloseMenu();
	Super::EndPlay(EndPlayReason);
}

void ACoralisPauseMenu::SetUpInput()
{
	if (!Settings || !Settings->PauseAction || GetNetMode() == NM_DedicatedServer)
	{
		return;
	}
	APlayerController* PC = GetWorld()->GetFirstPlayerController();
	if (!PC || !PC->IsLocalController() || !PC->GetLocalPlayer())
	{
		return;
	}
	UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(PC->GetLocalPlayer());
	if (!Subsystem)
	{
		return;
	}
	if (Settings->PauseMappingContext)
	{
		Subsystem->AddMappingContext(Settings->PauseMappingContext, Settings->PauseMappingPriority);
	}
	// The actor's own input sits above the character's, so it keeps working over respawns and can block the rest.
	EnableInput(PC);
	if (UEnhancedInputComponent* Input = Cast<UEnhancedInputComponent>(InputComponent))
	{
		Input->bBlockInput = false;
		Input->BindAction(Settings->PauseAction, ETriggerEvent::Started, this, &ThisClass::ToggleMenu);
	}
	Player = PC;
}

void ACoralisPauseMenu::ToggleMenu()
{
	if (bOpen)
	{
		CloseMenu();
	}
	else
	{
		OpenMenu();
	}
}

void ACoralisPauseMenu::OpenMenu()
{
	APlayerController* PC = Player.Get();
	if (bOpen || !PC || !Settings || !Settings->PauseMenuClass)
	{
		return;
	}
	Widget = CreateWidget<UUserWidget>(PC, Settings->PauseMenuClass);
	if (!Widget)
	{
		return;
	}
	bOpen = true;
	ReleaseCharacter();
	if (InputComponent)
	{
		InputComponent->bBlockInput = true;
	}
	Widget->AddToViewport(Settings->PauseMenuZOrder);

	UButton* Continue = CoralisMenu::TakeOverButton(*Widget, Settings->ContinueButtonName);
	if (Continue)
	{
		Continue->OnClicked.AddDynamic(this, &ThisClass::CloseMenu);
	}
	if (UButton* MainMenu = CoralisMenu::TakeOverButton(*Widget, Settings->MainMenuButtonName))
	{
		MainMenu->OnClicked.AddDynamic(this, &ThisClass::GoToMainMenu);
	}

	// Game and UI, not UI only: the pause key has to reach the game to close the menu again.
	FInputModeGameAndUI Mode;
	Mode.SetHideCursorDuringCapture(false);
	Mode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
	PC->SetInputMode(Mode);
	PC->SetShowMouseCursor(true);
	if (Continue)
	{
		Continue->SetUserFocus(PC);
	}
	UpdatePause();
}

void ACoralisPauseMenu::CloseMenu()
{
	if (!bOpen)
	{
		return;
	}
	bOpen = false;
	SetPausedByMenu(false);
	if (Widget)
	{
		Widget->RemoveFromParent();
		Widget = nullptr;
	}
	if (InputComponent)
	{
		InputComponent->bBlockInput = false;
	}
	if (APlayerController* PC = Player.Get())
	{
		PC->SetInputMode(FInputModeGameOnly());
		PC->SetShowMouseCursor(false);
		PC->FlushPressedKeys();
	}
}

void ACoralisPauseMenu::GoToMainMenu()
{
	if (!Settings || Settings->MainMenuLevel.IsNull())
	{
		UE_LOG(LogTemp, Warning, TEXT("%s: no main menu level set"), *GetName());
		return;
	}
	CloseMenu();
	UGameplayStatics::OpenLevelBySoftObjectPtr(this, Settings->MainMenuLevel);
}

void ACoralisPauseMenu::UpdatePause()
{
	// Only the server has a game mode, so a client can never pause. Checked all the time the menu is open:
	// someone joining ends the pause.
	AGameModeBase* GameMode = GetWorld()->GetAuthGameMode();
	SetPausedByMenu(Settings && Settings->bPauseWhenAlone && GameMode && GameMode->GetNumPlayers() == 1);
}

void ACoralisPauseMenu::SetPausedByMenu(bool bPause)
{
	if (bPause != bPausedByMenu)
	{
		bPausedByMenu = bPause;
		UGameplayStatics::SetGamePaused(this, bPause);
	}
}

void ACoralisPauseMenu::ReleaseCharacter() const
{
	const APlayerController* PC = Player.Get();
	if (ACoralisPlayerCharacter* Character = PC ? Cast<ACoralisPlayerCharacter>(PC->GetPawn()) : nullptr)
	{
		Character->ReleaseHeldInput();
	}
}
