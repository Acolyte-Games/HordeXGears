// Copyright Acolyte Games. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/Info.h"
#include "CoralisMainMenu.generated.h"

class UCoralisMenuSettings;
class UUserWidget;

/** Put one in a level to make it the main menu: shows the menu widget to the local player and runs its buttons. */
UCLASS(Blueprintable)
class WAVESHOOTERPROTO_API ACoralisMainMenu : public AInfo
{
	GENERATED_BODY()

public:
	ACoralisMainMenu();

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Coralis|Menu")
	TObjectPtr<UCoralisMenuSettings> Settings;

	UFUNCTION(BlueprintCallable, Category = "Coralis|Menu")
	void Play();

	UFUNCTION(BlueprintCallable, Category = "Coralis|Menu")
	void Quit();

	/** The menu on screen, if any. */
	UFUNCTION(BlueprintPure, Category = "Coralis|Menu")
	UUserWidget* GetMenuWidget() const { return Widget; }

	virtual void Tick(float DeltaSeconds) override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	void ShowMenu();

	UPROPERTY(Transient)
	TObjectPtr<UUserWidget> Widget;
};

/** For a level that is only a menu: the player gets no body. */
UCLASS()
class WAVESHOOTERPROTO_API ACoralisMenuGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	ACoralisMenuGameMode();
};
