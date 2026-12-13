#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/HUD.h"
#include "Atlas.h"
#include "Motion.h"
#include "Eversince.generated.h"

class UCameraComponent;
class USpringArmComponent;
class UProceduralMeshComponent;
class UMaterialInstanceDynamic;
class ADirectionalLight;
class AExponentialHeightFog;

struct FAtlasAgent
{
    UProceduralMeshComponent* Model = nullptr;
    FString Shape;
    double NextPose=0, Alarm=0, Flinch=0;
    FVector Home = FVector::ZeroVector;
    FVector Goal = FVector::ZeroVector;
    double Next = 0, Phase = 0;
    int32 Trust = 0, Job = 0;
    bool bResident = false;
};

UCLASS()
class AEversinceMode : public AGameModeBase
{
    GENERATED_BODY()
public:
    AEversinceMode();
    virtual void StartPlay() override;
    virtual void Tick(float DeltaSeconds) override;
    void Interact(class ARanger* Player);
    void Harvest(ARanger* Player);
    void Buy(ARanger* Player);
    void Contact(ARanger* Player, FVector Origin, FVector Aim, Motion::Gear Gear);
    TArray<UProceduralMeshComponent*> Flyers;
    FVector Spark=FVector::ZeroVector;
    double Flash=0;
    Motion::Gear Effect=Motion::Fists;
    FString Status;
    FString Message;
    double MessageUntil = 0;
private:
    void Stream(const FVector& Center,bool Initial);
    AActor* Generate(FIntPoint Cell);
    void Village();
    void UpdateAgents(float Dt,const FVector& Player);
    void UpdateSky(float Dt);
    TMap<FIntPoint,AActor*> Tiles;
    TArray<FAtlasAgent> Agents;
    Atlas::Society Strategy;
    AActor* Settlement = nullptr;
    ADirectionalLight* Sun = nullptr;
    AExponentialHeightFog* Fog = nullptr;
    UProceduralMeshComponent* Door = nullptr;
    UMaterialInstanceDynamic* Earth = nullptr;
    UMaterialInstanceDynamic* Water = nullptr;
    double Age = 0, Hour = 9, Snow = 0;
    TSet<FIntVector> Felled;
    int32 Crowns = 60, Bread = 0, Timber = 0;
    double NextWind = 0;
    bool bOpen = false;
};

UCLASS()
class ARanger : public ACharacter
{
    GENERATED_BODY()
public:
    ARanger();
    virtual void BeginPlay() override;
    virtual void Tick(float DeltaSeconds) override;
    virtual void SetupPlayerInputComponent(UInputComponent* Input) override;
    virtual void Landed(const FHitResult& Hit) override;
    bool bGlide = false, bDive = false, bClimbing = false;
private:
    void ChangeView();
    void Equip();
    void Hook();
    void Release();
    void Select(Motion::Gear Gear);
    void Unarmed(){Select(Motion::Fists);}
    void Blade(){Select(Motion::Sword);}
    void Archer(){Select(Motion::Bow);}
    void Marksman(){Select(Motion::Rifle);}
    void Reload();
    void Resolve();
    friend class AEversinceHUD;
    void Chop();
    void Trade();
    void Use();
    void Glide();
    void JumpOrRise();
    void ReleaseJump();
    void Animate(float Dt);
    UPROPERTY() TObjectPtr<USpringArmComponent> Arm;
    UPROPERTY() TObjectPtr<UCameraComponent> Camera;
    USceneComponent* Body = nullptr;
    USceneComponent* Wing = nullptr;
    USceneComponent* Joints[4]{};
    USceneComponent* Ends[4]{};
    USceneComponent* Props[Motion::Count]{};
    USceneComponent* Cable = nullptr;
    USceneComponent* Left = nullptr;
    USceneComponent* Cuff = nullptr;
    TWeakObjectPtr<UPrimitiveComponent> Anchor;
    FVector SocketPoint = FVector::ZeroVector;
    bool bPull=false;
    Motion::Action Action;
    double Fall=0, Lean=0, Sway=0;
    USceneComponent* Hands = nullptr;

    double Phase = 0, Impact = 0;
    int32 View = 2;
};

UCLASS()
class AEversinceHUD : public AHUD
{
    GENERATED_BODY()
public:
    virtual void DrawHUD() override;
};
