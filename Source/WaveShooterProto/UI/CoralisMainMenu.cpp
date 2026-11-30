// Copyright Acolyte Games. All Rights Reserved.

#include "UI/CoralisMainMenu.h"

#include "Blueprint/UserWidget.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"
#include "UI/CoralisMenuButtons.h"
#include "UI/CoralisMenuSettings.h"

ACoralisMainMenu::ACoralisMainMenu()
{
	bReplicates = false;
	PrimaryActorTick.bCanEverTick = true;
}

void ACoralisMainMenu::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	// The local player may not exist yet when the level begins.
	if (!Widget)
	{
		ShowMenu();
	}
}

void ACoralisMainMenu::ShowMenu()
{
	APlayerController* PC = GetWorld()->GetFirstPlayerController();
	if (!PC || !PC->IsLocalController() || !Settings || !Settings->MainMenuClass)
	{
		return;
	}
	Widget = CreateWidget<UUserWidget>(PC, Settings->MainMenuClass);
	if (!Widget)
	{
		return;
	}
	Widget->AddToViewport(Settings->MainMenuZOrder);

	UButton* PlayButton = CoralisMenu::TakeOverButton(*Widget, Settings->PlayButtonName);
	if (PlayButton)
	{
		PlayButton->OnClicked.AddDynamic(this, &ThisClass::Play);
	}
	if (UButton* QuitButton = CoralisMenu::TakeOverButton(*Widget, Settings->QuitButtonName))
	{
		QuitButton->OnClicked.AddDynamic(this, &ThisClass::Quit);
	}

	FInputModeUIOnly Mode;
	Mode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
	PC->SetInputMode(Mode);
	PC->SetShowMouseCursor(true);
	if (PlayButton)
	{
		PlayButton->SetUserFocus(PC);
	}
}

void ACoralisMainMenu::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (Widget)
	{
		Widget->RemoveFromParent();
		Widget = nullptr;
	}
	Super::EndPlay(EndPlayReason);
}

void ACoralisMainMenu::Play()
{
	if (!Settings || Settings->PlayLevel.IsNull())
	{
		UE_LOG(LogTemp, Warning, TEXT("%s: no play level set"), *GetName());
		return;
	}
	// The input mode outlives the level, so give it back before leaving.
	if (APlayerController* PC = GetWorld()->GetFirstPlayerController())
	{
		PC->SetInputMode(FInputModeGameOnly());
		PC->SetShowMouseCursor(false);
	}
	UGameplayStatics::OpenLevelBySoftObjectPtr(this, Settings->PlayLevel);
}

void ACoralisMainMenu::Quit()
{
	UKismetSystemLibrary::QuitGame(this, GetWorld()->GetFirstPlayerController(), EQuitPreference::Quit, false);
}

ACoralisMenuGameMode::ACoralisMenuGameMode()
{
	DefaultPawnClass = nullptr;
}
