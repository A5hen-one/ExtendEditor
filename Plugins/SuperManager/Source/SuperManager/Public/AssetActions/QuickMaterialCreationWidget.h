// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "EditorUtilityWidget.h"
#include "QuickMaterialCreationWidget.generated.h"

UENUM(BlueprintType)
enum class EChannelPackingType :uint8
{
	ECPT_NoChannelPackingType UMETA(DisplayName = "NoChannelPackingType"),
	ECPT_OcculusionRoughnessMetallic UMETA(DisplayName = "OcculusionRoughnessMetallic"),
	ECPT_Max UMETA(DisplayName = "DefaultMax")
};
/**
 * 
 */
UCLASS()
class SUPERMANAGER_API UQuickMaterialCreationWidget : public UEditorUtilityWidget
{
	GENERATED_BODY()

public:

#pragma region QuickMaterialCreation
	
	UFUNCTION(BlueprintCallable, Category = "Create Material From Selected Textures")
	void CreateMaterialFromSelectedTextures();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Create Material From Selected Textures")
	EChannelPackingType ChannelPackingType = EChannelPackingType::ECPT_NoChannelPackingType;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Create Material From Selected Textures")
	bool bCustomMaterialName = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, meta = (EditCondition = "bCustomMaterialName"), Category = "Create Material From Selected Textures")
	FString MaterialName = TEXT("M_");

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Create Material From Selected Textures")
	bool bCreateMaterialInstance = false;

#pragma endregion

#pragma region SupportedTextureNames

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Supported Texture Names")
	TArray<FString> BaseColorArray = {
		TEXT("_BaseColor"),
		TEXT("_Albedo"),
		TEXT("_Diffuse"),
		TEXT("_diff")
	};

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Supported Texture Names")
	TArray<FString> MetallicArray = {
		TEXT("_Metallic"),
		TEXT("_metal")
	};

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Supported Texture Names")
	TArray<FString> RoughnessArray = {
		TEXT("_Roughness"),
		TEXT("_RoughnessMap"),
		TEXT("_rough")
	};

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Supported Texture Names")
	TArray<FString> NormalArray = {
		TEXT("_Normal"),
		TEXT("_NormalMap"),
		TEXT("_nor")
	};

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Supported Texture Names")
	TArray<FString> AmbientOcclusionArray = {
		TEXT("_AmbientOcclusion"),
		TEXT("_AmbientOcclusionMap"),
		TEXT("_AO")
	};

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Supported Texture Names")
	TArray<FString> ORMArray = {
		TEXT("_arm"),
		TEXT("_OcclusionRoughnessMetallic"),
		TEXT("_ORM")
	};

#pragma endregion

private:

#pragma region QuickMaterialCreationCore

	bool ProcessSelectedData(
		const TArray<FAssetData>& SelectedDatas,
		TArray<UTexture2D*>& OutSelectedTextures,
		FString& SelectedDatasPackagePath);

	bool CheckIsNameUsed(const FString& FolderPathToCheck, const FString& MAterialNameToCheck);

	UMaterial* CreateMaterialAsset(const FString& NewMaterialName,const FString& PathToPutMaterial);
	class UMaterialInstance* CreateMaterialInstance(UMaterial* CreatedMaterial, FString NewMIName, const FString& PathToPutMI);

	void Default_CreateMaterialNodes(UTexture* SelectedTexture, UMaterial* CreatedMaterial, int32& PinConnectedCount);
	void ORM_CreateMaterialNodes(UTexture* SelectedTexture, UMaterial* CreatedMaterial, int32& PinConnectedCount);

#pragma endregion

#pragma region CreateMaterialNodesConnectPins

	bool TryConnectBaseColor(class UMaterialExpressionTextureSample* TextureSampleNode, UTexture* SelectedTexture, UMaterial* CreatedMaterial);
	bool TryConnectMetallic(class UMaterialExpressionTextureSample* TextureSampleNode, UTexture* SelectedTexture, UMaterial* CreatedMaterial);
	bool TryConnectRoughness(class UMaterialExpressionTextureSample* TextureSampleNode, UTexture* SelectedTexture, UMaterial* CreatedMaterial);
	bool TryConnectNormal(class UMaterialExpressionTextureSample* TextureSampleNode, UTexture* SelectedTexture, UMaterial* CreatedMaterial);
	bool TryConnectAO(class UMaterialExpressionTextureSample* TextureSampleNode, UTexture* SelectedTexture, UMaterial* CreatedMaterial);

	bool TryConnectORM(class UMaterialExpressionTextureSample* TextureSampleNode, UTexture* SelectedTexture, UMaterial* CreatedMaterial);

#pragma endregion
};