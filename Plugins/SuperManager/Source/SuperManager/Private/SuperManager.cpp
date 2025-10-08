// Copyright Epic Games, Inc. All Rights Reserved.

#include "SuperManager.h"
#include "ContentBrowserModule.h"//
#include "DebugHeader.h"//
#include "EditorAssetLibrary.h"//
#include "ObjectTools.h"//
#include "AssetRegistry/AssetRegistryModule.h"//
#include "AssetToolsModule.h"//
#include "SlateWidgets/AdvanceDeletionWidget.h"//
#include "CustomStyle/SuperManagerStyle.h"//
#include "LevelEditor.h"//
#include "Engine/Selection.h"//
#include "Subsystems/EditorActorSubsystem.h"//
#include "CustomUICommands/SuperManagerUICommands.h"//
#include "SceneOutlinerModule.h"//
#include "OutlinerSelectionColumn/CustomOutlinerColumn.h"//

#define LOCTEXT_NAMESPACE "FSuperManagerModule"

void FSuperManagerModule::StartupModule()
{
	// This code will execute after your module is loaded into memory; the exact timing is specified in the .uplugin file per-module

	FSuperManagerStyle::InitializeIcons();

	InitCBMenuExtention();

	RegisterAdvanceDeletionTab();

	FSuperManagerUICommands::Register();

	InitCustomUICommands();

	InitLevelEditorMenuExtention();

	InitCustomSelectionEvent();

	InitSceneOutlinerColumnExtension();
}

void FSuperManagerModule::ShutdownModule()
{
	// This function may be called during shutdown to clean up your module.  For modules that support dynamic reloading,
	// we call this function before unloading the module.

	FGlobalTabmanager::Get()->UnregisterNomadTabSpawner(FName("Advance Deletion"));

	FSuperManagerStyle::ShutDown();

	FSuperManagerUICommands::Unregister();

	UnRegisterSceneOutlinerColumnExtension();
}

#pragma region ContentBrowserMenuExtention

void FSuperManagerModule::InitCBMenuExtention()
{
	FContentBrowserModule& ContentBrowserModule = FModuleManager::LoadModuleChecked<FContentBrowserModule>(TEXT("ContentBrowser"));

	TArray<FContentBrowserMenuExtender_SelectedPaths>& ContentBrowserMenuExtenders = ContentBrowserModule.GetAllPathViewContextMenuExtenders();

	ContentBrowserMenuExtenders.Add(FContentBrowserMenuExtender_SelectedPaths::CreateRaw(this, &FSuperManagerModule::CustomCBMenuExtender));
}
TSharedRef<FExtender> FSuperManagerModule::CustomCBMenuExtender(const TArray<FString>& SelectedPaths)
{
	TSharedRef<FExtender> MenuExtender(new FExtender);

	if (SelectedPaths.Num() > 0)
	{
		FolderPathsSelected = SelectedPaths;

		MenuExtender->AddMenuExtension(
			FName("Delete"),
			EExtensionHook::After,
			TSharedPtr<FUICommandList>(),//Custom hot keys
			FMenuExtensionDelegate::CreateRaw(this, &FSuperManagerModule::AddCBMenuEntry));
	}

	return MenuExtender;
}

void FSuperManagerModule::AddCBMenuEntry(FMenuBuilder& MenuBuilder)
{
	MenuBuilder.AddMenuEntry(
		FText::FromString(TEXT("Delete unused assets")),
		FText::FromString(TEXT("Safely delete all unused assets under folder")),
		FSlateIcon(FSuperManagerStyle::GetStyleSetName(), "ContentBrowser.DeleteUnusedAssets"),
		FExecuteAction::CreateRaw(this, &FSuperManagerModule::OnDeleteUnusedAssetsButtonClicked));

	MenuBuilder.AddMenuEntry(
		FText::FromString(TEXT("Delete empty folder")),
		FText::FromString(TEXT("Delete all empty folders")),
		FSlateIcon(FSuperManagerStyle::GetStyleSetName(), "ContentBrowser.DeleteEmptyFolders"),
		FExecuteAction::CreateRaw(this, &FSuperManagerModule::OnDeleteEmptyFoldersButtonClicked));

	MenuBuilder.AddMenuEntry(
		FText::FromString(TEXT("Advance delete")),
		FText::FromString(TEXT("Open AdvanceDeletion tab")),
		FSlateIcon(FSuperManagerStyle::GetStyleSetName(), "ContentBrowser.AdvanceDeletion"),
		FExecuteAction::CreateRaw(this, &FSuperManagerModule::OnAdvanceDeletionButtonClicked));
}

