#pragma once
#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"
#include "Styling/SlateBrush.h"
#include "Styling/SlateTypes.h"
class ALanternController; class SBox; class SVerticalBox;
/** Every screen of the game, cut from paper and pressed from clay. */
class SHud : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SHud) {} SLATE_ARGUMENT(TWeakObjectPtr<ALanternController>, Owner) SLATE_END_ARGS()
	void Construct(const FArguments& A); void Rebuild(); TSharedPtr<SWidget> First() const { return Focus; } virtual bool SupportsKeyboardFocus() const override { return true; }
private:
	TWeakObjectPtr<ALanternController> C; TSharedPtr<SBox> Main; TSharedPtr<SWidget> Focus; TMap<FString, TSharedPtr<FSlateBrush>> Brushes; FButtonStyle Btn, Quiet, Row; FSliderStyle Sld;
	const FSlateBrush* Pic(const FString& Name, FVector2D Size, float Margin = 0, FLinearColor Tint = FLinearColor::White); static FSlateFontInfo Font(int32 Size, bool bBold = false); int32 Pt(int32 S) const;
	TSharedRef<SWidget> Text(const FString& X, int32 Size = 16, bool bBold = false, float Wrap = 0, FLinearColor Col = FLinearColor(.12f, .055f, .04f)); TSharedRef<SWidget> Button(const FString& X, TFunction<void()> F, int32 Size = 18, bool bQuiet = false, float Width = 300); TSharedRef<SWidget> Paper(TSharedRef<SWidget> In, FMargin Pad = FMargin(44, 34));
	TSharedRef<SWidget> Title(); TSharedRef<SWidget> Talk(); TSharedRef<SWidget> Journal(); TSharedRef<SWidget> Pause(); TSharedRef<SWidget> Settings(); TSharedRef<SWidget> Keys(); TSharedRef<SWidget> Wardrobe(); TSharedRef<SWidget> Craft(); TSharedRef<SWidget> Confirm(); TSharedRef<SWidget> Friends(); TSharedRef<SWidget> Hudded(); TSharedRef<SWidget> Pages(int32 P);
};
