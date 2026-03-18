// UE5 IoT Bridge — HttpServiceActor
// Sends HTTP POST requests to external systems, fires Blueprint delegate on response.
// https://github.com/BiosyncLabs/ue5-iot-bridge

#include "HttpServiceActor.h"
#include "HttpModule.h"
#include "Interfaces/IHttpRequest.h"
#include "Interfaces/IHttpResponse.h"
#include "Dom/JsonObject.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

AHttpServiceActor::AHttpServiceActor()
{
	PrimaryActorTick.bCanEverTick = false;
}

void AHttpServiceActor::SendMessage(const FString& Message)
{
	// ── Build JSON body ──
	// Default schema: {"event": "user_message", "payload": {"message": "..."}}
	// Modify this to match your external system's expected format.

	TSharedPtr<FJsonObject> PayloadObj = MakeShareable(new FJsonObject());
	PayloadObj->SetStringField(TEXT("message"), Message);

	TSharedPtr<FJsonObject> BodyObj = MakeShareable(new FJsonObject());
	BodyObj->SetStringField(TEXT("event"), TEXT("user_message"));
	BodyObj->SetObjectField(TEXT("payload"), PayloadObj);

	FString BodyString;
	TSharedRef<TJsonWriter<>> Writer = TJsonWriterFactory<>::Create(&BodyString);
	FJsonSerializer::Serialize(BodyObj.ToSharedRef(), Writer);

	// ── Create and send HTTP POST request ──

	TSharedRef<IHttpRequest, ESPMode::ThreadSafe> Request = FHttpModule::Get().CreateRequest();
	Request->SetURL(WebhookURL);
	Request->SetVerb(TEXT("POST"));
	Request->SetHeader(TEXT("Content-Type"), TEXT("application/json"));
	Request->SetContentAsString(BodyString);
	Request->OnProcessRequestComplete().BindUObject(this, &AHttpServiceActor::OnResponseReceivedInternal);
	Request->ProcessRequest();

	UE_LOG(LogTemp, Log, TEXT("HttpServiceActor: Sending to %s: %s"), *WebhookURL, *BodyString);
}

void AHttpServiceActor::OnResponseReceivedInternal(FHttpRequestPtr Request, FHttpResponsePtr Response, bool bWasSuccessful)
{
	// ── Handle failure ──

	if (!bWasSuccessful || !Response.IsValid())
	{
		UE_LOG(LogTemp, Warning, TEXT("HttpServiceActor: Request failed or no response"));
		OnResponseReceived.Broadcast(TEXT(""), false);
		return;
	}

	FString ResponseBody = Response->GetContentAsString();
	UE_LOG(LogTemp, Log, TEXT("HttpServiceActor: Response: %s"), *ResponseBody);

	// ── Parse JSON response ──
	// Default expected schema: {"status": "ok", "data": {"reply": "..."}}
	// Modify this to match your external system's response format.

	TSharedPtr<FJsonObject> JsonObject;
	TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(ResponseBody);

	if (FJsonSerializer::Deserialize(Reader, JsonObject) && JsonObject.IsValid())
	{
		const TSharedPtr<FJsonObject>* DataObj;
		if (JsonObject->TryGetObjectField(TEXT("data"), DataObj))
		{
			FString Reply;
			if ((*DataObj)->TryGetStringField(TEXT("reply"), Reply))
			{
				OnResponseReceived.Broadcast(Reply, true);
				return;
			}
		}
	}

	// ── Fallback: broadcast raw response if JSON parse fails ──
	// This ensures the Blueprint always gets something back,
	// even if the external system returns unexpected JSON.

	OnResponseReceived.Broadcast(ResponseBody, false);
}