void FSuperManagerModule::OnDeleteUnusedAssetsButtonClicked()
{
	if (ConstructedDockTab.IsValid())
	{
		DebugHeader::ShowMsgDialog(EAppMsgType::Ok, TEXT("Please close advance deletion tab before this operation"));
		return;
	}

	if (FolderPathsSelected.Num() > 1)
	{
		DebugHeader::ShowMsgDialog(EAppMsgType::Ok, TEXT("You can only do this to one folder"));
		return;
	}

	TArray<FString>AssetPaths = UEditorAssetLibrary::ListAssets(FolderPathsSelected[0]);

	if (AssetPaths.Num() == 0)
	{
		DebugHeader::ShowMsgDialog(EAppMsgType::Ok, TEXT("No asset found under selected folder"), false);
		return;
	}

	EAppReturnType::Type ConfirmResult =
		DebugHeader::ShowMsgDialog(
			EAppMsgType::YesNo,
			TEXT("A total of ") + FString::FromInt(AssetPaths.Num()) + TEXT(" assets need to be checked.\nWould you like to procceed?"),
			false);

	if (ConfirmResult == EAppReturnType::No)return;

	FixupRedirectors();

	TArray<FAssetData> UnusedAssetsData;

	for (const FString& AssetPath : AssetPaths)
	{
		//Don't touch root folder
		if (AssetPath.Contains(TEXT("Developers")) ||
			AssetPath.Contains(TEXT("Collections"))||
			AssetPath.Contains(TEXT("__ExternalActors__"))||
			AssetPath.Contains(TEXT("__ExternalObjects__")))
		{
			continue;
		}

		if (!UEditorAssetLibrary::DoesAssetExist(AssetPath))continue;

		TArray<FString>AssetReferencers = UEditorAssetLibrary::FindPackageReferencersForAsset(AssetPath);

		if(AssetReferencers.Num()==0)
		{
			const FAssetData UnusedAssetData = UEditorAssetLibrary::FindAssetData(AssetPath);
			UnusedAssetsData.Add(UnusedAssetData);
		}
	}

	if (UnusedAssetsData.Num() > 0)
	{
		ObjectTools::DeleteAssets(UnusedAssetsData);
	}
	else
	{
		DebugHeader::ShowMsgDialog(EAppMsgType::Ok, TEXT("No unused asset found under selected folder"), false);
	}
}

void FSuperManagerModule::OnDeleteEmptyFoldersButtonClicked()
{
	if (ConstructedDockTab.IsValid())
	{
		DebugHeader::ShowMsgDialog(EAppMsgType::Ok, TEXT("Please close advance deletion tab before this operation"));
		return;
	}

	FixupRedirectors();

	TArray<FString>FolderPaths = UEditorAssetLibrary::ListAssets(FolderPathsSelected[0], true, true);
	int32 Count = 0;

	FString EmptyFolderPathsName;
	TArray<FString>EmptyFolderPaths;

	for (const FString& FolderPath : FolderPaths)
	{
		//Don't touch root folder
		if (FolderPath.Contains(TEXT("Developers")) ||
			FolderPath.Contains(TEXT("Collections")) ||
			FolderPath.Contains(TEXT("__ExternalActors__")) ||
			FolderPath.Contains(TEXT("__ExternalObjects__")))
		{
			continue;
		}

		if (!UEditorAssetLibrary::DoesDirectoryExist(FolderPath))continue;

		if (!UEditorAssetLibrary::DoesDirectoryHaveAssets(FolderPath))
		{
			EmptyFolderPathsName.Append(FolderPath);
			EmptyFolderPathsName.Append(TEXT("\n"));

			EmptyFolderPaths.Add(FolderPath);
		}
	}

	if (EmptyFolderPaths.Num() == 0)
	{
		DebugHeader::ShowMsgDialog(EAppMsgType::Ok, TEXT("No empty folder found under selected folder"), false);
		return;
	}

	EAppReturnType::Type ConfirmResult = DebugHeader::ShowMsgDialog(EAppMsgType::OkCancel,
		TEXT("Empty folders found in:\n") + EmptyFolderPathsName + TEXT("\nWould you like to delete all?"), false);

	if (ConfirmResult == EAppReturnType::Cancel) return;

	for (const FString& EmptyFolderPath : EmptyFolderPaths)
	{
		if (UEditorAssetLibrary::DeleteDirectory(EmptyFolderPath))
		{
			++Count;	
		}
		else
		{
			DebugHeader::Print(TEXT("Failed to delete " + EmptyFolderPath), FColor::Red);
		}
	}

	if (Count > 0)
	{
		DebugHeader::ShowNotifyInfo(TEXT("Successfully deleted ") + FString::FromInt(Count) + TEXT(" folders"));
	}
}

