// Copyright Acolyte Games. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Info.h"
#include "CoralisPauseMenu.generated.h"

class APlayerController;
class UCoralisMenuSettings;
class UUserWidget;

/**
 * Put one in a level to give it a pause menu. Each machine runs its own for its own player; nothing is sent.
 * While the menu is open its player's character takes no input. The game only pauses for a player who is alone.
 */
UCLASS(Blueprintable)
class WAVESHOOTERPROTO_API ACoralisPauseMenu : public AInfo
{
	GENERATED_BODY()

public:
	ACoralisPauseMenu();

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Coralis|Menu")
	TObjectPtr<UCoralisMenuSettings> Settings;

	UFUNCTION(BlueprintPure, Category = "Coralis|Menu")
	bool IsMenuOpen() const { return bOpen; }

	UFUNCTION(BlueprintCallable, Category = "Coralis|Menu")
	void OpenMenu();

	UFUNCTION(BlueprintCallable, Category = "Coralis|Menu")
	void CloseMenu();

	UFUNCTION(BlueprintCallable, Category = "Coralis|Menu")
	void ToggleMenu();

	/** Leaves the game for the main menu level. A host that leaves ends the game for the others. */
	UFUNCTION(BlueprintCallable, Category = "Coralis|Menu")
	void GoToMainMenu();

	/** The menu on screen, if any. */
	UFUNCTION(BlueprintPure, Category = "Coralis|Menu")
	UUserWidget* GetMenuWidget() const { return Widget; }

	virtual void Tick(float DeltaSeconds) override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	/** Gives the local player the pause key, once there is a local player. */
	void SetUpInput();
	void UpdatePause();
	/** Pauses or resumes, but only a pause of our own. */
	void SetPausedByMenu(bool bPause);
	void ReleaseCharacter() const;

	UPROPERTY(Transient)
	TObjectPtr<UUserWidget> Widget;

	TWeakObjectPtr<APlayerController> Player;

	bool bOpen = false;
	bool bPausedByMenu = false;
};
