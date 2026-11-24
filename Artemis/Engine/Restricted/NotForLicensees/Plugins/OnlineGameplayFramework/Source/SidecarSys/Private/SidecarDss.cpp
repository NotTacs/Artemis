#include "pch.h"
#include "../Public/SidecarDss.h"

std::wstring SidecarDss::UrlEncode(const FString& Value)
{
	const std::wstring WideValue = *Value;
	const int32 Utf8Length = WideCharToMultiByte(CP_UTF8, 0, WideValue.c_str(), static_cast<int32>(WideValue.length()), nullptr, 0, nullptr, nullptr);
	std::string Utf8Value(Utf8Length, '\0');
	WideCharToMultiByte(CP_UTF8, 0, WideValue.c_str(), static_cast<int32>(WideValue.length()), Utf8Value.data(), Utf8Length, nullptr, nullptr);

	std::wstring Encoded;
	for (const unsigned char Char : Utf8Value)
	{
		if ((Char >= 'A' && Char <= 'Z') || (Char >= 'a' && Char <= 'z') || (Char >= '0' && Char <= '9') || Char == '-' || Char == '_' || Char == '.' || Char == '~')
		{
			Encoded += static_cast<wchar_t>(Char);
			continue;
		}

		wchar_t Escaped[4];
		swprintf_s(Escaped, L"%%%02X", Char);
		Encoded += Escaped;
	}

	return Encoded;
}

FString SidecarDss::FormatUrl(const FString& UrlTemplate, const FString& AppName, const FString& FilePath, bool bDownloadFile)
{
	const std::pair<std::wstring, std::wstring> Replacements[] =
	{
		{ L"`app_name", UrlEncode(AppName) },
		{ L"`file_path", UrlEncode(FilePath) },
		{ L"`dl", bDownloadFile ? L"true" : L"false" }
	};

	std::wstring Url = *UrlTemplate;
	for (const auto& [Placeholder, Value] : Replacements)
	{
		for (size_t Position = Url.find(Placeholder); Position != std::wstring::npos; Position = Url.find(Placeholder, Position + Value.length()))
		{
			Url.replace(Position, Placeholder.length(), Value);
		}
	}

	return FString(Url.c_str());
}

FSidecarFileInfo* SidecarDss::FindOrAddFileInfo(USidecarDss* __this, const FString& FileKey)
{
	static uint32 (*FCrc__Strihash_DEPRECATED)(int32 Len, const wchar_t* Data) = decltype(FCrc__Strihash_DEPRECATED)(InSDKUtils::GetImageBase() + 0xd62cf0);
	static uint8* (*FileInfoMap__FindByHash)(void* __this, uint32 KeyHash, const FString* Key) = decltype(FileInfoMap__FindByHash)(InSDKUtils::GetImageBase() + 0x50a7050);
	static int32* (*FileInfoMap__EmplaceByHash)(void* __this, int32* OutIndex, uint32 KeyHash, const FString* const* Key) = decltype(FileInfoMap__EmplaceByHash)(InSDKUtils::GetImageBase() + 0x50a6f18);

	const uint32 KeyHash = FCrc__Strihash_DEPRECATED(FileKey.Num() > 0 ? FileKey.Num() - 1 : 0, *FileKey);
	uint8* Pair = FileInfoMap__FindByHash(&__this->FileInfoMap, KeyHash, &FileKey);
	if (!Pair)
	{
		const FString* Key = &FileKey;
		int32 Index = INDEX_NONE;
		FileInfoMap__EmplaceByHash(&__this->FileInfoMap, &Index, KeyHash, &Key);
		Pair = *reinterpret_cast<uint8**>(&__this->FileInfoMap) + (static_cast<int64>(Index) << 7);
	}

	return reinterpret_cast<FSidecarFileInfo*>(Pair + sizeof(FString));
}

FHttpRequestPtr SidecarDss::CreateOnlineHttpRequest(USidecarDss* __this, const FString& Url)
{
	static FHttpRequestPtr* (*USidecarSys__CreateOnlineHttpRequest)(USidecarSys* __this, FHttpRequestPtr* OutRequest, const FString* Url) = decltype(USidecarSys__CreateOnlineHttpRequest)(InSDKUtils::GetImageBase() + 0x50ad160);

	FHttpRequestPtr HttpRequest;
	USidecarSys__CreateOnlineHttpRequest(Cast<USidecarSys>(__this->Outer), &HttpRequest, &Url);
	return HttpRequest;
}

