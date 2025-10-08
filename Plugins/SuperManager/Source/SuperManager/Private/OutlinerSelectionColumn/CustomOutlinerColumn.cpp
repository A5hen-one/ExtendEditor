// Fill out your copyright notice in the Description page of Project Settings.


#include "OutlinerSelectionColumn/CustomOutlinerColumn.h"
#include "CustomStyle/SuperManagerStyle.h"//
#include "ActorTreeItem.h"//
#include "SuperManager.h"//

SHeaderRow::FColumn::FArguments FOutlinerSelectionLockColumn::ConstructHeaderRowColumn()
{
	SHeaderRow::FColumn::FArguments ConstructedHeaderRow =
		SHeaderRow::Column(GetColumnID())
		.FixedWidth(24.f)
		.HAlignHeader(HAlign_Center)
		.VAlignHeader(VAlign_Center)
		.HAlignCell(HAlign_Center)
		.VAlignCell(VAlign_Center)
		.DefaultTooltip(FText::FromString(TEXT("Actor Selection Lock - Press icon to lock actor selection")))
		[
			SNew(SImage)
				.ColorAndOpacity(FSlateColor::UseForeground())
				.Image(FSuperManagerStyle::GetCreatedSlateStyleSet()->GetBrush(FName("LevelEditor.SelectionLock")))
		];

	return ConstructedHeaderRow;
}

const TSharedRef<SWidget> FOutlinerSelectionLockColumn::ConstructRowWidget(
	FSceneOutlinerTreeItemRef TreeItem,
	const STableRow<FSceneOutlinerTreeItemPtr>& Row)
{
	FActorTreeItem* ActorTreeItem = TreeItem->CastTo<FActorTreeItem>();

	if (!ActorTreeItem || !ActorTreeItem->IsValid())return SNullWidget::NullWidget;

	FSuperManagerModule& SuperManagerModule =
		FModuleManager::LoadModuleChecked<FSuperManagerModule>(TEXT("SuperManager"));

	bool bActorSelectionLocked = SuperManagerModule.CheckActorSelectionLocked(ActorTreeItem->Actor.Get());

	const FCheckBoxStyle& ToggleButtonStyle =
		FSuperManagerStyle::GetCreatedSlateStyleSet()->GetWidgetStyle<FCheckBoxStyle>(FName("SceneOutliner.SelectionLock"));

	TSharedRef<SCheckBox> ConstructedCheckBox = SNew(SCheckBox)
		.Visibility(EVisibility::Visible)
		.Type(ESlateCheckBoxType::ToggleButton)
		.Style(&ToggleButtonStyle)
		.IsChecked(bActorSelectionLocked ? ECheckBoxState::Checked : ECheckBoxState::Unchecked)
		.HAlign(HAlign_Center)
		.OnCheckStateChanged(this, &FOutlinerSelectionLockColumn::OnCheckStateChanged, ActorTreeItem->Actor);

	return ConstructedCheckBox;
}

void FOutlinerSelectionLockColumn::OnCheckStateChanged(ECheckBoxState CheckBoxState,
	TWeakObjectPtr<AActor> CorrespondingActor)
{
	FSuperManagerModule& SuperManagerModule =
		FModuleManager::LoadModuleChecked<FSuperManagerModule>(TEXT("SuperManager"));

	switch (CheckBoxState)
	{
	case ECheckBoxState::Checked:
		SuperManagerModule.ProcessLockingForOutliner(CorrespondingActor.Get(), true);
		break;

	case ECheckBoxState::Unchecked:
		SuperManagerModule.ProcessLockingForOutliner(CorrespondingActor.Get(), false);
		break;

	case ECheckBoxState::Undetermined:

		break;
	}
}