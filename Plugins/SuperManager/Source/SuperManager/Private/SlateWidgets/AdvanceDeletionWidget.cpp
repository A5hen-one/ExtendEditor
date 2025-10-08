// Fill out your copyright notice in the Description page of Project Settings.


#include "SlateWidgets/AdvanceDeletionWidget.h"
#include "SlateBasics.h"//
#include "DebugHeader.h"//
#include "SuperManager.h"//

#define ListAll TEXT("List all available assets")
#define ListUnused TEXT("List all unused assets")
#define ListSameName TEXT("List assets with same name")

void SAdvanceDeletionTab::Construct(const FArguments& InArgs)
{
	bCanSupportFocus = true;

	StoredAssetDatas = InArgs._AssetDatasToStore;
	DisplayedAssetDatas = StoredAssetDatas;

	SelectedAssetDatas.Empty();
	ConstructedCheckBoxes.Empty();
	ComboBoxSourceItems.Empty();

	ComboBoxSourceItems.Add(MakeShared<FString>(ListAll));
	ComboBoxSourceItems.Add(MakeShared<FString>(ListUnused));
	ComboBoxSourceItems.Add(MakeShared<FString>(ListSameName));

	FSlateFontInfo TitleFont = GetEmbossedFontInfo();
	TitleFont.Size = 30.f;

	ChildSlot
		[
			SNew(SVerticalBox)
			+SVerticalBox::Slot()
			.AutoHeight()
			[
				SNew(STextBlock)
				.Text(FText::FromString("Advance Deletion"))
				.Font(TitleFont)
				.Justification(ETextJustify::Center)
				.ColorAndOpacity(FColor::White)
			]

			+ SVerticalBox::Slot()
			.AutoHeight()
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot()
				.AutoWidth()
				[
					ConstructComboBox()
				]
				+ SHorizontalBox::Slot()
				.FillWidth(.6f)
				[
					ConstructComboxBoxHelpText(
						TEXT("Specify the listing condition in the drop down. Left mouse click to go to where asset is located"),
						ETextJustify::Center)
				]

				//Help text for folder path
				+ SHorizontalBox::Slot()
				.FillWidth(.1f)
				[
					ConstructComboxBoxHelpText(
						TEXT("Current Folder:\n") + InArgs._CurrentSelectedFolder,
						ETextJustify::Right)
				]
			]

			+ SVerticalBox::Slot()
			.VAlign(VAlign_Fill)
			[
				SNew(SScrollBox)
				+SScrollBox::Slot()
				[
					ConstructAssetListView()
				]
			]
			
			+ SVerticalBox::Slot()
			.AutoHeight()
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot()
				.FillWidth(10.f)
				.Padding(5.f)
				[
					ConstructDeleteAllButton()
				]
				+ SHorizontalBox::Slot()
				.FillWidth(10.f)
				.Padding(5.f)
				[
					ConstructSelectAllButton()
				]
				+ SHorizontalBox::Slot()
				.FillWidth(10.f)
				.Padding(5.f)
				[
					ConstructDeselectAllButton()
				]
			]
		];
}

TSharedRef<SListView<TSharedPtr<FAssetData>>> SAdvanceDeletionTab::ConstructAssetListView()
{
	ConstructedAssetListView = SNew(SListView<TSharedPtr<FAssetData>>)
		.ItemHeight(24)
		.ListItemsSource(&DisplayedAssetDatas)
		.OnGenerateRow(this, &SAdvanceDeletionTab::OnGenerateRowForList)
		.OnMouseButtonClick(this, &SAdvanceDeletionTab::OnRowWidgetMouseButtonClicked);

	return ConstructedAssetListView.ToSharedRef();
}

