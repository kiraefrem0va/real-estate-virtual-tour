#pragma once
#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/HUD.h"
#include "TourMode.generated.h"

UCLASS()
class ATourHUD : public AHUD {
    GENERATED_BODY()
public:
    void DrawHUD() override;
};

UCLASS()
class ATourMode : public AGameModeBase {
    GENERATED_BODY()
public:
    ATourMode();
};

UCLASS()
class ATourPawn : public APawn {
    GENERATED_BODY()
public:
    ATourPawn();
    friend class ATourHUD;
    void BeginPlay() override;
    void Tick(float DeltaSeconds) override;
private:
    UPROPERTY() TObjectPtr<class UCameraComponent> Camera;
    UPROPERTY() TArray<TObjectPtr<class UStaticMeshComponent>> Floors;
    UPROPERTY() TArray<TObjectPtr<class UTextRenderComponent>> Signs;
    UPROPERTY() TObjectPtr<class UStaticMesh> Cube;
    UPROPERTY() TObjectPtr<class UMaterialInterface> BaseMaterial;
    UPROPERTY() TObjectPtr<class USceneComponent> Apartment;
    FString Session, BaseUrl, Notice;
    bool Studio = false;
    TArray<FBox2D> Obstacles;
    TArray<UStaticMeshComponent*> Walls[5];
    void Walk(APlayerController* PC, float Delta);
    bool CanStand(const FVector& At) const;
    FString ActiveRoom() const;
    struct FMessage { FString Path; FString Body; };
    TArray<FMessage> Queue;
    int32 Room = 0, Finish[5] = {}, Sequence = 0, Gaze = -1;
    double Started = 0, RetryAfter = 0;
    float Dwell = 0;
    bool Sending = false, Closed = false, FormOpened = false, Rejected = false;
    UStaticMeshComponent* Block(FVector Center, FVector Size, FLinearColor Color);
    void Paint(UStaticMeshComponent* Part, FLinearColor Color);
    void BuildApartment();
    bool BindEditorLevel();
    void GenerateInterior(AActor* Scene);
    void Visit(int32 Index);
    void Act(int32 Action);
    void Event(const FString& Type, const FString& RoomId, const FString& FinishId);
    void Pump();
    void UpdateSigns();
};
