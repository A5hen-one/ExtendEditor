// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Modules/ModuleManager.h"

class FSuperManagerModule : public IModuleInterface
{
public:

	/** IModuleInterface implementation */
	virtual void StartupModule() override;
	virtual void ShutdownModule() override;

private:

#pragma region ContentBrowserMenuExtention

	void InitCBMenuExtention();

	TSharedRef<FExtender>CustomCBMenuExtender(const TArray<FString>& SelectedPaths);

	void AddCBMenuEntry(class FMenuBuilder& MenuBuilder);

	void OnDeleteUnusedAssetsButtonClicked();
	void OnDeleteEmptyFoldersButtonClicked();
	void OnAdvanceDeletionButtonClicked();

	TArray<FString>FolderPathsSelected;

#pragma endregion

#pragma region CustomEditorTab

	void RegisterAdvanceDeletionTab();

	TSharedRef<SDockTab> OnSpawnAdvanceDeletionTab(const FSpawnTabArgs& SpawnTabArgs);

	TSharedPtr<SDockTab>ConstructedDockTab;

	void OnAdvanceDeletionTabClosed(TSharedRef<SDockTab> TabToClose);

	TArray<TSharedPtr<FAssetData>> GetAllAssetDatasUnderSelectedFolder();

#pragma endregion

#pragma region LevelEditorMenuExtention

	void InitLevelEditorMenuExtention();

	TSharedRef<FExtender> CustomLevelEditorMenuExtender(const TSharedRef<FUICommandList> UICommandList, TArray<AActor*> SelectedActors);

	void AddLevelEditorMenuEntry(class FMenuBuilder& MenuBuilder);

	void OnLockActorSelectionButtonClicked();
	void OnUnlockActorSelectionButtonClicked();

#pragma endregion

#pragma region SelectionLock

	void InitCustomSelectionEvent();

	void OnActorSelected(UObject* SelectedObject);

	void LockActorSelection(AActor* ActorToProcess);
	void UnlockActorSelection(AActor* ActorToProcess);

	void RefreshSceneOutliner();

#pragma endregion

#pragma region CustomEditorUICommands

	TSharedPtr<FUICommandList>CustomUICommands;

	void InitCustomUICommands();

	void LockSelectionHotKeyPressed();
	void UnlockSelectionHotKeyPressed();

#pragma endregion

#pragma region SceneOutlinerColumnExtension

	void InitSceneOutlinerColumnExtension();

	TSharedRef<class ISceneOutlinerColumn> OnCreateSelectionLockColumn(class ISceneOutliner& SceneOutliner);

	void UnRegisterSceneOutlinerColumnExtension();

#pragma endregion

	TWeakObjectPtr<class UEditorActorSubsystem> WeakEditorActorSubsystem;

	bool GetEditorActorSubsystem();

public:

#pragma region ProcessDataForAdvanceDeletionTab

	bool DeleteSingleAssetForAssetList(const FAssetData& AssetDataToDelete);

	bool DeleteMultipleAssetsForAssetList(const TArray<FAssetData>& AssetDatasToDelete);

	void ListUnusedAssetsForAssetList(const TArray<TSharedPtr<FAssetData>>& AssetDatasToFilter, TArray<TSharedPtr<FAssetData>>& OutUnusedAssetDatas);

	void ListSameNameAssetsForAssetList(const TArray<TSharedPtr<FAssetData>>& AssetDatasToFilter, TArray<TSharedPtr<FAssetData>>& OutSameNameAssetDatas);

	void SyncCBToClickedAssetForAssetList(const FString& AssetPath);

#pragma endregion

	bool CheckActorSelectionLocked(AActor* ActorToProcess);
	void ProcessLockingForOutliner(AActor* ActorToProcess, bool bShouldLock);

	void FixupRedirectors();
};