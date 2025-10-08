// Fill out your copyright notice in the Description page of Project Settings.


#include "AssetActions/QuickMaterialCreationWidget.h"
#include "DebugHeader.h"//
#include "EditorUtilityLibrary.h"//
#include "EditorAssetLibrary.h"//
#include "AssetToolsModule.h"//

#include "Materials/MaterialExpressionTextureSample.h"//

#include "Factories/MaterialFactoryNew.h"//

#include "Factories/MaterialInstanceConstantFactoryNew.h"//
#include "Materials/MaterialInstanceConstant.h"//

#pragma region QuickMaterialCreationCore

void UQuickMaterialCreationWidget::CreateMaterialFromSelectedTextures()
{
	if (bCustomMaterialName)
	{
		if (MaterialName.IsEmpty() || MaterialName.Equals(TEXT("M_")))
		{
			DebugHeader::ShowMsgDialog(EAppMsgType::Ok, TEXT("Please enter a valid name"));
		}
	}

	TArray<FAssetData>SelectedAssetDatas = UEditorUtilityLibrary::GetSelectedAssetData();
	TArray<UTexture2D*>SelectedTextures;
	FString SelectedTextureFolderPath;

	int32 PinsConnectedCount = 0;

	if (!ProcessSelectedData(SelectedAssetDatas, SelectedTextures, SelectedTextureFolderPath))
	{
		MaterialName = TEXT("M_");
		return;
	}

	if (CheckIsNameUsed(SelectedTextureFolderPath, MaterialName))
	{
		MaterialName = TEXT("M_");
		return;
	}

	UMaterial* CreatedMaterial = CreateMaterialAsset(MaterialName, SelectedTextureFolderPath);

	if (!CreatedMaterial)
	{
		DebugHeader::ShowMsgDialog(EAppMsgType::Ok, TEXT("Failed to create material"));
		MaterialName = TEXT("M_");
		return;
	}

	for (UTexture* SelectedTexture : SelectedTextures)
	{
		if (!SelectedTexture)continue;

		switch (ChannelPackingType)
		{
		case EChannelPackingType::ECPT_NoChannelPackingType:
			Default_CreateMaterialNodes(SelectedTexture, CreatedMaterial, PinsConnectedCount);
			break;

		case EChannelPackingType::ECPT_OcculusionRoughnessMetallic:
			ORM_CreateMaterialNodes(SelectedTexture, CreatedMaterial, PinsConnectedCount);
			break;

		case EChannelPackingType::ECPT_Max:

			break;
		}
	}

	if (PinsConnectedCount > 0)
	{
		DebugHeader::ShowNotifyInfo(TEXT("Successfully connected ")
			+ FString::FromInt(PinsConnectedCount) + (TEXT(" pins")));
	}

	if (bCreateMaterialInstance)
	{
		CreateMaterialInstance(CreatedMaterial, MaterialName, SelectedTextureFolderPath);
	}

	MaterialName = TEXT("M_");
}

#pragma region QuickMaterialCreation

bool UQuickMaterialCreationWidget::ProcessSelectedData(
	const TArray<FAssetData>& SelectedAssetDatas,
	TArray<UTexture2D*>& OutSelectedTextures,
	FString& SelectedDatasPackagePath)
{
	if (SelectedAssetDatas.Num() == 0)
	{
		DebugHeader::ShowMsgDialog(EAppMsgType::Ok, TEXT("No texture selected"));
		return false;
	}

	bool bMaterialNameSet = false;

	for (const FAssetData& AssetData : SelectedAssetDatas)
	{
		UObject* DataAsset = AssetData.GetAsset();

		if (!DataAsset)continue;

		UTexture2D* Texture = Cast<UTexture2D>(DataAsset);

		if (!Texture)
		{
			DebugHeader::ShowMsgDialog(
				EAppMsgType::Ok, TEXT("Please select only textures\n") +
				DataAsset->GetName() + TEXT(" is not a texture"));
			return false;
		}

		OutSelectedTextures.Add(Texture);

		if (SelectedDatasPackagePath.IsEmpty())
		{
			SelectedDatasPackagePath = AssetData.PackagePath.ToString();
		}

		if (bCustomMaterialName && bMaterialNameSet)
		{
			MaterialName = AssetData.AssetName.ToString();
			MaterialName.RemoveFromStart(TEXT("T_"));
			MaterialName.InsertAt(0, TEXT("M_"));
			bMaterialNameSet = true;
		}
	}

	return true;
}

