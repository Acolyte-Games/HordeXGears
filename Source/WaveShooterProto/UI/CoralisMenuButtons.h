// Copyright Acolyte Games. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Components/Button.h"

namespace CoralisMenu
{
	/**
	 * The button of that name inside the widget, with the widget's own click logic removed so that only ours runs.
	 * Null, with a warning, when the widget has no such button.
	 */
	inline UButton* TakeOverButton(UUserWidget& Widget, FName Name)
	{
		UButton* Button = Cast<UButton>(Widget.GetWidgetFromName(Name));
		if (Button)
		{
			Button->OnClicked.Clear();
		}
		else
		{
			UE_LOG(LogTemp, Warning, TEXT("Menu: %s has no button '%s'"), *Widget.GetClass()->GetName(), *Name.ToString());
		}
		return Button;
	}
}
