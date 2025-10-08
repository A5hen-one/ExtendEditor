// Fill out your copyright notice in the Description page of Project Settings.


#include "ActorActions/QuickActorActionsWidget.h"
#include "Subsystems/EditorActorSubsystem.h"//
#include "DebugHeader.h"//

#pragma region ActorBatchSelection

void UQuickActorActionsWidget::SelectAllActorsWithSimilarName()
{
	if (!GetEditorActorSubsystem())return;

	TArray<AActor*>SelectedActors = EditorActorSubsystem->GetSelectedLevelActors();
	int32 SelectionCount = 0;

	if (SelectedActors.Num() == 0)
	{
		DebugHeader::ShowNotifyInfo(TEXT("No actor selected"));
		return;
	}

	if (SelectedActors.Num() > 1)
	{
		DebugHeader::ShowNotifyInfo(TEXT("You can only select one actor"));
		return;
	}

	FString SelectedActorName = SelectedActors[0]->GetActorLabel();
	const FString NameToSearch = SelectedActorName.LeftChop(4);

	TArray<AActor*>AllActors = EditorActorSubsystem->GetAllLevelActors();

	for (AActor* Actor : AllActors)
	{
		if (!Actor)continue;

		if (Actor->GetActorLabel().Contains(NameToSearch, SearchCase))
		{
			EditorActorSubsystem->SetActorSelectionState(Actor, true);
			++SelectionCount;
		}
	}

	if (SelectionCount > 0)
	{
		DebugHeader::ShowNotifyInfo(TEXT("Successfully selected ") +
			FString::FromInt(SelectionCount) + TEXT(" actors"));
	}
	else
	{
		DebugHeader::ShowNotifyInfo(TEXT("No actor with similar name found"));
	}
}

#pragma endregion

#pragma region ActorBatchDuplication

void UQuickActorActionsWidget::DuplicateActors()
{
	if (!GetEditorActorSubsystem())return;

	TArray<AActor*>SelectedActors = EditorActorSubsystem->GetSelectedLevelActors();
	int32 DuplicationCount = 0;

	if(SelectedActors.Num() == 0)
	{
		DebugHeader::ShowNotifyInfo(TEXT("No actor selected"));
		return;
	}

	if (NumberOfDuplicates <= 0 || OffsetDist == 0)
	{
		DebugHeader::ShowNotifyInfo(TEXT("Did not specify a number of duplications or an offset distance"));
		return;
	}

	for (AActor* Actor : SelectedActors)
	{
		if (!Actor)continue;

		for (int32 i = 0; i < NumberOfDuplicates; ++i)
		{
			AActor* DuplicatedActor = EditorActorSubsystem->DuplicateActor(Actor, GetWorld());

			if (!DuplicatedActor)continue;

			float Offset = (1 + i) * OffsetDist;

			switch (AxisForDuplication)
			{
			case EDuplicationAxis::EDA_XAxis:
				DuplicatedActor->AddActorWorldOffset(FVector(Offset, 0.f, 0.f));
				break;

			case EDuplicationAxis::EDA_YAxis:
				DuplicatedActor->AddActorWorldOffset(FVector(0.f, Offset, 0.f));
				break;

			case EDuplicationAxis::EDA_ZAxis:
				DuplicatedActor->AddActorWorldOffset(FVector(0.f, 0.f, Offset));
				break;

			case EDuplicationAxis::EDA_Max:

				break;
			}

			EditorActorSubsystem->SetActorSelectionState(DuplicatedActor, true);
			++DuplicationCount;
		}
	}

	if (DuplicationCount > 0)
	{
		DebugHeader::ShowNotifyInfo(TEXT("Successfully duplicated ") +
			FString::FromInt(DuplicationCount) + TEXT(" actors"));
	}
}

#pragma endregion

#pragma region RandomizeActorTransform

void UQuickActorActionsWidget::RandomizeActorTransform()
{
	bool bConditionNotSet =
		!RandomActorRotation.bRandomizeRotYaw &&
		!RandomActorRotation.bRandomizeRotPitch &&
		!RandomActorRotation.bRandomizeRotRoll &&
		!bRandomizeScale &&
		!bRandomizeOffset;

	if (bConditionNotSet)
	{
		DebugHeader::ShowNotifyInfo(TEXT("No variation condition specified"));
		return;
	}

	if (!GetEditorActorSubsystem())return;

	TArray<AActor*>SelectedActors = EditorActorSubsystem->GetSelectedLevelActors();
	int32 RotationCount = 0;

	if (SelectedActors.Num() == 0)
	{
		DebugHeader::ShowNotifyInfo(TEXT("No actor selected"));
		return;
	}

	for (AActor* SelectedActor : SelectedActors)
	{
		if (!SelectedActor) continue;

		if (RandomActorRotation.bRandomizeRotYaw)
		{
			const float RandomRotYawValue = FMath::RandRange(RandomActorRotation.RotYawMin, RandomActorRotation.RotYawMax);

			SelectedActor->AddActorWorldRotation(FRotator(0.f, RandomRotYawValue, 0.f));
		}

		if (RandomActorRotation.bRandomizeRotPitch)
		{
			const float RandomRotPitchValue = FMath::RandRange(RandomActorRotation.RotPitchMin, RandomActorRotation.RotPitchMax);

			SelectedActor->AddActorWorldRotation(FRotator(RandomRotPitchValue, 0.f, 0.f));
		}

		if (RandomActorRotation.bRandomizeRotRoll)
		{
			const float RandomRotRollValue = FMath::RandRange(RandomActorRotation.RotRollMin, RandomActorRotation.RotRollMax);

			SelectedActor->AddActorWorldRotation(FRotator(0.f, 0.f, RandomRotRollValue));
		}

		if (bRandomizeScale)
		{
			SelectedActor->SetActorScale3D(FVector(FMath::RandRange(ScaleMin, ScaleMax)));
		}

		if (bRandomizeOffset)
		{
			float RandomOffsetValue = FMath::RandRange(OffsetMin, OffsetMax);

			SelectedActor->AddActorWorldOffset(FVector(RandomOffsetValue, RandomOffsetValue, 0.f));
		}

		++RotationCount;
	}

	if (RotationCount > 0)
	{
		DebugHeader::ShowNotifyInfo(TEXT("Successfully set ") +
			FString::FromInt(RotationCount) + TEXT(" actors"));
	}
}

#pragma endregion

bool UQuickActorActionsWidget::GetEditorActorSubsystem()
{
	if (!EditorActorSubsystem)
	{
		EditorActorSubsystem = GEditor->GetEditorSubsystem<UEditorActorSubsystem>();
	}

	return EditorActorSubsystem != nullptr;
}