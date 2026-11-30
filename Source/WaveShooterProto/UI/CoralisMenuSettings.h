// Copyright Acolyte Games. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "CoralisMenuSettings.generated.h"

class UInputAction;
class UInputMappingContext;
class UUserWidget;

/**
 * Which widgets are the main menu and the pause menu, and what their buttons do. The widgets need no code of their own:
 * their buttons are found by name, and what is set up here replaces whatever the widget itself does on a click.
 */
UCLASS(BlueprintType)
class WAVESHOOTERPROTO_API UCoralisMenuSettings : public UDataAsset
{
	GENERATED_BODY()

public:
	// --- Pause menu ---

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pause Menu")
	TSubclassOf<UUserWidget> PauseMenuClass;

	/** Opens and closes the pause menu. It needs Trigger When Paused, or it can't close the menu in a paused game. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pause Menu")
	TObjectPtr<UInputAction> PauseAction;

	/** The keys for the pause action. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pause Menu")
	TObjectPtr<UInputMappingContext> PauseMappingContext;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pause Menu")
	int32 PauseMappingPriority = 10;

	/** Name of the button that closes the menu. It also gets the keyboard and gamepad focus. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pause Menu")
	FName ContinueButtonName = TEXT("Btn_Continue");

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pause Menu")
	FName MainMenuButtonName = TEXT("Btn_MainMenu");

	/** Where the main menu button goes. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pause Menu")
	TSoftObjectPtr<UWorld> MainMenuLevel;

	/**
	 * The game really pauses while the menu of the only player is open. With more players it never pauses.
	 * Off = it never pauses.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pause Menu")
	bool bPauseWhenAlone = true;

	/** Drawn above everything with a lower number. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pause Menu")
	int32 PauseMenuZOrder = 100;

	// --- Main menu ---

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Main Menu")
	TSubclassOf<UUserWidget> MainMenuClass;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Main Menu")
	FName PlayButtonName = TEXT("Btn_Play");

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Main Menu")
	FName QuitButtonName = TEXT("Btn_Quit");

	/** Where the play button goes. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Main Menu")
	TSoftObjectPtr<UWorld> PlayLevel;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Main Menu")
	int32 MainMenuZOrder = 0;
};
