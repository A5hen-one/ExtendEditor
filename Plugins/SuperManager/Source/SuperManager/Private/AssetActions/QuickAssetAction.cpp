// Fill out your copyright notice in the Description page of Project Settings.

#include "AssetActions/QuickAssetAction.h"
#include "DebugHeader.h"//
#include "EditorUtilityLibrary.h"//
#include "EditorAssetLibrary.h"//
#include "ObjectTools.h"//
#include "AssetRegistry/AssetRegistryModule.h"//
#include "AssetToolsModule.h"//

void UQuickAssetAction::DuplicateAssets(int32 NumOfDuplicates)
{
	if (NumOfDuplicates <= 0)
	{
		DebugHeader::ShowMsgDialog(EAppMsgType::Ok, TEXT("Please enter valid number"));
	}

	TArray<FAssetData> SelectedAssetsData = UEditorUtilityLibrary::GetSelectedAssetData();
	int32 Count = 0;

	for (const FAssetData& SelectedAssetData : SelectedAssetsData)
	{
		for (int32 i = 0; i < NumOfDuplicates; i++)
		{
			const FString SourceAssetPath = SelectedAssetData.GetObjectPathString();
			const FString NewDuplicatedAssetName = SelectedAssetData.AssetName.ToString() + TEXT("_") + FString::FromInt(i + 1);
			const FString NewPathName = FPaths::Combine(SelectedAssetData.PackagePath.ToString(), NewDuplicatedAssetName);

			if (UEditorAssetLibrary::DuplicateAsset(SourceAssetPath, NewPathName))
			{
				UEditorAssetLibrary::SaveAsset(NewPathName, false);
				++Count;
			}
		}
	}
	
	if (Count > 0)
	{
		DebugHeader::ShowNotifyInfo(TEXT("Successfully duplicated " + FString::FromInt(Count) + " files"));
	}
}

void UQuickAssetAction::AddPrefixes()
{
	TArray<UObject*> SelectedObjects = UEditorUtilityLibrary::GetSelectedAssets();
	int32 Count = 0;

	for (UObject* SelectedObject : SelectedObjects)
	{
		if (!SelectedObject)continue;

		FString* CorrespondingPrefix = PrefixMap.Find(SelectedObject->GetClass());

		if (!CorrespondingPrefix || CorrespondingPrefix->IsEmpty())
		{
			DebugHeader::Print(TEXT("Failed to find prefix for class ") + SelectedObject->GetClass()->GetName(), FColor::Red);
			continue;
		}

		FString OldName = SelectedObject->GetName();

		if (OldName.StartsWith(*CorrespondingPrefix))
		{
			DebugHeader::Print(OldName + TEXT("Already has prefix added"), FColor::Red);
			continue;
		}
		
		if (SelectedObject->IsA<UMaterialInstanceConstant>())
		{
			OldName.RemoveFromStart(TEXT("M_"));
			OldName.RemoveFromEnd(TEXT("_Inst"));
		}

		FString NewAssetNameWithPrefix = *CorrespondingPrefix + OldName;

		UEditorUtilityLibrary::RenameAsset(SelectedObject, NewAssetNameWithPrefix);
		++Count;
	}

	if (Count > 0)
	{
		DebugHeader::ShowNotifyInfo(TEXT("Successfully renamed " + FString::FromInt(Count) + " assets"));
	}
}

void UQuickAssetAction::RemoveUnusedAsset()
{
	TArray<FAssetData>SelecteAssetsData = UEditorUtilityLibrary::GetSelectedAssetData();
	TArray<FAssetData>UnusedAssetData;

	FixupRedirectors();

	for (const FAssetData& SelectedAssetData : SelecteAssetsData)
	{
		TArray<FString>AssetReferencers = UEditorAssetLibrary::FindPackageReferencersForAsset(SelectedAssetData.GetObjectPathString());

		if (AssetReferencers.Num() == 0)
		{
			UnusedAssetData.Add(SelectedAssetData);
		}
	}

	if (UnusedAssetData.Num() == 0)
	{
		DebugHeader::ShowMsgDialog(EAppMsgType::Ok, TEXT("No unused Asset found among selected asset"), false);
		return;
	}

	int32 NumOfDeleted = ObjectTools::DeleteAssets(UnusedAssetData);

	if (NumOfDeleted == 0)return;

	DebugHeader::ShowNotifyInfo(TEXT("Successful delete ") + FString::FromInt(NumOfDeleted) + TEXT(" unused assets"));
}

void UQuickAssetAction::FixupRedirectors()
{
	TArray<UObjectRedirector*>RedirectorsToFix;

	FAssetRegistryModule& AssetRegistryModule = FModuleManager::Get().LoadModuleChecked<FAssetRegistryModule>(TEXT("AssetRegistry"));

	FARFilter ARFilter;
	ARFilter.bRecursivePaths = true;
	ARFilter.PackagePaths.Emplace("/Game");
	ARFilter.ClassPaths.Emplace("/Script/ObjectRedirector");

	TArray<FAssetData>OutAssetsData;
	AssetRegistryModule.Get().GetAssets(ARFilter, OutAssetsData);

	for (const FAssetData& AssetData : OutAssetsData)
	{
		if (UObjectRedirector* Redirector = Cast<UObjectRedirector>(AssetData.GetAsset()))
		{
			RedirectorsToFix.Add(Redirector);
		}
	}

	FAssetToolsModule& AssetToolsModule = FModuleManager::Get().LoadModuleChecked<FAssetToolsModule>(TEXT("AssetTools"));

	AssetToolsModule.Get().FixupReferencers(RedirectorsToFix);
}