void FSuperManagerModule::OnAdvanceDeletionButtonClicked()
{
	FixupRedirectors();

	FGlobalTabmanager::Get()->TryInvokeTab(FName("AdvanceDeletion"));
}

#pragma endregion

#pragma region CustomEditorTab

void FSuperManagerModule::RegisterAdvanceDeletionTab()
{
	FGlobalTabmanager::Get()->RegisterNomadTabSpawner(
		FName("AdvanceDeletion"),
		FOnSpawnTab::CreateRaw(this, &FSuperManagerModule::OnSpawnAdvanceDeletionTab))
		.SetDisplayName(FText::FromString(TEXT("Advance Deletion")))
		.SetIcon(FSlateIcon(FSuperManagerStyle::GetStyleSetName(), "ContentBrowser.AdvanceDeletion"))
		.SetMenuType(ETabSpawnerMenuType::Hidden);
}

TSharedRef<SDockTab> FSuperManagerModule::OnSpawnAdvanceDeletionTab(const FSpawnTabArgs& SpawnTabArgs)
{
	if (FolderPathsSelected.Num() == 0) return SNew(SDockTab).TabRole(ETabRole::NomadTab);

	ConstructedDockTab = SNew(SDockTab)
		.TabRole(ETabRole::NomadTab)
		[
			SNew(SAdvanceDeletionTab)
				.AssetDatasToStore(GetAllAssetDatasUnderSelectedFolder())
				.CurrentSelectedFolder(FolderPathsSelected[0])
		];

	ConstructedDockTab->SetOnTabClosed(
		SDockTab::FOnTabClosedCallback::CreateRaw(this, &FSuperManagerModule::OnAdvanceDeletionTabClosed));

	return ConstructedDockTab.ToSharedRef();
}

void FSuperManagerModule::OnAdvanceDeletionTabClosed(TSharedRef<SDockTab> TabToClose)
{
	if (ConstructedDockTab.IsValid())
	{
		ConstructedDockTab.Reset();
		FolderPathsSelected.Empty();
	}
}

TArray<TSharedPtr<FAssetData>> FSuperManagerModule::GetAllAssetDatasUnderSelectedFolder()
{
	TArray<TSharedPtr<FAssetData>>AvailableAssetDatas;

	TArray<FString>AssetPaths = UEditorAssetLibrary::ListAssets(FolderPathsSelected[0]);

	for (const FString& AssetPath : AssetPaths)
	{
		//Don't touch root folder
		if (AssetPath.Contains(TEXT("Developers")) ||
			AssetPath.Contains(TEXT("Collections")) ||
			AssetPath.Contains(TEXT("__ExternalActors__")) ||
			AssetPath.Contains(TEXT("__ExternalObjects__")))
		{
			continue;
		}

		if (!UEditorAssetLibrary::DoesAssetExist(AssetPath))continue;

		const FAssetData AssetData = UEditorAssetLibrary::FindAssetData(AssetPath);
		AvailableAssetDatas.Add(MakeShared<FAssetData>(AssetData));
	}

	return AvailableAssetDatas;
}

#pragma endregion

#pragma region LevelEditorMenuExtention

