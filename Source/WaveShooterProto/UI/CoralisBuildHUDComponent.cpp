// Copyright Acolyte Games. All Rights Reserved.

#include "UI/CoralisBuildHUDComponent.h"

#include "Blueprint/WidgetLayoutLibrary.h"
#include "Building/CoralisBuildComponent.h"
#include "Building/CoralisBuildSettings.h"
#include "Building/CoralisBuildable.h"
#include "Building/CoralisBuildableData.h"
#include "Characters/CoralisCharacterBase.h"
#include "Combat/CoralisHealthComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"

UCoralisBuildHUDComponent::UCoralisBuildHUDComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	// After the camera has moved, so the bars stay on their pieces.
	PrimaryComponentTick.TickGroup = TG_PostUpdateWork;
}

TArray<FText> UCoralisBuildHUDComponent::GetShownLines() const
{
	TArray<FText> Shown;
	if (Widget)
	{
		Shown.Add(Widget->Credits);
		for (const FCoralisBuildLine& Line : Widget->Lines)
		{
			Shown.Add(Line.Text);
		}
	}
	return Shown;
}

const FText& UCoralisBuildHUDComponent::GetReasonText(ECoralisPlaceResult Result) const
{
	switch (Result)
	{
	case ECoralisPlaceResult::WrongPhase: return Style.WrongPhaseText;
	case ECoralisPlaceResult::NotEnoughCredits: return Style.NotEnoughCreditsText;
	case ECoralisPlaceResult::CapReached: return Style.CapReachedText;
	case ECoralisPlaceResult::NoSurface: return Style.NoSurfaceText;
	case ECoralisPlaceResult::TooFar: return Style.TooFarText;
	case ECoralisPlaceResult::OutsideArea: return Style.OutsideAreaText;
	case ECoralisPlaceResult::BadSurface: return Style.BadSurfaceText;
	case ECoralisPlaceResult::Blocked: return Style.BlockedText;
	default: return Style.NotAvailableText;
	}
}

void UCoralisBuildHUDComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	const ACoralisCharacterBase* Character = Cast<ACoralisCharacterBase>(GetOwner());
	APlayerController* PC = Character ? Cast<APlayerController>(Character->GetController()) : nullptr;
	if (!bShowBuildHUD || !PC || !PC->IsLocalController())
	{
		RemoveWidget();
		return;
	}
	if (!Manager.IsValid())
	{
		Manager = ACoralisBuildManager::Find(GetWorld());
	}
	if (!Manager.IsValid() || !PC->PlayerState)
	{
		RemoveWidget();
		return;
	}
	if (!Widget)
	{
		Widget = CreateWidget<UCoralisBuildWidget>(PC, UCoralisBuildWidget::StaticClass());
		if (!Widget)
		{
			return;
		}
		Widget->SetVisibility(ESlateVisibility::HitTestInvisible);
		Widget->AddToPlayerScreen(ZOrder);
	}
	Widget->Style = Style;
	FillPanel(*PC);
	FillBars(*PC);
}