bool UQuickMaterialCreationWidget::CheckIsNameUsed(const FString& FolderPathToCheck, const FString& MaterialNameToCheck)
{
	TArray<FString> ExistingAssetPaths = UEditorAssetLibrary::ListAssets(FolderPathToCheck, false);

	for (const FString& ExistingAssetPath : ExistingAssetPaths)
	{
		const FString ExistingAssetName = FPaths::GetBaseFilename(ExistingAssetPath);

		if (ExistingAssetName.Equals(MaterialNameToCheck))
		{
			DebugHeader::ShowMsgDialog(EAppMsgType::Ok, MaterialNameToCheck +
				TEXT(" is already used by asset"));

			return true;
		}
	}

	return false;
}

UMaterial* UQuickMaterialCreationWidget::CreateMaterialAsset(const FString& NewMaterialName, const FString& PathToPutMaterial)
{
	FAssetToolsModule& AssetToolsMoudle = FModuleManager::Get().LoadModuleChecked<FAssetToolsModule>("AssetTools");

	UMaterialFactoryNew* MaterialFactory = NewObject<UMaterialFactoryNew>();

	UObject* CreatedObject = AssetToolsMoudle.Get().CreateAsset(
		NewMaterialName,
		PathToPutMaterial,
		UMaterial::StaticClass(),
		MaterialFactory);

	return Cast<UMaterial>(CreatedObject);
}

UMaterialInstance* UQuickMaterialCreationWidget::CreateMaterialInstance(UMaterial* CreatedMaterial, FString NewMIName, const FString& PathToPutMI)
{
	NewMIName.RemoveFromStart(TEXT("M_"));
	NewMIName.InsertAt(0, TEXT("MI_"));

	FAssetToolsModule& AssetToolsMoudle = FModuleManager::Get().LoadModuleChecked<FAssetToolsModule>("AssetTools");

	UMaterialInstanceConstantFactoryNew* MIFactory = NewObject<UMaterialInstanceConstantFactoryNew>();

	UObject* CreatedObject = AssetToolsMoudle.Get().CreateAsset(
		NewMIName,
		PathToPutMI,
		UMaterialInstanceConstant::StaticClass(),
		MIFactory);

	if (UMaterialInstanceConstant* CreatedMI = Cast<UMaterialInstanceConstant>(CreatedObject))
	{
		CreatedMI->SetParentEditorOnly(CreatedMaterial);
		CreatedMI->PostEditChange();

		CreatedMaterial->PostEditChange();

		return CreatedMI;
	}

	return nullptr;
}

void UQuickMaterialCreationWidget::Default_CreateMaterialNodes(UTexture* SelectedTexture, UMaterial* CreatedMaterial, int32& PinConnectedCount)
{
	UMaterialExpressionTextureSample* TextureSampleNode = NewObject<UMaterialExpressionTextureSample>(CreatedMaterial);

	if (!TextureSampleNode)return;

	if (!CreatedMaterial->HasBaseColorConnected())
	{
		if (TryConnectBaseColor(TextureSampleNode, SelectedTexture, CreatedMaterial))
		{
			++PinConnectedCount;
			return;
		}
	}

	if (!CreatedMaterial->HasMetallicConnected())
	{
		if (TryConnectMetallic(TextureSampleNode, SelectedTexture, CreatedMaterial))
		{
			++PinConnectedCount;
			return;
		}
	}

	if (!CreatedMaterial->HasRoughnessConnected())
	{
		if (TryConnectRoughness(TextureSampleNode, SelectedTexture, CreatedMaterial))
		{
			++PinConnectedCount;
			return;
		}
	}

	if (!CreatedMaterial->HasNormalConnected())
	{
		if (TryConnectNormal(TextureSampleNode, SelectedTexture, CreatedMaterial))
		{
			++PinConnectedCount;
			return;
		}
	}

	if (!CreatedMaterial->HasAmbientOcclusionConnected())
	{
		if (TryConnectAO(TextureSampleNode, SelectedTexture, CreatedMaterial))
		{
			++PinConnectedCount;
			return;
		}
	}

	DebugHeader::Print(TEXT("Failed to connect the texture: ") + SelectedTexture->GetName(), FColor::Red);
}