void FSuperManagerModule::InitLevelEditorMenuExtention()
{
	FLevelEditorModule& LevelEditorMoudle = FModuleManager::LoadModuleChecked<FLevelEditorModule>(TEXT("LevelEditor"));

	TSharedRef<FUICommandList> ExistingUICommandList = LevelEditorMoudle.GetGlobalLevelEditorActions();
	ExistingUICommandList->Append(CustomUICommands.ToSharedRef());
	
	TArray<FLevelEditorModule::FLevelViewportMenuExtender_SelectedActors>& LevelEditorMenuExtenders =
		LevelEditorMoudle.GetAllLevelViewportContextMenuExtenders();

	LevelEditorMenuExtenders.Add(
		FLevelEditorModule::FLevelViewportMenuExtender_SelectedActors::CreateRaw(
			this, &FSuperManagerModule::CustomLevelEditorMenuExtender));
}

TSharedRef<FExtender> FSuperManagerModule::CustomLevelEditorMenuExtender(const TSharedRef<FUICommandList> UICommandList, TArray<AActor*> SelectedActors)
{
	TSharedRef<FExtender>Extender = MakeShareable(new FExtender());

	if (SelectedActors.Num() > 0)
	{
		Extender->AddMenuExtension(
			TEXT("ActorOptions"),
			EExtensionHook::Before,
			UICommandList,
			FMenuExtensionDelegate::CreateRaw(this, &FSuperManagerModule::AddLevelEditorMenuEntry));
	}

	return Extender;
}

void FSuperManagerModule::AddLevelEditorMenuEntry(FMenuBuilder& MenuBuilder)
{
	MenuBuilder.AddMenuEntry
	(
		FText::FromString(TEXT("Lock Actor Selection")),
		FText::FromString(TEXT("Prevent actor from being selected")),
		FSlateIcon(FSuperManagerStyle::GetStyleSetName(), "LevelEditor.SelectionLock"),
		FExecuteAction::CreateRaw(this, &FSuperManagerModule::OnLockActorSelectionButtonClicked)
	);

	MenuBuilder.AddMenuEntry
	(
		FText::FromString(TEXT("Unlock All Actors Selection")),
		FText::FromString(TEXT("Remove the selection constraint on all actor")),
		FSlateIcon(FSuperManagerStyle::GetStyleSetName(), "LevelEditor.SelectionUnlock"),
		FExecuteAction::CreateRaw(this, &FSuperManagerModule::OnUnlockActorSelectionButtonClicked)
	);
}

void FSuperManagerModule::OnLockActorSelectionButtonClicked()
{
	if (!GetEditorActorSubsystem())return;

	TArray<AActor*>SelectedActors = WeakEditorActorSubsystem->GetSelectedLevelActors();

	if (SelectedActors.Num() == 0)
	{
		DebugHeader::ShowNotifyInfo(TEXT("No actor selected"));
		return;
	}

	FString CurrentLockedActorNames = TEXT("Locked selection for:");

	for (AActor* SelectedActor : SelectedActors)
	{
		if (!SelectedActor)continue;

		LockActorSelection(SelectedActor);

		WeakEditorActorSubsystem->SetActorSelectionState(SelectedActor, false);

		CurrentLockedActorNames.Append(TEXT("\n"));
		CurrentLockedActorNames.Append(SelectedActor->GetActorLabel());
	}

	RefreshSceneOutliner();

	DebugHeader::ShowNotifyInfo(CurrentLockedActorNames);
}

void FSuperManagerModule::OnUnlockActorSelectionButtonClicked()
{
	if (!GetEditorActorSubsystem())return;

	TArray<AActor*>AllActorsInLevel = WeakEditorActorSubsystem->GetAllLevelActors();
	TArray<AActor*>AllLockedActors;

	for (AActor* ActorInLevel : AllActorsInLevel)
	{
		if (!ActorInLevel)continue;

		if (CheckActorSelectionLocked(ActorInLevel))
		{
			AllLockedActors.Add(ActorInLevel);
		}
	}

	if (AllLockedActors.Num() == 0)
	{
		DebugHeader::ShowNotifyInfo(TEXT("No selection locked actor currently"));
		return;
	}

	FString UnlockedActorNames = TEXT("Lifted selection constraint for:");

	for (AActor* LockedActor : AllLockedActors)
	{
		UnlockActorSelection(LockedActor);

		UnlockedActorNames.Append(TEXT("\n"));
		UnlockedActorNames.Append(LockedActor->GetActorLabel());
	}

	RefreshSceneOutliner();

	DebugHeader::ShowNotifyInfo(UnlockedActorNames);
}

