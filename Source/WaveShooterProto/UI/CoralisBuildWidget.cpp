// Copyright Acolyte Games. All Rights Reserved.

#include "UI/CoralisBuildWidget.h"

#include "Rendering/DrawElements.h"

int32 UCoralisBuildWidget::NativePaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry, const FSlateRect& MyCullingRect,
	FSlateWindowElementList& OutDrawElements, int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const
{
	LayerId = Super::NativePaint(Args, AllottedGeometry, MyCullingRect, OutDrawElements, LayerId, InWidgetStyle, bParentEnabled) + 1;

	// Line height as a multiple of the font size.
	constexpr float LineSpacing = 1.8f;
	const FSlateBrush* White = FCoreStyle::Get().GetBrush("WhiteBrush");
	const FVector2D Screen = AllottedGeometry.GetLocalSize();

	auto DrawBox = [&](int32 Layer, const FVector2D& Position, const FVector2D& Size, const FLinearColor& Color)
	{
		FSlateDrawElement::MakeBox(OutDrawElements, Layer, AllottedGeometry.ToPaintGeometry(Size, FSlateLayoutTransform(Position)),
			White, ESlateDrawEffect::None, Color);
	};
	auto DrawText = [&](int32 Layer, const FVector2D& Position, const FText& Text, const FSlateFontInfo& Font, const FLinearColor& Color)
	{
		FSlateDrawElement::MakeText(OutDrawElements, Layer, AllottedGeometry.ToPaintGeometry(Screen, FSlateLayoutTransform(Position)),
			Text, Font, ESlateDrawEffect::None, Color);
	};

	for (const FCoralisPieceBar& Bar : Bars)
	{
		const FVector2D Size(Style.BarWidth, Style.BarHeight);
		const FVector2D Corner = Bar.Position - Size * 0.5;
		DrawBox(LayerId, Corner - FVector2D(1.0, 1.0), Size + FVector2D(2.0, 2.0), Style.BarBackColor);
		DrawBox(LayerId + 1, Corner, FVector2D(Size.X * FMath::Clamp(Bar.Share, 0.f, 1.f), Size.Y),
			Bar.Share <= Style.BarLowShare ? Style.BarLowColor : Style.BarColor);
	}

	const float CreditsHeight = Style.CreditsFont.Size * LineSpacing;
	const float LineHeight = Style.Font.Size * LineSpacing;
	const FVector2D PanelSize(Style.Width, CreditsHeight + Lines.Num() * LineHeight + Style.Padding * 2.f);
	const FVector2D PanelCorner = Screen - Style.Margin - PanelSize;
	DrawBox(LayerId, PanelCorner, PanelSize, Style.BackColor);

	FVector2D Position = PanelCorner + FVector2D(Style.Padding, Style.Padding);
	DrawText(LayerId + 2, Position, Credits, Style.CreditsFont, Style.CreditsColor);
	if (!Gain.IsEmpty())
	{
		// The gain sits in the right part of the credits line.
		DrawText(LayerId + 2, Position + FVector2D(Style.Width * 0.7, 0.0), Gain, Style.CreditsFont, Style.GainColor);
	}
	Position.Y += CreditsHeight;
	for (const FCoralisBuildLine& Line : Lines)
	{
		if (Line.bHighlighted)
		{
			DrawBox(LayerId + 1, FVector2D(PanelCorner.X, Position.Y), FVector2D(PanelSize.X, LineHeight), Style.SelectedBackColor);
		}
		DrawText(LayerId + 2, Position, Line.Text, Style.Font, Line.Color);
		Position.Y += LineHeight;
	}
	return LayerId + 2;
}
