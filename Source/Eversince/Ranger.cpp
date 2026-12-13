#include "Eversince.h"
#include "Geometry.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/InputComponent.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/SpringArmComponent.h"

ARanger::ARanger()
{
    PrimaryActorTick.bCanEverTick=true;
    GetCapsuleComponent()->InitCapsuleSize(34,88);
    auto* Move=GetCharacterMovement();
    Move->JumpZVelocity=515;
    Move->AirControl=.48;
    Move->MaxStepHeight=46;
    Move->SetWalkableFloorAngle(53);
    Move->BrakingDecelerationWalking=1800;
    Move->MaxAcceleration=2400;
    Move->BrakingDecelerationFlying=1250;
    Arm=CreateDefaultSubobject<USpringArmComponent>(TEXT("Boom"));
    Arm->SetupAttachment(GetRootComponent());
    Arm->SetRelativeLocation(FVector(0,0,66));
    Arm->TargetArmLength=375;
    Arm->bUsePawnControlRotation=true;
    Camera=CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
    Camera->SetupAttachment(Arm,USpringArmComponent::SocketName);
    bUseControllerRotationYaw=true;
}

void ARanger::BeginPlay()
{
    Super::BeginPlay();
    SetActorLocation(FVector(-1000,-1200,Atlas::ground(-12,10)*100+100));
    Body=Geometry::Mesh(this,GetRootComponent(),TEXT("Ranger"),FVector(0,0,-88));
    Wing=Geometry::Mesh(this,Body,TEXT("Wing"),FVector::ZeroVector);
    Wing->SetVisibility(false);
    Hatchet=Geometry::Mesh(this,Body,TEXT("Hatchet"),FVector(43,33,96));
    Hatchet->SetVisibility(false);
    Hands=Geometry::Mesh(this,Camera,TEXT("End3"),FVector(14,23,-25));
    Hands->SetRelativeRotation(FRotator(73,0,0));
    Hands->SetVisibility(false);
    for(int32 I=0;I<4;I++){
        bool Upper=(I%2)!=0;
        double Side=I<2?-1:1;
        Joints[I]=Geometry::Mesh(this,Body,FString::Printf(TEXT("Joint%d"),I),
            FVector(0,Side*(Upper?28.1:11.2),Upper?130.4:83.2));
        Ends[I]=Geometry::Mesh(this,Joints[I],FString::Printf(TEXT("End%d"),I),
            FVector(0,0,Upper?-33.2:-38.));
    }
}

void ARanger::SetupPlayerInputComponent(UInputComponent* Input)
{
    Super::SetupPlayerInputComponent(Input);
    Input->BindKey(EKeys::One,IE_Pressed,this,&ARanger::Equip);
    Input->BindKey(EKeys::LeftMouseButton,IE_Pressed,this,&ARanger::Chop);
    Input->BindKey(EKeys::B,IE_Pressed,this,&ARanger::Trade);
    Input->BindKey(EKeys::V,IE_Pressed,this,&ARanger::ChangeView);
    Input->BindKey(EKeys::G,IE_Pressed,this,&ARanger::Glide);
    Input->BindKey(EKeys::E,IE_Pressed,this,&ARanger::Use);
    Input->BindKey(EKeys::SpaceBar,IE_Released,this,&ARanger::ReleaseJump);
    Input->BindKey(EKeys::SpaceBar,IE_Pressed,this,&ARanger::JumpOrRise);
}
void ARanger::ChangeView()
{
    View=(View+1)%3;
    Arm->TargetArmLength=View==0?0:View==1?168:375;
    Arm->SocketOffset=FVector(0,View==1?43:0,0);
    Body->SetVisibility(View!=0,true);
    Wing->SetVisibility(bGlide&&View!=0);
}
void ARanger::Equip(){bEquipped=!bEquipped;}
void ARanger::Trade()
{
    if(auto* Mode=GetWorld()->GetAuthGameMode<AEversinceMode>())Mode->Buy(this);
}
void ARanger::Chop()
{
    if(!bEquipped||SwingTime>0||bGlide||bDive||bClimbing)return;
    SwingTime=.52;
    if(auto* Mode=GetWorld()->GetAuthGameMode<AEversinceMode>())Mode->Harvest(this);
}
void ARanger::Use()
{
    if(auto* Mode=GetWorld()->GetAuthGameMode<AEversinceMode>())Mode->Interact(this);
}
void ARanger::ReleaseJump(){StopJumping();}
void ARanger::JumpOrRise()
{
    if(!bDive&&!bGlide&&!bClimbing)Jump();
}
void ARanger::Glide()
{
    if(bDive)return;
    bClimbing=false;
    bGlide=!bGlide;
    auto* Move=GetCharacterMovement();
    Move->SetMovementMode(MOVE_Falling);
    if(bGlide&&Move->Velocity.Z<150)Move->Velocity.Z=410;
    Wing->SetVisibility(bGlide&&View!=0);
}
void ARanger::Landed(const FHitResult& Hit)
{
    Impact=FMath::Clamp(-GetVelocity().Z/1400.,0.,1.);
    bGlide=false;
    if(Wing)Wing->SetVisibility(false);
    Super::Landed(Hit);
}