#pragma endregion

#pragma region SelectionLock

void FSuperManagerModule::InitCustomSelectionEvent()
{
	USelection* UserSelection = GEditor->GetSelectedActors();

	UserSelection->SelectObjectEvent.AddRaw(this, &FSuperManagerModule::OnActorSelected);
}

void FSuperManagerModule::OnActorSelected(UObject* SelectedObject)
{
	if (!GetEditorActorSubsystem())return;

	if (AActor* SelectedActor = Cast<AActor>(SelectedObject))
	{
		if (CheckActorSelectionLocked(SelectedActor))
		{
			WeakEditorActorSubsystem->SetActorSelectionState(SelectedActor, false);
		}
	}
}

void FSuperManagerModule::LockActorSelection(AActor* ActorToProcess)
{
	if (!ActorToProcess)return;

	if (!ActorToProcess->ActorHasTag(FName("Locked")))
	{
		ActorToProcess->Tags.Add(FName("Locked"));
	}
}

void FSuperManagerModule::UnlockActorSelection(AActor* ActorToProcess)
{
	if (!ActorToProcess)return;

	if (ActorToProcess->ActorHasTag(FName("Locked")))
	{
		ActorToProcess->Tags.Remove(FName("Locked"));
	}
}

void FSuperManagerModule::RefreshSceneOutliner()
{
	FLevelEditorModule& LevelEditorMoudle = FModuleManager::LoadModuleChecked<FLevelEditorModule>(TEXT("LevelEditor"));

	TSharedPtr<ISceneOutliner> SceneOutliner = LevelEditorMoudle.GetFirstLevelEditor()->GetSceneOutliner();

	if (SceneOutliner.IsValid())
	{
		SceneOutliner->FullRefresh();
	}
}

#pragma endregion

void FSuperManagerModule::InitCustomUICommands()
{
	CustomUICommands = MakeShareable(new FUICommandList());

	CustomUICommands->MapAction(
		FSuperManagerUICommands::Get().LockActorSelection, 
		FExecuteAction::CreateRaw(this, &FSuperManagerModule::LockSelectionHotKeyPressed));

	CustomUICommands->MapAction(
		FSuperManagerUICommands::Get().UnlockActorSelection,
		FExecuteAction::CreateRaw(this, &FSuperManagerModule::UnlockSelectionHotKeyPressed));
}

void FSuperManagerModule::LockSelectionHotKeyPressed()
{
	OnLockActorSelectionButtonClicked();
}

void FSuperManagerModule::UnlockSelectionHotKeyPressed()
{
	OnUnlockActorSelectionButtonClicked();
}

#pragma region SceneOutlinerColumnExtension

void FSuperManagerModule::InitSceneOutlinerColumnExtension()
{
	FSceneOutlinerModule& SceneOutlinerMoudle =
		FModuleManager::LoadModuleChecked<FSceneOutlinerModule>(TEXT("SceneOutliner"));

	FSceneOutlinerColumnInfo SelectionLockColumnInfo(
		ESceneOutlinerColumnVisibility::Visible,
		1,
		FCreateSceneOutlinerColumn::CreateRaw(this, &FSuperManagerModule::OnCreateSelectionLockColumn));

	SceneOutlinerMoudle.RegisterDefaultColumnType<FOutlinerSelectionLockColumn>(SelectionLockColumnInfo);
}

TSharedRef<ISceneOutlinerColumn> FSuperManagerModule::OnCreateSelectionLockColumn(ISceneOutliner& SceneOutliner)
{
	return MakeShareable(new FOutlinerSelectionLockColumn(SceneOutliner));
}

void FSuperManagerModule::UnRegisterSceneOutlinerColumnExtension()
{
	FSceneOutlinerModule& SceneOutlinerMoudle =
		FModuleManager::LoadModuleChecked<FSceneOutlinerModule>(TEXT("SceneOutliner"));

	SceneOutlinerMoudle.UnRegisterColumnType<FOutlinerSelectionLockColumn>();
}

#pragma endregion

bool FSuperManagerModule::GetEditorActorSubsystem()
{
	if (!WeakEditorActorSubsystem.IsValid())
	{
		WeakEditorActorSubsystem = GEditor->GetEditorSubsystem<UEditorActorSubsystem>();
	}

	return WeakEditorActorSubsystem.IsValid();
}

