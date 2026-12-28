#pragma once

#include "CoreMinimal.h"
#include "UI/DevilUIStyle.h"
#include "Widgets/SCompoundWidget.h"

class UDungeonSimSubsystem;

class SDevilObjectivesCard : public SCompoundWidget
{
public:
    SLATE_BEGIN_ARGS(SDevilObjectivesCard)
        : _Resources(nullptr)
        , _TrackedLabels(nullptr)
    {}
        SLATE_ARGUMENT(const FDevilUIResources*, Resources)
        SLATE_ARGUMENT(TArray<TWeakPtr<STextBlock>>*, TrackedLabels)
    SLATE_END_ARGS()

    void Construct(const FArguments& InArgs);

    void UpdateFromState(const UDungeonSimSubsystem* SimSub, const FString& ObjectiveText);

    TSharedPtr<SWidget> GetObjectivesBoxWidget() const { return ObjectivesCardBox; }
    TSharedPtr<SWidget> GetHoverPillWidget() const { return HoverPillBox; }

private:
    struct FObjectiveRowWidget
    {
        TSharedPtr<SWidget> RowBox;
        TSharedPtr<SWidget> Diamond;
        TSharedPtr<STextBlock> LabelText;
        TSharedPtr<STextBlock> CountText;
    };

    const FDevilUIResources* Resources = nullptr;
    TSharedPtr<SWidget> ObjectivesCardBox;
    TSharedPtr<STextBlock> HeaderTitleText;
    TArray<FObjectiveRowWidget> Rows;

    TSharedPtr<SWidget> HoverPillBox;
    TSharedPtr<STextBlock> HoverPillText;
};