TSharedRef<ITableRow> SAdvanceDeletionTab::OnGenerateRowForList(
	TSharedPtr<FAssetData>AssetDataToDisplay,
	const TSharedRef<STableViewBase>& OwnerTable)
{
	if (!AssetDataToDisplay.IsValid()) return SNew(STableRow<TSharedPtr<FAssetData>>, OwnerTable);

	const FString AssetClassName = AssetDataToDisplay->AssetClassPath.ToString();
	const FString AssetName = AssetDataToDisplay->AssetName.ToString();

	FSlateFontInfo AssetClassNameFont = GetEmbossedFontInfo();
	AssetClassNameFont.Size = 10;

	FSlateFontInfo AssetNameFont = GetEmbossedFontInfo();
	AssetClassNameFont.Size = 12;

	TSharedRef<STableRow<TSharedPtr<FAssetData>>> TableRowWidget =
		SNew(STableRow<TSharedPtr<FAssetData>>, OwnerTable)
		.Padding(FMargin(5.f))
		[
			SNew(SHorizontalBox)

			//First slot for check box
			+ SHorizontalBox::Slot()
			.HAlign(HAlign_Left)
			.VAlign(VAlign_Center)
			.FillWidth(0.05f)
			[
				ConstructCheckBox(AssetDataToDisplay)
			]	

			//Second slot for displaying asset class name
			+ SHorizontalBox::Slot()
			.HAlign(HAlign_Center)
			.VAlign(VAlign_Fill)
			.FillWidth(0.3f)
			[
				ConstructTextForRowWidget(AssetClassName, AssetClassNameFont)
			]

			//Third slot for displaying asset name
			+SHorizontalBox::Slot()
			.HAlign(HAlign_Center)
			.VAlign(VAlign_Fill)
			.FillWidth(0.2f)
			[
				ConstructTextForRowWidget(AssetName, AssetNameFont)
			]

			//Fourth slot for a button
			+ SHorizontalBox::Slot()
			.HAlign(HAlign_Right)
			.VAlign(VAlign_Fill)
			.FillWidth(0.1f)
			[
				ConstructButtonForRowWidget(AssetDataToDisplay)
			]
		];

	return TableRowWidget;
}

void SAdvanceDeletionTab::OnRowWidgetMouseButtonClicked(TSharedPtr<FAssetData> ClickedData)
{
	FSuperManagerModule& SuperManagerModule = FModuleManager::LoadModuleChecked<FSuperManagerModule>(TEXT("SuperManager"));

	SuperManagerModule.SyncCBToClickedAssetForAssetList(ClickedData->ObjectPath.ToString());
}

void SAdvanceDeletionTab::RefreshListView()
{
	SelectedAssetDatas.Empty();
	ConstructedCheckBoxes.Empty();

	if (ConstructedAssetListView.IsValid())
	{
		ConstructedAssetListView->RebuildList();
	}
}

#pragma region ComboBoxForListingCondition

TSharedRef<SComboBox<TSharedPtr<FString>>> SAdvanceDeletionTab::ConstructComboBox()
{
	TSharedRef<SComboBox<TSharedPtr<FString>>>ConstructedComboBox = SNew(SComboBox<TSharedPtr<FString>>)
		.OptionsSource(&ComboBoxSourceItems)
		.OnGenerateWidget(this, &SAdvanceDeletionTab::OnGenerateComboBoxContent)
		.OnSelectionChanged(this, &SAdvanceDeletionTab::OnComboxBoxSelectionChanged)
		[
			SAssignNew(ComboBoxDisplayText, STextBlock)
				.Text(FText::FromString(TEXT("List assets option")))
		];

	return ConstructedComboBox;
}

TSharedRef<SWidget> SAdvanceDeletionTab::OnGenerateComboBoxContent(TSharedPtr<FString> SourceItem)
{
	TSharedRef<STextBlock>ConstructedComboBoxText = SNew(STextBlock)
		.Text(FText::FromString(*SourceItem.Get()));

	return ConstructedComboBoxText;
}