void ARanger::Tick(float Dt)
{
    Super::Tick(Dt);
    auto* PC=Cast<APlayerController>(Controller);
    if(!PC||!Body)return;
    float MX,MY;
    PC->GetInputMouseDelta(MX,MY);
    AddControllerYawInput(MX*.09f);
    AddControllerPitchInput(-MY*.09f);
    auto* Move=GetCharacterMovement();
    const double F=int(PC->IsInputKeyDown(EKeys::W))-int(PC->IsInputKeyDown(EKeys::S));
    const double S=int(PC->IsInputKeyDown(EKeys::D))-int(PC->IsInputKeyDown(EKeys::A));
    const double Lift=int(PC->IsInputKeyDown(EKeys::SpaceBar))-int(PC->IsInputKeyDown(EKeys::C));
    const bool Fast=PC->IsInputKeyDown(EKeys::LeftShift);
    const FVector Pos=GetActorLocation();
    const bool Wet=Pos.Z<12&&Atlas::ground(Pos.Y/100,-Pos.X/100)<-.95;
    if(Wet!=bDive){
        bDive=Wet;bGlide=bClimbing=false;Wing->SetVisibility(false);
        Move->SetMovementMode(Wet?MOVE_Flying:MOVE_Falling);
    }
    Move->MaxWalkSpeed=Fast?760:365;
    Move->GravityScale=bGlide?.25f:1.f;
    if(bClimbing){
        FHitResult Wall;
        FCollisionQueryParams Query(SCENE_QUERY_STAT(Climb),false,this);
        if(!PC->IsInputKeyDown(EKeys::E)||!GetWorld()->LineTraceSingleByChannel(Wall,Pos,Pos+GetActorForwardVector()*155,ECC_Visibility,Query)){
            bClimbing=false;Move->SetMovementMode(MOVE_Falling);
            Move->Velocity=GetActorForwardVector()*170+FVector::UpVector*245;
        }else Move->Velocity=FVector::UpVector*F*240;
    }else if(bDive){
        Move->MaxFlySpeed=390;
        AddMovementInput(PC->GetControlRotation().Vector(),F);
        AddMovementInput(GetActorRightVector(),S);
        AddMovementInput(FVector::UpVector,Lift);
        if(Lift==0&&Pos.Z>-50)Move->Velocity.Z=FMath::Clamp((-18-Pos.Z)*3.,-100.,100.);
    }else if(bGlide){
        const double Speed=Fast?2500:1350+420*F;
        FVector Target=PC->GetControlRotation().Vector()*Speed+GetActorRightVector()*S*510;
        Target.Z=Lift!=0?980*Lift:Target.Z-160;
        Move->Velocity=FMath::VInterpTo(Move->Velocity,Target,Dt,3.8f);
        FHitResult Obstacle;
        FCollisionQueryParams Query(SCENE_QUERY_STAT(Flight),false,this);
        if(GetWorld()->LineTraceSingleByChannel(Obstacle,Pos,Pos+Move->Velocity.GetSafeNormal()*110,ECC_Visibility,Query)
            &&Obstacle.ImpactNormal.Z<.48)Glide();
    }else{
        AddMovementInput(GetActorForwardVector(),F);
        AddMovementInput(GetActorRightVector(),S);
        if(Move->IsFalling()){
            double Terminal=Lift>0?850:Lift<0?3900:2050;
            Move->Velocity.Z=FMath::Max(Move->Velocity.Z,-Terminal);
        }
    }
    Animate(Dt);
}
void ARanger::Animate(float Dt)
{
    const FVector Vel=GetVelocity();
    double Speed=Vel.Size2D(),Weight=FMath::Min(1.,Speed/365.);
    const bool Air=GetCharacterMovement()->IsFalling()&&!bGlide;
    Phase+=Dt*(bClimbing?FMath::Abs(Vel.Z)*.034:FMath::Min(13.,Speed*.019));
    SwingTime=FMath::Max(0.,SwingTime-Dt);
    const double Swing=FMath::Sin(PI*SwingTime/.52);
    const bool Holding=bEquipped&&!bGlide&&!bDive&&!bClimbing;
    Hands->SetVisibility(Holding&&View==0);
    Hatchet->SetVisibility(Holding);
    auto* Grip=View==0?Hands:Ends[3];
    if(Hatchet->GetAttachParent()!=Grip)Hatchet->AttachToComponent(Grip,FAttachmentTransformRules::KeepRelativeTransform);
    Hands->SetRelativeRotation(FRotator(73-48*Swing+Weight*2*FMath::Sin(Phase),0,0));
    Hatchet->SetRelativeLocation(FVector(0,0,-30));
    Hatchet->SetRelativeRotation(FRotator(-80,90,0));
    Impact*=FMath::Exp(-9.*Dt);
    double Dive=Air?FMath::Clamp((-Vel.Z-180.)/1220.,0.,1.):0.;
    const double Bank=bGlide?FMath::Clamp(FVector::DotProduct(GetActorRightVector(),Vel)/20.,-36.,36.):0;
    Body->SetRelativeRotation(FMath::RInterpTo(Body->GetRelativeRotation(),
        FRotator(bDive?-72:bGlide?-17:-68*Dive-Weight*5,0,Bank),Dt,9));
    Body->SetRelativeLocation(FVector(-75*Dive-(bDive?70:0),0,-88+Dive*72+(bDive?55:0)+Weight*4*FMath::Abs(FMath::Sin(Phase))-Impact*16));
    for(int32 I=0;I<4;I++){
        bool Upper=I%2!=0;
        double Side=I<2?-1:1;
        double Swing=Side*FMath::Sin(Phase)*(bClimbing?1.:Weight);
        double Pitch=Upper?-Swing*34:Swing*39;
        double Roll=0;
        if(bGlide){Pitch=Upper?32:-15;Roll=Upper?-Side*121+Bank:-Side*8;}
        else if(bDive||bClimbing)Pitch=Upper?125+Swing*47:33*Swing;
        else if(Air){Pitch=Upper?24:Side*24;Roll=Upper?-Side*(24+61*Dive):0;}
        if(Holding&&I==3)Pitch=42+52*Swing;
        Joints[I]->SetRelativeRotation(FMath::RInterpTo(Joints[I]->GetRelativeRotation(),FRotator(Pitch,0,Roll),Dt,19));
        double Bend=Upper?17+Weight*39:-8-44*FMath::Max(0.,Swing)-Impact*47;
        Ends[I]->SetRelativeRotation(FRotator(Bend,0,0));
    }
}
