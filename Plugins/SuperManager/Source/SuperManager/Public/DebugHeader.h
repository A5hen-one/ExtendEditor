#pragma once

#include "Misc/MessageDialog.h"//
#include "Widgets/Notifications/SNotificationList.h"//
#include "FrameWork/Notifications/NotificationManager.h"//

namespace DebugHeader
{
	static void Print(const FString& Message, FColor Color)
	{
		if (GEngine)
		{
			GEngine->AddOnScreenDebugMessage(-1, 5.f, Color, Message);
		}
	}

	static void PrintLog(const FString& Message)
	{
		UE_LOG(LogTemp, Warning, TEXT("%s"), *Message);
	}

	static EAppReturnType::Type ShowMsgDialog(EAppMsgType::Type MsgType, const FString& Message, bool bShowMsgAsWarning = true)
	{
		if (bShowMsgAsWarning)
		{
			FText MsgTitle = FText::FromString(TEXT("Warning"));

			return FMessageDialog::Open(MsgType, FText::FromString(Message), MsgTitle);
		}
		else
		{
			return FMessageDialog::Open(MsgType, FText::FromString(Message));
		}
	}

	static void ShowNotifyInfo(const FString& Message)
	{
		FNotificationInfo Info(FText::FromString(Message));
		Info.bUseLargeFont = true;
		Info.FadeOutDuration = 3.f;

		FSlateNotificationManager::Get().AddNotification(Info);
	}
}