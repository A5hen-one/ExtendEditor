// Fill out your copyright notice in the Description page of Project Settings.


#include "CustomStyle/SuperManagerStyle.h"
#include "Interfaces/IPluginManager.h"//
#include "Styling/SlateStyleRegistry.h"//

FName FSuperManagerStyle::StyleSetName = FName("SuperManagerStyle");
TSharedPtr<FSlateStyleSet> FSuperManagerStyle::CreatedSlateStyleSet = nullptr;

void FSuperManagerStyle::InitializeIcons()
{
	if (!CreatedSlateStyleSet.IsValid())
	{
		CreatedSlateStyleSet = CreateSlateStyleSet();
		FSlateStyleRegistry::RegisterSlateStyle(*CreatedSlateStyleSet);
	}
}

void FSuperManagerStyle::ShutDown()
{
	if (!CreatedSlateStyleSet.IsValid())
	{
		FSlateStyleRegistry::UnRegisterSlateStyle(*CreatedSlateStyleSet);
		CreatedSlateStyleSet.Reset();
	}
}

TSharedRef<FSlateStyleSet> FSuperManagerStyle::CreateSlateStyleSet()
{
	TSharedRef<FSlateStyleSet>CustomStyleSet = MakeShareable(new FSlateStyleSet(StyleSetName));

	const FString IconDirectory = IPluginManager::Get().FindPlugin(TEXT("SuperManager"))->GetBaseDir() / "Resources";

	const FVector2D IconSize(16.f, 16.f);

	CustomStyleSet->SetContentRoot(IconDirectory);

	CustomStyleSet->Set("ContentBrowser.DeleteUnusedAssets", new FSlateImageBrush(IconDirectory / "DeleteUnusedAsset.png", IconSize));

	CustomStyleSet->Set("ContentBrowser.DeleteEmptyFolders", new FSlateImageBrush(IconDirectory / "DeleteEmptyFolders.png", IconSize));

	CustomStyleSet->Set("ContentBrowser.AdvanceDeletion", new FSlateImageBrush(IconDirectory / "AdvanceDeletion.png", IconSize));

	CustomStyleSet->Set("LevelEditor.SelectionLock", new FSlateImageBrush(IconDirectory / "SelectionLock.png", IconSize));

	CustomStyleSet->Set("LevelEditor.SelectionUnlock", new FSlateImageBrush(IconDirectory / "SelectionUnlock.png", IconSize));

	FCheckBoxStyle SelectionLockToggleButtonStyle = FCheckBoxStyle()
		.SetCheckBoxType(ESlateCheckBoxType::ToggleButton)
		.SetPadding(FMargin(10.f))

		//UncheckedBox
		.SetUncheckedImage(FSlateImageBrush(IconDirectory / "SelectionUnlock.png", IconSize, FStyleColors::White25))
		.SetUncheckedHoveredImage(FSlateImageBrush(IconDirectory / "SelectionUnlock.png", IconSize, FStyleColors::AccentBlue))
		.SetUncheckedPressedImage(FSlateImageBrush(IconDirectory / "SelectionUnlock.png", IconSize, FStyleColors::Foreground))

		//CheckBox
		.SetCheckedImage(FSlateImageBrush(IconDirectory / "SelectionLock.png", IconSize, FStyleColors::Foreground))
		.SetCheckedHoveredImage(FSlateImageBrush(IconDirectory / "SelectionLock.png", IconSize, FStyleColors::AccentBlack))
		.SetCheckedPressedImage(FSlateImageBrush(IconDirectory / "SelectionLock.png", IconSize, FStyleColors::AccentGray));

	CustomStyleSet->Set("SceneOutliner.SelectionLock", SelectionLockToggleButtonStyle);

	return CustomStyleSet;
}