// UE5 IoT Bridge — HttpServiceActor
// Bidirectional HTTP communication between Unreal Engine 5 and external systems.
// https://github.com/BiosyncLabs/ue5-iot-bridge

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Http.h"
#include "HttpServiceActor.generated.h"

// Delegate fired when a response is received — bindable in Blueprints
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnResponseReceived, FString, Reply, bool, bSuccess);

/**
 * AHttpServiceActor
 *
 * A Blueprint-callable actor that sends HTTP POST requests to external systems
 * (webhook platforms, IoT gateways, AI services, REST APIs) and broadcasts
 * responses back to Blueprints via a multicast delegate.
 *
 * Usage:
 *   1. Create a Blueprint child of this actor
 *   2. Place it in your level
 *   3. Set WebhookURL in the Details panel
 *   4. Call SendMessage() from Blueprint to send data out
 *   5. Bind to OnResponseReceived to handle replies
 *
 * The JSON schema is intentionally simple — modify SendMessage() and
 * OnResponseReceivedInternal() to match your external system's API contract.
 */
UCLASS(BlueprintType, Blueprintable)
class YOUR_MODULE_API AHttpServiceActor : public AActor
{
	GENERATED_BODY()

public:
	AHttpServiceActor();

	/**
	 * Send a message to the configured external system via HTTP POST.
	 * Constructs JSON: {"event": "user_message", "payload": {"message": "..."}}
	 *
	 * @param Message  The string payload to send. Can be a command, query,
	 *                 sensor reading, or any data your external system expects.
	 */
	UFUNCTION(BlueprintCallable, Category = "IoTBridge|HTTP")
	void SendMessage(const FString& Message);

	/**
	 * Delegate that fires when the external system responds.
	 * Bind this in your Blueprint to handle incoming data.
	 *
	 * @param Reply     The parsed reply string from the response JSON
	 * @param bSuccess  True if the request succeeded and JSON was parsed correctly
	 */
	UPROPERTY(BlueprintAssignable, Category = "IoTBridge|HTTP")
	FOnResponseReceived OnResponseReceived;

	/**
	 * The HTTP endpoint URL. Set this in the Details panel or via Blueprint.
	 * Works with any system that accepts HTTP POST with JSON body:
	 * n8n webhooks, Node-RED, Make, custom APIs, cloud functions, etc.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "IoTBridge|HTTP")
	FString WebhookURL = TEXT("https://your-endpoint.example.com/webhook");

private:
	/** Internal callback — parses the HTTP response and broadcasts to Blueprints */
	void OnResponseReceivedInternal(FHttpRequestPtr Request, FHttpResponsePtr Response, bool bWasSuccessful);
};