void UQuickMaterialCreationWidget::ORM_CreateMaterialNodes(UTexture* SelectedTexture, UMaterial* CreatedMaterial, int32& PinConnectedCount)
{
	UMaterialExpressionTextureSample* TextureSampleNode = NewObject<UMaterialExpressionTextureSample>(CreatedMaterial);

	if (!TextureSampleNode)return;

	if (!CreatedMaterial->HasBaseColorConnected())
	{
		if (TryConnectBaseColor(TextureSampleNode, SelectedTexture, CreatedMaterial))
		{
			++PinConnectedCount;
			return;
		}
	}

	if (!CreatedMaterial->HasNormalConnected())
	{
		if (TryConnectNormal(TextureSampleNode, SelectedTexture, CreatedMaterial))
		{
			++PinConnectedCount;
			return;
		}
	}

	if (!CreatedMaterial->HasRoughnessConnected())
	{
		if (TryConnectORM(TextureSampleNode, SelectedTexture, CreatedMaterial))
		{
			PinConnectedCount += 3;
			return;
		}
	}
}

#pragma endregion

#pragma region CreateMaterialNodesConnectPins

bool UQuickMaterialCreationWidget::TryConnectBaseColor(
	UMaterialExpressionTextureSample* TextureSampleNode,
	UTexture* SelectedTexture,
	UMaterial* CreatedMaterial)
{
	for (const FString& BaseColorName : BaseColorArray)
	{
		if (SelectedTexture->GetName().Contains(BaseColorName))
		{
			TextureSampleNode->Texture = SelectedTexture;

			CreatedMaterial->GetExpressionCollection().AddExpression(TextureSampleNode);
			CreatedMaterial->GetExpressionInputForProperty(MP_BaseColor)->Connect(0, TextureSampleNode);
			CreatedMaterial->PostEditChange();

			TextureSampleNode->MaterialExpressionEditorX -= 600;

			return true;
		}
	}

	return false;
}

bool UQuickMaterialCreationWidget::TryConnectMetallic(
	UMaterialExpressionTextureSample* TextureSampleNode,
	UTexture* SelectedTexture,
	UMaterial* CreatedMaterial)
{
	for (const FString& MetallicName : MetallicArray)
	{
		if (SelectedTexture->GetName().Contains(MetallicName))
		{
			SelectedTexture->CompressionSettings = TextureCompressionSettings::TC_Default;
			SelectedTexture->SRGB = false;
			SelectedTexture->PostEditChange();

			TextureSampleNode->Texture = SelectedTexture;
			TextureSampleNode->SamplerType = EMaterialSamplerType::SAMPLERTYPE_LinearColor;

			CreatedMaterial->GetExpressionCollection().AddExpression(TextureSampleNode);
			CreatedMaterial->GetExpressionInputForProperty(MP_Metallic)->Connect(0, TextureSampleNode);
			CreatedMaterial->PostEditChange();

			TextureSampleNode->MaterialExpressionEditorX -= 600;
			TextureSampleNode->MaterialExpressionEditorY += 240;

			return true;
		}
	}

	return false;
}

