#pragma once
#include "CoreMinimal.h"
#include "Engine/Source/Runtime/Online/HTTP/Public/Interfaces/IHttpRequest.h"

DECLARE_DELEGATE_TwoParams(FOnDssFileComplete, bool, const TArray<uint8>&);

class SidecarDss
{
private:
	static std::wstring UrlEncode(const FString& Value);
	static FString FormatUrl(const FString& UrlTemplate, const FString& AppName, const FString& FilePath, bool bDownloadFile);
	static FSidecarFileInfo* FindOrAddFileInfo(USidecarDss* __this, const FString& FileKey);
	static FHttpRequestPtr CreateOnlineHttpRequest(USidecarDss* __this, const FString& Url);
	static void SendRequest(USidecarDss* __this, const FHttpRequestPtr& HttpRequest);
public:
	static void DssCheckout(USidecarDss* __this, const FString& AppName, const FString& FilePath, bool bDownloadFile, const FOnDssFileComplete& CompletionDelegate);
	static void DssDownload(USidecarDss* __this, const FString& AppName, const FString& FilePath, const FOnDssFileComplete& CompletionDelegate);
};