void UCoralisBuildHUDComponent::FillPanel(APlayerController& PC)
{
	const APlayerState* Player = PC.PlayerState;
	const int32 Credits = Manager->GetCredits(Player);
	const double Now = GetWorld()->GetTimeSeconds();
	if (LastCredits != INDEX_NONE && Credits > LastCredits)
	{
		// Gains close together add up.
		RecentGain = (Now < GainEndTime ? RecentGain : 0) + Credits - LastCredits;
		GainEndTime = Now + Style.GainTime;
	}
	LastCredits = Credits;
	Widget->Credits = FText::Format(Style.CreditsText, FText::AsNumber(Credits));
	Widget->Gain = Now < GainEndTime ? FText::Format(Style.GainText, FText::AsNumber(RecentGain)) : FText::GetEmpty();

	Widget->Lines.Reset();
	const UCoralisBuildComponent* Build = GetOwner()->FindComponentByClass<UCoralisBuildComponent>();
	const UCoralisBuildSettings* Settings = Manager->BuildSettings;
	if (!Build || !Settings)
	{
		return;
	}
	if (!Build->IsBuilding())
	{
		if (Manager->IsBuildPhase())
		{
			Widget->Lines.Add({ Style.EnterHint, Style.TextColor, false });
		}
		return;
	}

	for (int32 Index = 0; Index < Settings->Pieces.Num(); ++Index)
	{
		const UCoralisBuildableData* Piece = Settings->Pieces[Index];
		if (!Piece)
		{
			continue;
		}
		const int32 Count = Manager->CountPieces(Piece, Player);
		const FText Standing = Piece->MaxCount > 0
			? FText::Format(NSLOCTEXT("CoralisBuild", "CountOfLimit", "{0}/{1}"), Count, Piece->MaxCount)
			: FText::AsNumber(Count);
		const bool bSelected = Index == Build->GetSelectedIndex();
		const bool bAvailable = Credits >= Piece->Cost && (Piece->MaxCount <= 0 || Count < Piece->MaxCount);
		Widget->Lines.Add({
			FText::Format(Style.PieceText, Index + 1, Piece->DisplayName, FText::AsNumber(Piece->Cost), Standing),
			bAvailable ? (bSelected ? Style.SelectedColor : Style.TextColor) : Style.UnavailableColor,
			bSelected });
	}

	// What is wrong with the preview, or else with the last request.
	ECoralisPlaceResult Problem = Build->GetPreviewResult();
	ECoralisPlaceResult Recent = ECoralisPlaceResult::Valid;
	if (Problem == ECoralisPlaceResult::Valid && Build->GetRecentResult(Recent))
	{
		Problem = Recent;
	}
	if (Problem != ECoralisPlaceResult::Valid)
	{
		Widget->Lines.Add({ GetReasonText(Problem), Style.ProblemColor, false });
	}
	Widget->Lines.Add({ Style.KeyboardHint, Style.TextColor, false });
	Widget->Lines.Add({ Style.GamepadHint, Style.TextColor, false });
}

void UCoralisBuildHUDComponent::FillBars(APlayerController& PC)
{
	Widget->Bars.Reset();
	FVector ViewLocation;
	FRotator ViewRotation;
	PC.GetPlayerViewPoint(ViewLocation, ViewRotation);
	for (TActorIterator<ACoralisBuildable> It(GetWorld()); It; ++It)
	{
		const ACoralisBuildable* Piece = *It;
		const UCoralisBuildableData* Data = Piece->GetData();
		if (Piece->IsGhost() || !Data || Data->HealthBar == ECoralisHealthBarMode::Never)
		{
			continue;
		}
		const UCoralisHealthComponent* Health = Piece->GetHealthComponent();
		// A piece that has just arrived on a client may not have its health yet.
		if (Health->GetHealth() <= 0.f
			|| (Data->HealthBar == ECoralisHealthBarMode::OnceDamaged && Health->GetHealth() >= Health->MaxHealth))
		{
			continue;
		}
		const FVector Above = Piece->GetActorLocation() + FVector(0.f, 0.f, Data->Size.Z + Data->HealthBarOffset);
		FVector2D Position;
		if (FVector::Dist(ViewLocation, Above) > Style.BarMaxDistance
			|| !UWidgetLayoutLibrary::ProjectWorldLocationToWidgetPosition(&PC, Above, Position, true))
		{
			continue;
		}
		Widget->Bars.Add({ Position, Health->GetHealth() / Health->MaxHealth });
	}
}

void UCoralisBuildHUDComponent::RemoveWidget()
{
	if (Widget)
	{
		Widget->RemoveFromParent();
		Widget = nullptr;
	}
}

void UCoralisBuildHUDComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	RemoveWidget();
	Super::EndPlay(EndPlayReason);
}
