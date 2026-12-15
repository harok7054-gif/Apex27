#pragma once
#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/HUD.h"
#include "ApexGameMode.generated.h"

class ACameraActor;
class UProceduralMeshComponent;
class USoundWaveProcedural;
class UAudioComponent;
class UMaterialInterface;
struct FApexRuntime;

UCLASS()
class APEX27_API AApexGameMode : public AGameModeBase
{
    GENERATED_BODY()
public:
    AApexGameMode();
};

UCLASS()
class APEX27_API AApexRaceHUD : public AHUD
{
    GENERATED_BODY()
public:
    AApexRaceHUD();
    virtual void BeginPlay() override;
    virtual void Tick(float DeltaSeconds) override;
    virtual void DrawHUD() override;
    virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
private:
    TSharedPtr<FApexRuntime> Run;
    UPROPERTY(Transient) TObjectPtr<ACameraActor> LensActor;
    UPROPERTY(Transient) TObjectPtr<UProceduralMeshComponent> Venue;
    UPROPERTY(Transient) TArray<TObjectPtr<UProceduralMeshComponent>> Models;
    UPROPERTY(Transient) TArray<TObjectPtr<UProceduralMeshComponent>> Wheels;
    UPROPERTY(Transient) TObjectPtr<UMaterialInterface> VertexPaint;
    UPROPERTY(Transient) TObjectPtr<UMaterialInterface> BasicPaint;
    UPROPERTY(Transient) TObjectPtr<UMaterialInterface> BodyPaint;
    UPROPERTY(Transient) TObjectPtr<USoundWaveProcedural> Wave;
    UPROPERTY(Transient) TObjectPtr<UAudioComponent> Motor;
    UProceduralMeshComponent* NewMesh();
    void SyncScene();
    void ReadControls(float Seconds);
    void HandleTextEditor();
    void UpdateSound();
    void FlushProfile();
};