void SAdvanceDeletionTab::OnComboxBoxSelectionChanged(TSharedPtr<FString> SelectedOption, ESelectInfo::Type InSelectInfo)
{
	ComboBoxDisplayText->SetText(FText::FromString(*SelectedOption.Get()));

	FSuperManagerModule& SuperManagerModule = FModuleManager::LoadModuleChecked<FSuperManagerModule>(TEXT("SuperManager"));

	if (*SelectedOption.Get() == ListAll)
	{
		DisplayedAssetDatas = StoredAssetDatas;
		RefreshListView();
	}
	else if (*SelectedOption.Get() == ListUnused)
	{
		SuperManagerModule.ListUnusedAssetsForAssetList(StoredAssetDatas, DisplayedAssetDatas);
		RefreshListView();
	}
	else if (*SelectedOption.Get() == ListSameName)
	{
		SuperManagerModule.ListSameNameAssetsForAssetList(StoredAssetDatas, DisplayedAssetDatas);
		RefreshListView();
	}
}

TSharedRef<STextBlock> SAdvanceDeletionTab::ConstructComboxBoxHelpText(const FString& Text, ETextJustify::Type TextJustify)
{
	TSharedRef<STextBlock> ConstructedHelpText =
		SNew(STextBlock)
		.Text(FText::FromString(Text))
		.Justification(TextJustify)
		.AutoWrapText(true);

	return ConstructedHelpText;
}

#pragma endregion

#pragma region RowWidgetForAssetList

TSharedRef<SCheckBox> SAdvanceDeletionTab::ConstructCheckBox(const TSharedPtr<FAssetData>& AssetDataToDisplay)
{
	TSharedRef<SCheckBox> ConstructedCheckBox = SNew(SCheckBox)
		.Type(ESlateCheckBoxType::CheckBox)
		.OnCheckStateChanged(this, &SAdvanceDeletionTab::OnCheckBoxStateChanged, AssetDataToDisplay)
		.Visibility(EVisibility::Visible);

	ConstructedCheckBoxes.Add(ConstructedCheckBox);

	return ConstructedCheckBox;
}

void SAdvanceDeletionTab::OnCheckBoxStateChanged(ECheckBoxState CheckBoxState, TSharedPtr<FAssetData> AssetData)
{
	switch (CheckBoxState)
	{
	case ECheckBoxState::Unchecked:

		if (SelectedAssetDatas.Contains(AssetData))
		{
			SelectedAssetDatas.Remove(AssetData);
		}
		break;

	case ECheckBoxState::Checked:

		SelectedAssetDatas.AddUnique(AssetData);
		break;

	case ECheckBoxState::Undetermined:
		break;

	default:
		break;
	}
}

TSharedRef<STextBlock> SAdvanceDeletionTab::ConstructTextForRowWidget(const FString& Text, const FSlateFontInfo& InFontInfo)
{
	TSharedRef<STextBlock> ConstructedTextBlock = SNew(STextBlock)
		.Text(FText::FromString(Text))
		.Font(InFontInfo)
		.ColorAndOpacity(FColor::White);

	return ConstructedTextBlock;
}

TSharedRef<SButton> SAdvanceDeletionTab::ConstructButtonForRowWidget(const TSharedPtr<FAssetData>& AssetDataToDisplay)
{
	TSharedRef<SButton> ConstructedButton = SNew(SButton)
		.Text(FText::FromString("Delete"))
		.OnClicked(this, &SAdvanceDeletionTab::OnDeleteButtonClicked, AssetDataToDisplay);

	return ConstructedButton;
}

FReply SAdvanceDeletionTab::OnDeleteButtonClicked(TSharedPtr<FAssetData> AssetDataToDisplay)
{
	FSuperManagerModule& SuperManagerModule = FModuleManager::LoadModuleChecked<FSuperManagerModule>(TEXT("SuperManager"));

	bool bAssetDeleted = SuperManagerModule.DeleteSingleAssetForAssetList(*AssetDataToDisplay.Get());

	if (bAssetDeleted)
	{
		if (StoredAssetDatas.Contains(AssetDataToDisplay))
		{
			StoredAssetDatas.Remove(AssetDataToDisplay);	
		}

		if (DisplayedAssetDatas.Contains(AssetDataToDisplay))
		{
			DisplayedAssetDatas.Remove(AssetDataToDisplay);
		}

		RefreshListView();
	}

	return FReply::Handled();
}

