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
    const TCHAR* Names[]={TEXT(""),TEXT("Hatchet"),TEXT("Sword"),TEXT("Bow"),TEXT("Rifle")};
    for(int I=1;I<Motion::Count;I++){
        Props[I]=Geometry::Mesh(this,Body,Names[I],FVector::ZeroVector);
        Props[I]->SetVisibility(false);
    }
    Cable=Geometry::Mesh(this,GetRootComponent(),TEXT("Tether"),FVector::ZeroVector);
    Cable->SetVisibility(false);
    Left=Geometry::Mesh(this,Camera,TEXT("End1"),FVector(14,-23,-25));
    Left->SetVisibility(false);
    Cuff=Geometry::Mesh(this,Left,TEXT("Cuff"),FVector(0,0,-23));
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
    Input->BindKey(EKeys::RightMouseButton,IE_Pressed,this,&ARanger::Hook);
    Input->BindKey(EKeys::RightMouseButton,IE_Released,this,&ARanger::Release);
    Input->BindKey(EKeys::Zero,IE_Pressed,this,&ARanger::Unarmed);
    Input->BindKey(EKeys::Two,IE_Pressed,this,&ARanger::Blade);
    Input->BindKey(EKeys::Three,IE_Pressed,this,&ARanger::Archer);
    Input->BindKey(EKeys::Four,IE_Pressed,this,&ARanger::Marksman);
    Input->BindKey(EKeys::R,IE_Pressed,this,&ARanger::Reload);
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
void ARanger::Equip(){Select(Action.gear==Motion::Axe?Motion::Fists:Motion::Axe);}
void ARanger::Select(Motion::Gear Gear)
{
    if(!Action.active)Action.gear=Gear;
}
void ARanger::Reload()
{
    if(!bPull&&!bGlide&&!bDive&&!bClimbing)Action.start(true);
}
void ARanger::Hook()
{
    if(bDive||bClimbing||bPull)return;
    const FVector Eye=Camera->GetComponentLocation();
    FCollisionQueryParams Query(SCENE_QUERY_STAT(Tether),true,this);
    FHitResult Hit;
    if(!GetWorld()->LineTraceSingleByChannel(Hit,Eye,Eye+Camera->GetForwardVector()*5600,ECC_Visibility,Query))return;
    const FVector From=GetActorLocation();
    if(!Hit.GetComponent()||FVector::Dist(From,Hit.ImpactPoint)<230)return;
    FHitResult Block;
    if(GetWorld()->LineTraceSingleByChannel(Block,From,Hit.ImpactPoint,ECC_Visibility,Query)
        &&FVector::Dist(Block.ImpactPoint,Hit.ImpactPoint)>30)return;
    Anchor=Hit.GetComponent();
    SocketPoint=Anchor->GetComponentTransform().InverseTransformPosition(Hit.ImpactPoint);
    Action.cancel();
    bPull=true;
    bGlide=false;
    Wing->SetVisibility(false);
    GetCharacterMovement()->SetMovementMode(MOVE_Flying);
    GetCharacterMovement()->MaxFlySpeed=3200;
}
void ARanger::Release()
{
    if(!bPull)return;
    bPull=false;
    Anchor.Reset();
    Cable->SetVisibility(false);
    GetCharacterMovement()->SetMovementMode(MOVE_Falling);
}
void ARanger::Trade()
{
    if(auto* Mode=GetWorld()->GetAuthGameMode<AEversinceMode>())Mode->Buy(this);
}
void ARanger::Chop()
{
    if(!bPull&&!bGlide&&!bDive&&!bClimbing)Action.start();
}
void ARanger::Resolve()
{
    if(auto* Mode=GetWorld()->GetAuthGameMode<AEversinceMode>()){
        if(Action.gear==Motion::Axe)Mode->Harvest(this);
        else Mode->Contact(this,Camera->GetComponentLocation(),Camera->GetForwardVector(),Action.gear);
    }
}
void ARanger::Use()
{
    if(bPull||bDive||bGlide||Action.active)return;
    if(auto* Mode=GetWorld()->GetAuthGameMode<AEversinceMode>())Mode->Interact(this);
}
void ARanger::ReleaseJump(){StopJumping();}
void ARanger::JumpOrRise()
{
    if(bPull){Release();GetCharacterMovement()->Velocity.Z+=315;return;}
    if(!bDive&&!bGlide&&!bClimbing)Jump();
}
void ARanger::Glide()
{
    if(bDive)return;
    const bool FromCable=bPull;
    Release();
    Action.cancel();
    bClimbing=false;
    bGlide=!bGlide;
    auto* Move=GetCharacterMovement();
    Move->SetMovementMode(MOVE_Falling);
    if(!FromCable&&bGlide&&Move->Velocity.Z<150)Move->Velocity.Z=410;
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
        Release();Action.cancel();
        bDive=Wet;bGlide=bClimbing=false;Wing->SetVisibility(false);
        Move->SetMovementMode(Wet?MOVE_Flying:MOVE_Falling);
    }
    Move->MaxWalkSpeed=Fast?760:365;
    Move->GravityScale=bGlide?.25f:1.f;
    if(bPull&&(!Anchor.IsValid()||!PC->IsInputKeyDown(EKeys::RightMouseButton)))Release();
    if(bPull){
        const FVector Point=Anchor->GetComponentTransform().TransformPosition(SocketPoint);
        const FVector Delta=Point-Pos;
        FHitResult Block;
        FCollisionQueryParams Query(SCENE_QUERY_STAT(CordPath),true,this);
        if(Delta.Size()<155||Delta.Size()>6100||
            GetWorld()->LineTraceSingleByChannel(Block,Pos,Point-Delta.GetSafeNormal()*25,ECC_Visibility,Query)){
            Release();
        }else{
            FVector Target=Delta.GetSafeNormal()*Motion::pull(Delta.Size())+GetActorRightVector()*S*470;
            Move->Velocity=FMath::Lerp(Move->Velocity,Target,Motion::blend(Dt,8));
            Animate(Dt);
            const FVector Start=Cuff->GetComponentLocation();
            Cable->SetWorldLocationAndRotation(Start,FRotationMatrix::MakeFromZ(Point-Start).Rotator());
            Cable->SetWorldScale3D(FVector(1,1,FVector::Dist(Start,Point)/100));
            Cable->SetVisibility(true);
            return;
        }
    }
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
    if(Action.tick(Dt))Resolve();
    const double Pulse=Action.weight();
    const bool Ready=!bPull&&!bGlide&&!bDive&&!bClimbing;
    const bool Punch=Action.gear==Motion::Fists;
    const double L=Punch&&Action.left?Pulse:0;
    const double R=Punch&&!Action.left?Pulse:0;
    const double Sweep=Action.gear==Motion::Sword?Pulse:0;
    const double Draw=Action.gear==Motion::Bow?Pulse:0;
    const double Kick=Action.gear==Motion::Rifle&&!Action.loading?Pulse:0;
    const double Load=Action.loading?Pulse:0;
    const double Cut=Action.gear==Motion::Axe?Pulse:0;
    const double Bob=Weight*FMath::Sin(2*Phase);
    Hands->SetVisibility(Ready&&View==0);
    Left->SetVisibility((Ready||bPull)&&View==0);
    Hands->SetRelativeLocation(FVector(14+21*R-6*Kick-11*Draw,23-21*Sweep-10*R,-23+Bob+10*R-12*Load));
    Hands->SetRelativeRotation(FRotator(73-43*Cut+9*Kick-27*Load+Bob,-38*Sweep,36*Load));
    Left->SetRelativeLocation(FVector(14+20*L,-23+10*L,-23+Bob+10*L));
    Left->SetRelativeRotation(FRotator(bPull?82:72+Bob,12*Load,0));
    auto* Wrist=View==0?Left:Ends[1];
    if(Cuff->GetAttachParent()!=Wrist)Cuff->AttachToComponent(Wrist,FAttachmentTransformRules::KeepRelativeTransform);
    Cuff->SetVisibility(View!=0||Ready||bPull);
    for(int I=1;I<Motion::Count;I++){
        auto* Prop=Props[I];
        const bool Show=Ready&&I==Action.gear;
        Prop->SetVisibility(Show);
        if(!Show)continue;
        auto* Grip=I==Motion::Bow?Wrist:(View==0?Hands:Ends[3]);
        if(Prop->GetAttachParent()!=Grip)Prop->AttachToComponent(Grip,FAttachmentTransformRules::KeepRelativeTransform);
        Prop->SetRelativeLocation(FVector(0,0,-31));
        Prop->SetRelativeRotation(FRotator(I==Motion::Rifle?-175:-75-45*Sweep-38*Cut,0,0));
    }
    Impact*=FMath::Exp(-8.*Dt);
    Fall+=Motion::blend(Dt,7)*((Air?FMath::Clamp((-Vel.Z-180.)/1220.,0.,1.):0.)-Fall);
    Lean+=Motion::blend(Dt,6)*(FMath::Clamp(FVector::DotProduct(GetActorRightVector(),Vel)/22.,-32.,32.)-Lean);
    Sway+=Motion::blend(Dt,9)*((bGlide||bPull?1.:0.)-Sway);
    Camera->SetFieldOfView(90+Sway*FMath::Min(11.,Speed*.004)+Fall*5-2*Kick);
    const double Bank=(bGlide||bPull||Air)?Lean:Lean*.22;
    const double Rise=Air?FMath::Clamp(Vel.Z/510.,0.,1.):0;
    Body->SetRelativeRotation(FMath::RInterpTo(Body->GetRelativeRotation(),
        FRotator(bDive?-72:bPull?-31:bGlide?-17:-68*Fall-Weight*5-Impact*18,
            -28*Sweep+13*(L-R),Bank),Dt,9));
    Body->SetRelativeLocation(FVector(-75*Fall-(bDive?70:0),0,
        -88+Fall*72+(bDive?55:0)+Weight*3*FMath::Abs(FMath::Sin(Phase))-Impact*16));
    for(int32 I=0;I<4;I++){
        const bool Upper=I%2!=0;
        const double Side=I<2?-1:1;
        const double Stride=Side*FMath::Sin(Phase)*(bClimbing?1.:Weight);
        double Pitch=Upper?-Stride*34:Stride*39+Impact*24;
        double Roll=0;
        double Bend=Upper?17+Weight*39:-8-44*FMath::Max(0.,Stride)-Impact*47;
        if(bPull){Pitch=I==1?124:Upper?-20:-25+Side*13;Bend=Upper?8:-36;}
        else if(bGlide){Pitch=Upper?32:-15;Roll=Upper?-Side*121+Bank:-Side*8;Bend=Upper?32+Side*Bank:-24;}
        else if(bDive||bClimbing)Pitch=Upper?125+Stride*47:33*Stride;
        else if(Air){
            Pitch=Upper?24-Side*Rise*42:Side*24+Rise*35;
            Roll=Upper?-Side*(24+61*Fall):Side*Fall*11;
            Bend=Upper?21:-20-Rise*(35+Side*20);
        }
        if(Ready&&Upper&&(!Punch||Action.active)){
            const double Jab=I==1?L:R;
            Pitch=I==1?22+67*Jab+(Action.gear==Motion::Bow?55:0)+Load*44:
                38+51*Jab+39*Sweep+55*Cut-28*Draw+Kick*14-Load*26;
            Roll=-Side*(12+Sweep*27+Draw*21);
            Bend=I==1&&Action.gear==Motion::Bow?10:48-45*Jab+Draw*28;
        }
        Joints[I]->SetRelativeRotation(FMath::RInterpTo(Joints[I]->GetRelativeRotation(),FRotator(Pitch,0,Roll),Dt,19));
        Ends[I]->SetRelativeRotation(FMath::RInterpTo(Ends[I]->GetRelativeRotation(),FRotator(Bend,0,0),Dt,21));
    }
}
