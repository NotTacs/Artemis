#pragma once
#include "CoreMinimal.h"
#include "../../../../Core/Public/Templates/SharedPointer.h"

class IHttpBase
{
public:
	virtual FString GetURL() const = 0;
	virtual FString GetURLParameter(const FString& ParameterName) const = 0;
	virtual FString GetHeader(const FString& HeaderName) const = 0;
	virtual TArray<FString> GetAllHeaders() const = 0;
	virtual FString GetContentType() const = 0;
	virtual int32 GetContentLength() const = 0;
	virtual const TArray<uint8>& GetContent() const = 0;
	virtual ~IHttpBase() = default;
};

class IHttpRequest;
class IHttpResponse;

namespace EHttpRequestStatus
{
	/**
	 * Enumerates the current state of an Http request
	 */
	enum Type
	{
		/** Has not been started via ProcessRequest() */
		NotStarted,
		/** Currently being ticked and processed */
		Processing,
		/** Finished but failed */
		Failed,
		/** Failed because it was unable to connect (safe to retry) */
		Failed_ConnectionError,
		/** Finished and was successful */
		Succeeded
	};

	/** @return the stringified version of the enum passed in */
	inline const TCHAR* ToString(EHttpRequestStatus::Type EnumVal)
	{
		switch (EnumVal)
		{
		case NotStarted:
		{
			return TEXT("NotStarted");
		}
		case Processing:
		{
			return TEXT("Processing");
		}
		case Failed:
		{
			return TEXT("Failed");
		}
		case Failed_ConnectionError:
		{
			return TEXT("ConnectionError");
		}
		case Succeeded:
		{
			return TEXT("Succeeded");
		}
		}
		return TEXT("");
	}

	inline bool IsFinished(const EHttpRequestStatus::Type Value)
	{
		return Value == Failed || Value == Failed_ConnectionError || Value == Succeeded;
	}
}

class IHttpRequest;

typedef TSharedPtr<IHttpRequest, ESPMode::ThreadSafe> FHttpRequestPtr;
typedef TSharedRef<IHttpRequest, ESPMode::ThreadSafe> FHttpRequestRef;
typedef TSharedPtr<IHttpResponse, ESPMode::ThreadSafe> FHttpResponsePtr;

DECLARE_DELEGATE_ThreeParams(FHttpRequestCompleteDelegate, FHttpRequestPtr, FHttpResponsePtr, bool);
DECLARE_DELEGATE_ThreeParams(FHttpRequestProgressDelegate, FHttpRequestPtr, int32, int32);
DECLARE_DELEGATE_ThreeParams(FHttpRequestHeaderReceivedDelegate, FHttpRequestPtr, const FString&, const FString&);

class IHttpRequest :
	public IHttpBase, public TSharedFromThis<IHttpRequest, ESPMode::ThreadSafe>
{
public:
	virtual FString GetVerb() const = 0;
	virtual void SetVerb(const FString& Verb) = 0;
	virtual void SetURL(const FString& URL) = 0;
	virtual void SetContent(const TArray<uint8>& ContentPayload) = 0;
	virtual void SetContent(TArray<uint8>&& ContentPayload) = 0;
	virtual void SetContentAsString(const FString& ContentString) = 0;
	virtual bool SetContentAsStreamedFile(const FString& Filename) = 0;
	virtual bool SetContentFromStream(TSharedRef<FArchive, ESPMode::ThreadSafe> Stream) = 0;
	virtual void SetHeader(const FString& HeaderName, const FString& HeaderValue) = 0;
	virtual void AppendToHeader(const FString& HeaderName, const FString& AdditionalHeaderValue) = 0;
	virtual void SetTimeout(float InTimeoutSecs) = 0;
	virtual void ClearTimeout() = 0;
	virtual TOptional<float> GetTimeout() const = 0;
	virtual bool ProcessRequest() = 0;
	virtual FHttpRequestCompleteDelegate& OnProcessRequestComplete() = 0;
	virtual FHttpRequestProgressDelegate& OnRequestProgress() = 0;
	virtual FHttpRequestHeaderReceivedDelegate& OnHeaderReceived() = 0;
};

class IHttpResponse : public IHttpBase
{
public:
	virtual int32 GetResponseCode() const = 0;
	virtual FString GetContentAsString() const = 0;
};