#pragma endregion

TSharedRef<SButton> SAdvanceDeletionTab::ConstructDeleteAllButton()
{
	TSharedRef<SButton> DeleteAllButton = SNew(SButton)
		.ContentPadding(5.f)
		.OnClicked(this, &SAdvanceDeletionTab::OnDeleteAllButtonClicked);

	DeleteAllButton->SetContent(ConstructTextForTabButton(TEXT("Delete All")));

	return DeleteAllButton;
}

TSharedRef<SButton> SAdvanceDeletionTab::ConstructSelectAllButton()
{
	TSharedRef<SButton> SelectAllButton = SNew(SButton)
		.ContentPadding(5.f)
		.OnClicked(this, &SAdvanceDeletionTab::OnSelectAllButtonClicked);

	SelectAllButton->SetContent(ConstructTextForTabButton(TEXT("Select All")));

	return SelectAllButton;
}

TSharedRef<SButton> SAdvanceDeletionTab::ConstructDeselectAllButton()
{
	TSharedRef<SButton> DeselectAllButton = SNew(SButton)
		.ContentPadding(5.f)
		.OnClicked(this, &SAdvanceDeletionTab::OnDeselectAllButtonClicked);

	DeselectAllButton->SetContent(ConstructTextForTabButton(TEXT("Deselect All")));

	return DeselectAllButton;
}

FReply SAdvanceDeletionTab::OnDeleteAllButtonClicked()
{
	if (SelectedAssetDatas.Num() == 0)
	{
		DebugHeader::ShowMsgDialog(EAppMsgType::Ok, TEXT("No asset selected"));
		return FReply::Handled();
	}

	TArray<FAssetData>AssetDatasToDelete;

	for (const TSharedPtr<FAssetData>&SelectedAssetData : SelectedAssetDatas)
	{
		AssetDatasToDelete.Add(*SelectedAssetData.Get());
	}

	FSuperManagerModule& SuperManagerModule = FModuleManager::LoadModuleChecked<FSuperManagerModule>(TEXT("SuperManager"));

	bool bAssetsDeleted = SuperManagerModule.DeleteMultipleAssetsForAssetList(AssetDatasToDelete);

	if (bAssetsDeleted)
	{
		for(const TSharedPtr<FAssetData>& DeletedAssetData : SelectedAssetDatas)
		{
			if (StoredAssetDatas.Contains(DeletedAssetData))
			{
				StoredAssetDatas.Remove(DeletedAssetData);
			}

			if (DisplayedAssetDatas.Contains(DeletedAssetData))
			{
				DisplayedAssetDatas.Remove(DeletedAssetData);
			}
		}

		RefreshListView();
	}

	return FReply::Handled();
}

FReply SAdvanceDeletionTab::OnSelectAllButtonClicked()
{
	if (ConstructedCheckBoxes.Num() == 0)return FReply::Handled();

	for (const TSharedRef<SCheckBox>& CheckBox : ConstructedCheckBoxes)
	{
		if (!CheckBox->IsChecked())
		{
			CheckBox->ToggleCheckedState();
		}
	}

	return FReply::Handled();;
}

FReply SAdvanceDeletionTab::OnDeselectAllButtonClicked()
{
	if (ConstructedCheckBoxes.Num() == 0)return FReply::Handled();

	for (const TSharedRef<SCheckBox>& CheckBox : ConstructedCheckBoxes)
	{
		if (CheckBox->IsChecked())
		{
			CheckBox->ToggleCheckedState();
		}
	}

	return FReply::Handled();
}

TSharedRef<STextBlock> SAdvanceDeletionTab::ConstructTextForTabButton(const FString& Text)
{
	FSlateFontInfo TextFont = GetEmbossedFontInfo();
	TextFont.Size = 15.f;

	TSharedRef<STextBlock>ConstructedTextBlock = SNew(STextBlock)
		.Text(FText::FromString(Text))
		.Font(TextFont)
		.Justification(ETextJustify::Center);

	return ConstructedTextBlock;
}