#pragma region ProcessDataForAdvanceDeletionTab

bool FSuperManagerModule::DeleteSingleAssetForAssetList(const FAssetData& AssetDataToDelete)
{
	TArray<FAssetData>AssetDatasToDelete;
	AssetDatasToDelete.Add(AssetDataToDelete);

	if (ObjectTools::DeleteAssets(AssetDatasToDelete) > 0)
	{
		return true;
	}

	return false;
}

bool FSuperManagerModule::DeleteMultipleAssetsForAssetList(const TArray<FAssetData>& AssetDatasToDelete)
{
	if (ObjectTools::DeleteAssets(AssetDatasToDelete) > 0)
	{
		return true;
	}

	return false;
}

void FSuperManagerModule::ListUnusedAssetsForAssetList(
	const TArray<TSharedPtr<FAssetData>>& AssetDatasToFilter,
	TArray<TSharedPtr<FAssetData>>& OutUnusedAssetDatas)
{
	OutUnusedAssetDatas.Empty();

	for (const TSharedPtr<FAssetData>& AssetData : AssetDatasToFilter)
	{
		TArray<FString>AssetReferencers = UEditorAssetLibrary::FindPackageReferencersForAsset(AssetData->ObjectPath.ToString());

		if (AssetReferencers.Num() == 0)
		{
			OutUnusedAssetDatas.Add(AssetData);
		}
	}
}

void FSuperManagerModule::ListSameNameAssetsForAssetList(
	const TArray<TSharedPtr<FAssetData>>& AssetDatasToFilter,
	TArray<TSharedPtr<FAssetData>>& OutSameNameAssetDatas)
{
	OutSameNameAssetDatas.Empty();

	TMultiMap<FString, TSharedPtr<FAssetData>>AssetDatasWithSameName;

	for (const TSharedPtr<FAssetData>& AssetData : AssetDatasToFilter)
	{
		AssetDatasWithSameName.Emplace(AssetData->AssetName.ToString(), AssetData);
	}

	for (const TSharedPtr<FAssetData>& AssetData : AssetDatasToFilter)
	{
		TArray<TSharedPtr<FAssetData>> OutAssetDatas;
		AssetDatasWithSameName.MultiFind(AssetData->AssetName.ToString(), OutAssetDatas);

		if (OutAssetDatas.Num() <= 1)continue;

		for (const TSharedPtr<FAssetData>& SameNameAssetData : OutAssetDatas)
		{
			if (SameNameAssetData.IsValid())
			{
				OutSameNameAssetDatas.AddUnique(SameNameAssetData);
			}
		}
	}
}

void FSuperManagerModule::SyncCBToClickedAssetForAssetList(const FString& AssetPath)
{
	TArray<FString> AssetPaths;
	AssetPaths.Add(AssetPath);

	UEditorAssetLibrary::SyncBrowserToObjects(AssetPaths);
}

#pragma endregion

bool FSuperManagerModule::CheckActorSelectionLocked(AActor* ActorToProcess)
{
	if (!ActorToProcess)return false;

	return ActorToProcess->ActorHasTag(FName("Locked"));
}

void FSuperManagerModule::ProcessLockingForOutliner(AActor* ActorToProcess, bool bShouldLock)
{
	if (!GetEditorActorSubsystem())return;

	WeakEditorActorSubsystem->SetActorSelectionState(ActorToProcess, !bShouldLock);

	if (bShouldLock)
	{
		LockActorSelection(ActorToProcess);
	}
	else
	{
		UnlockActorSelection(ActorToProcess);
	}
}

void FSuperManagerModule::FixupRedirectors()
{
	TArray<UObjectRedirector*>RedirectorsToFix;

	FAssetRegistryModule& AssetRegistryModule = FModuleManager::LoadModuleChecked<FAssetRegistryModule>(TEXT("AssetRegistry"));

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

	FAssetToolsModule& AssetToolsModule = FModuleManager::LoadModuleChecked<FAssetToolsModule>(TEXT("AssetTools"));

	AssetToolsModule.Get().FixupReferencers(RedirectorsToFix);
}

#undef LOCTEXT_NAMESPACE
	
IMPLEMENT_MODULE(FSuperManagerModule, SuperManager)