bool UQuickMaterialCreationWidget::TryConnectRoughness(
	UMaterialExpressionTextureSample* TextureSampleNode,
	UTexture* SelectedTexture,
	UMaterial* CreatedMaterial)
{
	for (const FString& RoughnessName : RoughnessArray)
	{
		if (SelectedTexture->GetName().Contains(RoughnessName))
		{
			SelectedTexture->CompressionSettings = TextureCompressionSettings::TC_Default;
			SelectedTexture->SRGB = false;
			SelectedTexture->PostEditChange();

			TextureSampleNode->Texture = SelectedTexture;
			TextureSampleNode->SamplerType = EMaterialSamplerType::SAMPLERTYPE_LinearColor;

			CreatedMaterial->GetExpressionCollection().AddExpression(TextureSampleNode);
			CreatedMaterial->GetExpressionInputForProperty(MP_Roughness)->Connect(0, TextureSampleNode);
			CreatedMaterial->PostEditChange();

			TextureSampleNode->MaterialExpressionEditorX -= 600;
			TextureSampleNode->MaterialExpressionEditorY += 480;

			return true;
		}
	}

	return false;
}

bool UQuickMaterialCreationWidget::TryConnectNormal(
	UMaterialExpressionTextureSample* TextureSampleNode,
	UTexture* SelectedTexture,
	UMaterial* CreatedMaterial)
{
	for (const FString& NormalName : NormalArray)
	{
		if (SelectedTexture->GetName().Contains(NormalName))
		{
			TextureSampleNode->Texture = SelectedTexture;
			TextureSampleNode->SamplerType = EMaterialSamplerType::SAMPLERTYPE_Normal;

			CreatedMaterial->GetExpressionCollection().AddExpression(TextureSampleNode);
			CreatedMaterial->GetExpressionInputForProperty(MP_Normal)->Connect(0, TextureSampleNode);
			CreatedMaterial->PostEditChange();

			TextureSampleNode->MaterialExpressionEditorX -= 600;
			TextureSampleNode->MaterialExpressionEditorY += 720;

			return true;
		}
	}

	return false;
}

bool UQuickMaterialCreationWidget::TryConnectAO(
	UMaterialExpressionTextureSample* TextureSampleNode,
	UTexture* SelectedTexture,
	UMaterial* CreatedMaterial)
{
	for (const FString& AOName : AmbientOcclusionArray)
	{
		if (SelectedTexture->GetName().Contains(AOName))
		{
			SelectedTexture->CompressionSettings = TextureCompressionSettings::TC_Masks;
			SelectedTexture->SRGB = false;
			SelectedTexture->PostEditChange();

			TextureSampleNode->Texture = SelectedTexture;
			TextureSampleNode->SamplerType = EMaterialSamplerType::SAMPLERTYPE_Masks;

			CreatedMaterial->GetExpressionCollection().AddExpression(TextureSampleNode);
			CreatedMaterial->GetExpressionInputForProperty(MP_AmbientOcclusion)->Connect(0, TextureSampleNode);
			CreatedMaterial->PostEditChange();

			TextureSampleNode->MaterialExpressionEditorX -= 600;
			TextureSampleNode->MaterialExpressionEditorY += 960;

			return true;
		}
	}

	return false;
}

bool UQuickMaterialCreationWidget::TryConnectORM(
	UMaterialExpressionTextureSample* TextureSampleNode,
	UTexture* SelectedTexture,
	UMaterial* CreatedMaterial)
{
	for (const FString& ORMName : ORMArray)
	{
		if (SelectedTexture->GetName().Contains(ORMName))
		{
			SelectedTexture->CompressionSettings = TextureCompressionSettings::TC_Masks;
			SelectedTexture->SRGB = false;
			SelectedTexture->PostEditChange();

			TextureSampleNode->Texture = SelectedTexture;
			TextureSampleNode->SamplerType = EMaterialSamplerType::SAMPLERTYPE_Masks;

			CreatedMaterial->GetExpressionCollection().AddExpression(TextureSampleNode);
			CreatedMaterial->GetExpressionInputForProperty(MP_AmbientOcclusion)->Connect(1, TextureSampleNode);
			CreatedMaterial->GetExpressionInputForProperty(MP_Roughness)->Connect(2, TextureSampleNode);
			CreatedMaterial->GetExpressionInputForProperty(MP_Metallic)->Connect(3, TextureSampleNode);
			CreatedMaterial->PostEditChange();

			TextureSampleNode->MaterialExpressionEditorX -= 600;
			TextureSampleNode->MaterialExpressionEditorY += 960;
		}
	}

	return false;
}

#pragma endregion