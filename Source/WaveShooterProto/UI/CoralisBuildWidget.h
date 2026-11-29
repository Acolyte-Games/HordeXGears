// Copyright Acolyte Games. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Styling/CoreStyle.h"
#include "CoralisBuildWidget.generated.h"

/** Look and wording of the placeholder credits and build panel, and of the bars over pieces. Sizes are in HUD units. */
USTRUCT(BlueprintType)
struct WAVESHOOTERPROTO_API FCoralisBuildStyle
{
	GENERATED_BODY()

	/** Distance of the panel's lower right corner from the lower right corner of the screen. It grows upwards. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Layout")
	FVector2D Margin = FVector2D(40.0, 40.0);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Layout", meta = (ClampMin = "0"))
	float Padding = 12.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Layout", meta = (ClampMin = "0"))
	float Width = 450.f;

	/** How long a "+20" stays next to the credits. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Layout", meta = (ClampMin = "0", Units = "Seconds"))
	float GainTime = 1.5f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Colors")
	FLinearColor BackColor = FLinearColor(0.f, 0.f, 0.f, 0.55f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Colors")
	FLinearColor CreditsColor = FLinearColor(1.f, 0.78f, 0.2f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Colors")
	FLinearColor TextColor = FLinearColor(0.8f, 0.8f, 0.8f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Colors")
	FLinearColor SelectedColor = FLinearColor::White;

	/** Behind the selected piece's line. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Colors")
	FLinearColor SelectedBackColor = FLinearColor(1.f, 1.f, 1.f, 0.16f);

	/** A piece that can't be bought or built right now. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Colors")
	FLinearColor UnavailableColor = FLinearColor(0.35f, 0.35f, 0.35f);

	/** Why the preview is red. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Colors")
	FLinearColor ProblemColor = FLinearColor(1.f, 0.25f, 0.2f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Colors")
	FLinearColor GainColor = FLinearColor(0.4f, 1.f, 0.4f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Piece Bars", meta = (ClampMin = "1"))
	float BarWidth = 80.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Piece Bars", meta = (ClampMin = "1"))
	float BarHeight = 5.f;

	/** Bars of pieces farther from the camera than this are left out. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Piece Bars", meta = (ClampMin = "0", Units = "Centimeters"))
	float BarMaxDistance = 4000.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Piece Bars")
	FLinearColor BarBackColor = FLinearColor(0.f, 0.f, 0.f, 0.7f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Piece Bars")
	FLinearColor BarColor = FLinearColor(0.25f, 0.85f, 1.f);

	/** Bar colour below the low share of health. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Piece Bars")
	FLinearColor BarLowColor = FLinearColor(1.f, 0.35f, 0.15f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Piece Bars", meta = (ClampMin = "0", ClampMax = "1"))
	float BarLowShare = 0.35f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Text")
	FSlateFontInfo CreditsFont = FCoreStyle::GetDefaultFontStyle("Bold", 18);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Text")
	FSlateFontInfo Font = FCoreStyle::GetDefaultFontStyle("Regular", 13);

	/** {0} = credits. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Text")
	FText CreditsText = NSLOCTEXT("CoralisBuild", "Credits", "CREDITS {0}");

	/** {0} = credits gained. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Text")
	FText GainText = NSLOCTEXT("CoralisBuild", "Gain", "+{0}");

	/** {0} = menu number, {1} = name, {2} = cost, {3} = standing / limit. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Text")
	FText PieceText = NSLOCTEXT("CoralisBuild", "Piece", "{0}  {1}   {2}   {3}");

	/** Outside build mode, while building is possible. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Text")
	FText EnterHint = NSLOCTEXT("CoralisBuild", "EnterHint", "B / D-pad Up: build");

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Text")
	FText KeyboardHint = NSLOCTEXT("CoralisBuild", "KeyboardHint", "1-3 pick  Wheel turn  LMB build  RMB / B leave");

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Text")
	FText GamepadHint = NSLOCTEXT("CoralisBuild", "GamepadHint", "D-pad pick  LB RB turn  RT build  D-pad Up leave");

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Text|Reasons")
	FText WrongPhaseText = NSLOCTEXT("CoralisBuild", "WrongPhase", "Only between waves");

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Text|Reasons")
	FText NotEnoughCreditsText = NSLOCTEXT("CoralisBuild", "NotEnoughCredits", "Not enough credits");

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Text|Reasons")
	FText CapReachedText = NSLOCTEXT("CoralisBuild", "CapReached", "Limit reached");

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Text|Reasons")
	FText NoSurfaceText = NSLOCTEXT("CoralisBuild", "NoSurface", "No ground there");

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Text|Reasons")
	FText TooFarText = NSLOCTEXT("CoralisBuild", "TooFar", "Too far");

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Text|Reasons")
	FText OutsideAreaText = NSLOCTEXT("CoralisBuild", "OutsideArea", "Outside the build area");

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Text|Reasons")
	FText BadSurfaceText = NSLOCTEXT("CoralisBuild", "BadSurface", "Can't build on that surface");

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Text|Reasons")
	FText BlockedText = NSLOCTEXT("CoralisBuild", "Blocked", "Something is in the way");

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Text|Reasons")
	FText NotAvailableText = NSLOCTEXT("CoralisBuild", "NotAvailable", "Not right now");
};

/** One line of the build panel. */
struct FCoralisBuildLine
{
	FText Text;
	FLinearColor Color = FLinearColor::White;
	bool bHighlighted = false;
};

/** A health bar floating over a piece, by its middle point on screen. */
struct FCoralisPieceBar
{
	FVector2D Position = FVector2D::ZeroVector;
	float Share = 1.f;
};

/** Placeholder credits, build menu and piece health bars. Draws only; UCoralisBuildHUDComponent feeds it. */
UCLASS()
class WAVESHOOTERPROTO_API UCoralisBuildWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	UPROPERTY(Transient)
	FCoralisBuildStyle Style;

	FText Credits;
	/** Next to the credits; empty when there was no recent gain. */
	FText Gain;
	TArray<FCoralisBuildLine> Lines;
	TArray<FCoralisPieceBar> Bars;

protected:
	virtual int32 NativePaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry, const FSlateRect& MyCullingRect,
		FSlateWindowElementList& OutDrawElements, int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const override;
};