void SidecarDss::SendRequest(USidecarDss* __this, const FHttpRequestPtr& HttpRequest)
{
	static void (*USidecarSys__SendRequest)(USidecarSys* __this, const FHttpRequestPtr* HttpRequest) = decltype(USidecarSys__SendRequest)(InSDKUtils::GetImageBase() + 0x50b622c);
	USidecarSys__SendRequest(Cast<USidecarSys>(__this->Outer), &HttpRequest);
}

void SidecarDss::DssCheckout(USidecarDss* __this, const FString& AppName, const FString& FilePath, bool bDownloadFile, const FOnDssFileComplete& CompletionDelegate)
{
	UE_LOG(LogSidecarDss, Log, TEXT("DssCheckout initiated for %s/%s"), *AppName, *FilePath);

	const FString FileKey = FString((std::wstring(*AppName) + L"/" + *FilePath).c_str());
	FSidecarFileInfo* FileInfo = FindOrAddFileInfo(__this, FileKey);
	if (FileInfo->bOperationPending)
	{
		UE_LOG(LogSidecarDss, Warning, TEXT("DssCheckout failed: file %s/%s has an operation pending already"), *AppName, *FilePath);
		CompletionDelegate.ExecuteIfBound(false, TArray<uint8>());
		return;
	}

	if (!FileInfo->bIsCheckedOut || FileInfo->CheckoutGuid.IsEmpty())
	{
		FileInfo->CheckoutGuid = UKismetGuidLibrary::Conv_GuidToString(UKismetGuidLibrary::NewGuid());
	}

	FHttpRequestPtr HttpRequest = CreateOnlineHttpRequest(__this, FormatUrl(__this->DssCheckoutUrl, AppName, FilePath, bDownloadFile));
	HttpRequest->SetVerb(FString(L"POST"));
	HttpRequest->SetHeader(FString(L"X-Epic-CheckoutGuid"), FileInfo->CheckoutGuid);
	FileInfo->bOperationPending = true;

	HttpRequest->OnProcessRequestComplete() = FHttpRequestCompleteDelegate::CreateWeakLambda(__this, [__this, FileKey, CompletionDelegate](FHttpRequestPtr Request, FHttpResponsePtr Response, bool bSucceeded)
	{
		FSidecarFileInfo* FileInfo = FindOrAddFileInfo(__this, FileKey);
		FileInfo->bOperationPending = false;

		const int32 ResponseCode = Response.IsValid() ? Response->GetResponseCode() : 0;
		if (!bSucceeded || ResponseCode != 200)
		{
			UE_LOG(LogSidecarDss, Warning, TEXT("DssCheckout failed: %s returned %d"), *FileKey, ResponseCode);
			CompletionDelegate.ExecuteIfBound(false, TArray<uint8>());
			return;
		}

		FileInfo->bIsCheckedOut = true;
		CompletionDelegate.ExecuteIfBound(true, Response->GetContent());
	});

	SendRequest(__this, HttpRequest);
}

void SidecarDss::DssDownload(USidecarDss* __this, const FString& AppName, const FString& FilePath, const FOnDssFileComplete& CompletionDelegate)
{
	UE_LOG(LogSidecarDss, Log, TEXT("DssDownload initiated for %s/%s"), *AppName, *FilePath);

	FHttpRequestPtr HttpRequest = CreateOnlineHttpRequest(__this, FormatUrl(__this->DssDownloadUrl, AppName, FilePath, true));
	HttpRequest->SetVerb(FString(L"GET"));

	HttpRequest->OnProcessRequestComplete() = FHttpRequestCompleteDelegate::CreateWeakLambda(__this, [AppName, FilePath, CompletionDelegate](FHttpRequestPtr Request, FHttpResponsePtr Response, bool bSucceeded)
	{
		const int32 ResponseCode = Response.IsValid() ? Response->GetResponseCode() : 0;
		if (bSucceeded && ResponseCode == 404)
		{
			CompletionDelegate.ExecuteIfBound(true, TArray<uint8>());
			return;
		}

		if (!bSucceeded || ResponseCode != 200)
		{
			UE_LOG(LogSidecarDss, Warning, TEXT("DssDownload failed: %s/%s returned %d"), *AppName, *FilePath, ResponseCode);
			CompletionDelegate.ExecuteIfBound(false, TArray<uint8>());
			return;
		}

		CompletionDelegate.ExecuteIfBound(true, Response->GetContent());
	});

	SendRequest(__this, HttpRequest);
}
