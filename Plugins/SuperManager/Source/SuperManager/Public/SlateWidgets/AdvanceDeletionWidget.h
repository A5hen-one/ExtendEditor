// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "Widgets/SCompoundWidget.h"

class SAdvanceDeletionTab :public SCompoundWidget
{
	SLATE_BEGIN_ARGS(SAdvanceDeletionTab){}

	SLATE_ARGUMENT(TArray<TSharedPtr<FAssetData>>, AssetDatasToStore)
	SLATE_ARGUMENT(FString, CurrentSelectedFolder)

	SLATE_END_ARGS()

public:

	void Construct(const FArguments& InArgs);

private:

	TArray<TSharedPtr<FAssetData>>StoredAssetDatas;
	TArray<TSharedPtr<FAssetData>>DisplayedAssetDatas;

	TSharedPtr<SListView<TSharedPtr<FAssetData>>>ConstructedAssetListView;

	TSharedRef<SListView<TSharedPtr<FAssetData>>>ConstructAssetListView();
	TSharedRef<ITableRow>OnGenerateRowForList(TSharedPtr<FAssetData>AssetDataToDisplay, const TSharedRef<STableViewBase>& OwnerTable);

	void OnRowWidgetMouseButtonClicked(TSharedPtr<FAssetData> ClickedData);

	void RefreshListView();

#pragma region ComboBoxForListingCondition

	TArray<TSharedPtr<FString>>ComboBoxSourceItems;

	TSharedPtr<STextBlock>ComboBoxDisplayText;

	TSharedRef<SComboBox<TSharedPtr<FString>>>ConstructComboBox();
	TSharedRef<SWidget>OnGenerateComboBoxContent(TSharedPtr<FString> SourceItem);

	void OnComboxBoxSelectionChanged(TSharedPtr<FString>SelectedOption, ESelectInfo::Type InSelectInfo);

	TSharedRef<STextBlock>ConstructComboxBoxHelpText(const FString& Text, ETextJustify::Type TextJustify);
	
#pragma endregion

#pragma region RowWidgetForAssetList

	TArray<TSharedPtr<FAssetData>>SelectedAssetDatas;

	TArray<TSharedRef<SCheckBox>>ConstructedCheckBoxes;
	
	TSharedRef<SCheckBox>ConstructCheckBox(const TSharedPtr<FAssetData>& AssetDataToDisplay);
	void OnCheckBoxStateChanged(ECheckBoxState CheckBoxState, TSharedPtr<FAssetData> AssetData);

	TSharedRef<STextBlock> ConstructTextForRowWidget(const FString& Text,const FSlateFontInfo& InFontInfo);

	TSharedRef<SButton> ConstructButtonForRowWidget(const TSharedPtr<FAssetData>& AssetDataToDisplay);
	FReply OnDeleteButtonClicked(TSharedPtr<FAssetData> AssetDataToDisplay);

#pragma endregion

#pragma region TabButtons

	TSharedRef<SButton> ConstructDeleteAllButton();
	TSharedRef<SButton> ConstructSelectAllButton();
	TSharedRef<SButton> ConstructDeselectAllButton();

	FReply OnDeleteAllButtonClicked();
	FReply OnSelectAllButtonClicked();
	FReply OnDeselectAllButtonClicked();

	TSharedRef<STextBlock> ConstructTextForTabButton(const FString& Text);

#pragma endregion

	FSlateFontInfo GetEmbossedFontInfo() { return FCoreStyle::Get().GetFontStyle(FName("EmbossedText")); }
};