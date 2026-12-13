#include "Eversince.h"
#include "Geometry.h"
#include "Engine/Canvas.h"
#include "Components/PointLightComponent.h"
#include "Engine/DirectionalLight.h"
#include "Engine/ExponentialHeightFog.h"
#include "Engine/SkyLight.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/SkyAtmosphereComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/VolumetricCloudComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Modules/ModuleManager.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"

IMPLEMENT_PRIMARY_GAME_MODULE(FDefaultGameModuleImpl,Eversince,"Eversince");

namespace {
const TCHAR* Nations[]={TEXT("Alder Crown"),TEXT("Skeld"),TEXT("Isenreach"),TEXT("Saffron Court")};
FVector Site(double East,double South){
    return FVector(-South*100,East*100,Atlas::ground(East,South)*100);
}
FIntPoint CellOf(const FVector& V){
    return FIntPoint(FMath::FloorToInt(V.Y/3200),FMath::FloorToInt(-V.X/3200));
}
}

AEversinceMode::AEversinceMode()
{
    PrimaryActorTick.bCanEverTick=true;
    DefaultPawnClass=ARanger::StaticClass();
    HUDClass=AEversinceHUD::StaticClass();
}
void AEversinceMode::StartPlay()
{
    UWorld* W=GetWorld();
    Settlement=Geometry::Group(W,FVector::ZeroVector);
    auto* Atmos=NewObject<USkyAtmosphereComponent>(Settlement);
    Atmos->RegisterComponent();
    auto* Clouds=NewObject<UVolumetricCloudComponent>(Settlement);
    Clouds->RegisterComponent();
    Sun=W->SpawnActor<ADirectionalLight>();
    auto* Light=CastChecked<UDirectionalLightComponent>(Sun->GetLightComponent());
    Light->SetMobility(EComponentMobility::Movable);
    Light->SetAtmosphereSunLight(true);
    Sun->SetActorRotation(FRotator(-46,125,0));
    auto* Sky=W->SpawnActor<ASkyLight>()->GetLightComponent();
    Sky->SetMobility(EComponentMobility::Movable);
    Sky->RecaptureSky();
    Fog=W->SpawnActor<AExponentialHeightFog>();
    Fog->GetComponent()->SetVolumetricFog(true);
    Earth=UMaterialInstanceDynamic::Create(Geometry::Material(TEXT("M_Land")),Settlement);
    Water=UMaterialInstanceDynamic::Create(Geometry::Material(TEXT("M_Sea")),Settlement);
    Stream(Site(-12,10),true);
    Village();
    Super::StartPlay();
}
AActor* AEversinceMode::Generate(FIntPoint Cell)
{
    const int32 X=Cell.X*32,Z=Cell.Y*32;
    auto* Tile=Geometry::Group(GetWorld(),FVector(-100.*Z,100.*X,0));
    TArray<FVector> P;
    TArray<int32> I;
    TArray<FColor> C;
    bool Sea=false;
    for(int32 J=0;J<=16;J++)for(int32 K=0;K<=16;K++){
        double U=X+K*2,V=Z+J*2,H=Atlas::height(U,V);
        Sea|=H<0;
        int32 A=P.Add(FVector(-200*J,200*K,H*100));
        FColor Tint=H<1.6?FColor(196,163,99):H>25?FColor(221,232,245):H>13?FColor(71,65,58):FColor(51,94,24);
        if(Atlas::region(U,V)==3&&H>0)Tint=FColor(181,104,48);
        if(Atlas::region(U,V)==2&&H>1)Tint=FColor(186,201,211);
        C.Add(Tint);
        if(K<16&&J<16)I.Append({A,A+17,A+1,A+1,A+17,A+18});
    }
    Geometry::Surface(Tile,P,I,C,Earth,true);
    if(Sea){
        P={FVector::ZeroVector,FVector(0,3200,0),FVector(-3200,0,0),FVector(-3200,3200,0)};
        C.Init(FColor(8,78,108),4);
        I={0,2,1,1,2,3};
        Geometry::Surface(Tile,P,I,C,Water,false)->SetCastShadow(false);
    }
    for(int32 J=0;J<10;J++){
        double U=X+1+30*Atlas::hash(X+J,Z),V=Z+1+30*Atlas::hash(Z+J,X+45);
        FVector At=Site(U,V);
        if(At.Z<125||At.Z>3000||(U>0&&U<31&&V<0&&V>-32)||FVector::Dist2D(At,Site(-12,10))<340)continue;
        if(Felled.Contains(FIntVector(Cell.X,Cell.Y,J)))continue;
        bool Rock=J%4==0||At.Z>1900;
        int32 Kind=Atlas::region(U,V);
        const TCHAR* Name=Rock?TEXT("Rock"):Kind==3?TEXT("Palm"):Kind==2||J%2?TEXT("Fir"):TEXT("Maple");
        auto* Tree=Geometry::Mesh(Tile,Tile->GetRootComponent(),Name,At-Tile->GetActorLocation(),true);
        Tree->SetRelativeRotation(FRotator(0,Atlas::hash(X,J)*360,0));
        Tree->SetRelativeScale3D(FVector(.69+Atlas::hash(Z,J)*.63));
        if(!Rock&&Kind<2&&J%2){
            const auto Patch=Site(U+.9,V+.6);
            auto* Flowers=Geometry::Mesh(Tile,Tile->GetRootComponent(),TEXT("Meadow"),Patch-Tile->GetActorLocation());
            Flowers->SetCullDistance(2700);
            Flowers->SetCastShadow(false);
            Flowers->SetRelativeRotation(FRotator(0,Atlas::hash(X+J,Z)*360,0));
        }
        if(!Rock){
            Tree->ComponentTags.Add(TEXT("Tree"));
            Tree->ComponentTags.Add(FName(*FString::FromInt(J)));
        }
    }
    return Tile;
}
void AEversinceMode::Stream(const FVector& Center,bool Initial)
{
    FIntPoint Cell=CellOf(Center);
    for(auto It=Tiles.CreateIterator();It;++It){
        auto D=It.Key()-Cell;
        if(FMath::Max(FMath::Abs(D.X),FMath::Abs(D.Y))>4){
            It.Value()->Destroy();It.RemoveCurrent();
        }
    }
    for(int R=0;R<=(Initial?1:4);R++)for(int U=-R;U<=R;U++)for(int V=-R;V<=R;V++){
        if(FMath::Max(FMath::Abs(U),FMath::Abs(V))!=R)continue;
        FIntPoint Key=Cell+FIntPoint(U,V);
        if(!Tiles.Contains(Key)){Tiles.Add(Key,Generate(Key));if(!Initial)return;}
    }
}

void AEversinceMode::Village()
{
    auto Add=[this](const TCHAR* Name,double U,double V,bool Solid){
        return Geometry::Mesh(Settlement,Settlement->GetRootComponent(),Name,Site(U,V),Solid);
    };
    auto* Inn=Add(TEXT("Inn"),6,-15,true);
    for(int Side:{-1,1}){
        auto* Lantern=Geometry::Mesh(Settlement,Inn,TEXT("Lantern"),FVector(-224,Side*110,157));
        auto* Glow=NewObject<UPointLightComponent>(Settlement);
        Glow->SetupAttachment(Lantern);
        Glow->SetRelativeLocation(FVector(-15,0,13));
        Glow->SetLightColor(FLinearColor(1,.42,.12));
        Glow->SetIntensity(1300);
        Glow->SetAttenuationRadius(345);
        Glow->SetCastShadows(false);
        Glow->RegisterComponent();
    }
    for(int J=0;J<12;J++){
        auto* Flyer=Add(J<5?TEXT("Gull"):TEXT("Butterfly"),-12,10,false);
        Flyer->SetCastShadow(false);
        Flyers.Add(Flyer);
    }
    Add(TEXT("Keep"),16,-17,true);
    Add(TEXT("Library"),25,-14,true);
    Add(TEXT("Market"),15,-6,true);
    auto* Ship=Add(TEXT("Ship"),-36,-26,true);
    Ship->SetRelativeLocation(FVector(2600,-3600,0));
    TArray<FVector> P={FVector(0,0,0),FVector(0,155,0),FVector(0,0,215),FVector(0,155,215)};
    TArray<FColor> C;C.Init(FColor(87,37,12,0),4);
    Door=Geometry::Surface(Settlement,P,{0,1,2,1,3,2},C,Geometry::Material(TEXT("M_Atlas")),true);
    Door->SetRelativeLocation(Inn->GetComponentLocation()+FVector(-208,-77,0));
    for(int J=0;J<4;J++){
        FAtlasAgent A;
        A.Shape=FString::Printf(TEXT("Resident%d"),J);
        A.Model=Add(*A.Shape,5+J*2,-9,false);
        A.Home=A.Model->GetComponentLocation();A.Job=J;A.bResident=true;Agents.Add(A);
    }
    for(int J=0;J<3;J++){
        FAtlasAgent A;
        A.Shape=J==0?TEXT("Stag"):J==1?TEXT("Wolf"):TEXT("Tiger");
        A.Model=Add(*A.Shape,-9+J*6,3+J*7,false);
        A.Home=A.Model->GetComponentLocation();A.Job=J;Agents.Add(A);
    }
}
void AEversinceMode::UpdateAgents(float Dt,const FVector& Player)
{
    Flash=FMath::Max(0.,Flash-Dt);
    for(int J=0;J<Flyers.Num();J++){
        auto* M=Flyers[J];
        const bool Gull=J<5;
        const double T=Age*(Gull?.19+.012*J:.86+.04*J)+J*2.41;
        const double Radius=Gull?19.+J:1.2;
        const double U=(Gull?-18.:-12.+(J-8)*.8)+Radius*FMath::Cos(T);
        const double V=(Gull?-4.:10.)+Radius*.7*FMath::Sin(T);
        FVector At=Site(U,V);
        At.Z=(Gull?2350.:At.Z+92)+FMath::Sin(2*T)*(Gull?143:25);
        bool Visible=FVector::DistSquared(At,Player)<(Gull?144000000.:4000000.)&&(Gull||(Hour>6&&Hour<20&&Snow<.3));
        M->SetVisibility(Visible);
        if(!Visible)continue;
        const double Yaw=FVector(.7*FMath::Cos(T),FMath::Sin(T),0).Rotation().Yaw;
        M->SetWorldLocationAndRotation(At,FRotator(0,Yaw,12*FMath::Sin(T)));
        if(Age>=NextWind)Geometry::Pose(M,Gull?TEXT("Gull"):TEXT("Butterfly"),
            Gull?Age*6+J:Age*24+J,false,false);
    }
    for(auto& A:Agents){
        FVector At=A.Model->GetComponentLocation();
        const double Distance=FVector::Dist2D(At,Player);
        if(Distance>9500)continue;
        const bool Scared=Age<A.Alarm;
        bool Flee=Scared||(!A.bResident&&Distance<520);
        if(Age<A.Flinch){
            auto R=A.Model->GetComponentRotation();
            R.Pitch=FMath::Sin((A.Flinch-Age)*10)*16;
            A.Model->SetWorldRotation(R);
            continue;
        }
        if(Age>=A.Next||Flee){
            A.Next=Age+FMath::FRandRange(3.,10.);
            FVector Base=A.Home;
            if(Age>=A.Alarm&&A.bResident&&Hour>=8&&Hour<18)Base=Site(14+A.Job*2,-3);
            if(Age>=A.Alarm&&A.bResident&&A.Trust>2&&Distance<1100)Base=Player;
            A.Goal=Flee?At+(At-Player).GetSafeNormal2D()*800:Base+FVector(FMath::FRandRange(-290.,290.),FMath::FRandRange(-290.,290.),0);
        }
        FVector Dir=(A.Goal-At).GetSafeNormal2D();
        bool Resting=FVector::Dist2D(A.Goal,At)<35||(!Scared&&A.bResident&&Distance<180);
        if(Distance<3300&&Age>=A.NextPose){
            Geometry::Pose(A.Model,A.Shape,Resting?(Age*1.7+A.Job):A.Phase,Flee,Resting);
            A.NextPose=Age+(Distance<1000?.04:.1);
        }
        if(Resting)continue;
        FVector Target=At+Dir*(Flee?490:A.bResident?141:85)*Dt;
        Target.Z=Atlas::ground(Target.Y/100,-Target.X/100)*100;
        FHitResult Hit;
        if(Target.Z<20||GetWorld()->LineTraceSingleByChannel(Hit,At+FVector::UpVector*82,Target+FVector::UpVector*82+Dir*42,ECC_Visibility)){
            A.Next=Age;continue;
        }
        A.Phase+=Dt*(Flee?13:6);
        Target.Z+=FMath::Abs(FMath::Sin(A.Phase))*(Flee?13:2);
        A.Model->SetWorldLocation(Target);
        A.Model->SetWorldRotation(FMath::RInterpTo(A.Model->GetComponentRotation(),
            FRotator(0,Dir.Rotation().Yaw+(A.bResident?0:180),FMath::Sin(A.Phase)*2),Dt,6));
    }
}
void AEversinceMode::UpdateSky(float Dt)
{
    Hour=FMath::Fmod(9.+Age/25.,24.);
    double Angle=(Hour-6.)*PI/12.,Day=FMath::Max(.0,FMath::Sin(Angle));
    double Storm=FMath::Clamp((FMath::Sin(Age*.026)-.4)*1.8,0.,1.);
    Snow=FMath::Clamp(Snow+Dt*(Storm*.017-Day*.006),0.,1.);
    Sun->SetActorRotation(FRotator(-76*FMath::Sin(Angle),Hour*15,0));
    Sun->GetLightComponent()->SetIntensity(.16+Day*(9.-6.*Storm));
    Fog->GetComponent()->SetFogDensity(.008f+.026f*Storm);
    Earth->SetScalarParameterValue(TEXT("Snow"),Snow);
    Earth->SetScalarParameterValue(TEXT("Wet"),Storm);
}
void AEversinceMode::Tick(float Dt)
{
    Super::Tick(Dt);
    auto* Player=UGameplayStatics::GetPlayerPawn(this,0);
    if(!Player||!Sun)return;
    Age+=Dt;
    const FVector P=Player->GetActorLocation();
    Stream(P,false);
    UpdateSky(Dt);
    UpdateAgents(Dt,P);
    if(Age>=NextWind){
        NextWind=Age+.05;
        const auto Center=CellOf(P);
        for(auto& Pair:Tiles){
            auto Offset=Pair.Key-Center;
            if(FMath::Abs(Offset.X)>1||FMath::Abs(Offset.Y)>1)continue;
            TInlineComponentArray<UProceduralMeshComponent*> Pieces(Pair.Value);
            for(auto* M:Pieces)if(M->ComponentHasTag(TEXT("Tree"))){
                auto R=M->GetRelativeRotation();
                const auto At=M->GetComponentLocation();
                double Gust=Age*1.6+At.Y*.003+At.X*.002;
                const double Wake=FMath::Clamp(1.-FVector::Dist(At+FVector::UpVector*400,P)/620.,0.,1.)
                    *FMath::Min(1.,Player->GetVelocity().Size()/1300.);
                R.Roll=(.55+Snow+3.*Wake)*FMath::Sin(Gust)+.3*FMath::Sin(Gust*2.3);
                R.Pitch=.35*FMath::Cos(Gust*.67);
                M->SetRelativeRotation(R);
            }
        }
    }
    if(Age>=(Strategy.turn+1)*20.)Strategy.advance();
    Door->SetRelativeRotation(FMath::RInterpTo(Door->GetRelativeRotation(),FRotator(0,bOpen?95:0,0),Dt,7));
    int32 K=Atlas::region(P.Y/100,-P.X/100);
    auto& S=Strategy.states[K];
    Status=FString::Printf(TEXT("%s   |   %02d:%02d   |   %d crowns   |   %d residents   |   %s"),
        Nations[S.owner],int(Hour),int(Hour*60)%60,Crowns,S.people,
        S.border==Atlas::Treaty::War?TEXT("War"):S.border==Atlas::Treaty::Alliance?TEXT("Allied"):TEXT("Peace"));
    if(Age>MessageUntil)Message.Empty();
}
void AEversinceMode::Interact(ARanger* Player)
{
    FVector P=Player->GetActorLocation();
    MessageUntil=Age+3;
    if(FVector::Dist(P,Door->GetComponentLocation())<285){
        bOpen=!bOpen;Message=bOpen?TEXT("Inn opened"):TEXT("Inn closed");return;
    }
    for(auto& A:Agents)if(Age>=A.Alarm&&A.bResident&&FVector::Dist(P,A.Model->GetComponentLocation())<245){
        const TCHAR* Jobs[]={TEXT("Baker"),TEXT("Scholar"),TEXT("Forester"),TEXT("Sailor")};
        A.Trust=FMath::Min(5,A.Trust+1);
        Message=FString::Printf(TEXT("%s  |  %s"),Jobs[A.Job],A.Trust>1?TEXT("Welcome back, traveller."):TEXT("First visit to Alder Crown?"));
        if(A.Job==0)Message+=TEXT("   B  Buy bread");
        return;
    }
    FHitResult Hit;
    FCollisionQueryParams Query(SCENE_QUERY_STAT(Use),false,Player);
    if(GetWorld()->LineTraceSingleByChannel(Hit,P,P+Player->GetActorForwardVector()*155,ECC_Visibility,Query)&&Hit.GetComponent()->ComponentHasTag(TEXT("Tree"))){
        Player->bClimbing=true;Player->GetCharacterMovement()->SetMovementMode(MOVE_Flying);
        Message=TEXT("Hold E and climb with W or S");return;
    }
    Message=TEXT("Alder Crown inn  |  6 E, 15 N");
}
void AEversinceMode::Buy(ARanger* Player)
{
    MessageUntil=Age+3;
    Message=TEXT("Visit the baker to buy bread");
    for(auto& A:Agents)if(Age>=A.Alarm&&A.bResident&&A.Job==0&&FVector::Dist(Player->GetActorLocation(),A.Model->GetComponentLocation())<245){
        Message=TEXT("No bread available");
        if(Strategy.states[0].food>0){
            int Cost=Strategy.states[0].food<26?8:4;
            Message=TEXT("Not enough crowns");
            if(Crowns>=Cost){
                Crowns-=Cost;Bread++;Strategy.states[0].food--;
                Message=FString::Printf(TEXT("Bread x%d   |   Paid %d crowns"),Bread,Cost);
            }
        }
        return;
    }
}
void AEversinceMode::Harvest(ARanger* Player)
{
    FHitResult Hit;
    FCollisionQueryParams Query(SCENE_QUERY_STAT(Harvest),false,Player);
    FVector P=Player->GetActorLocation();
    if(!GetWorld()->LineTraceSingleByChannel(Hit,P,P+Player->GetActorForwardVector()*175,ECC_Visibility,Query))return;
    auto* Tree=Hit.GetComponent();
    if(!Tree||!Tree->ComponentHasTag(TEXT("Tree"))||Tree->ComponentTags.Num()<2)return;
    MessageUntil=Age+2;
    Tree->ComponentTags.Add(TEXT("Cut"));
    if(Tree->ComponentTags.Num()<5){Message=TEXT("Cutting timber");return;}
    const auto Cell=CellOf(Tree->GetComponentLocation());
    Felled.Add(FIntVector(Cell.X,Cell.Y,FCString::Atoi(*Tree->ComponentTags[1].ToString())));
    Tree->DestroyComponent();
    Timber+=3;
    Message=FString::Printf(TEXT("Timber x%d"),Timber);
}
void AEversinceMode::Contact(ARanger* Player,FVector Origin,FVector Aim,Motion::Gear Gear)
{
    const double Reach=Gear==Motion::Fists?185.:Gear==Motion::Sword?285.:6500.;
    const FVector From=Player->GetActorLocation();
    FCollisionQueryParams Query(SCENE_QUERY_STAT(Encounter),true,Player);
    double Best=Reach+FVector::Dist(From,Origin);
    FAtlasAgent* Found=nullptr;
    for(auto& A:Agents){
        const FVector Center=A.Model->GetComponentLocation()+FVector::UpVector*(A.bResident?98:67);
        const double Along=FVector::DotProduct(Center-Origin,Aim);
        if(Along<0||Along>=Best||FVector::Dist(From,Center)>Reach)continue;
        if(FVector::Dist(Center,Origin+Aim*Along)>(Reach<300?95:58))continue;
        if(GetWorld()->LineTraceTestByChannel(Origin,Center,ECC_Visibility,Query)||
            GetWorld()->LineTraceTestByChannel(From,Center,ECC_Visibility,Query))continue;
        Best=Along;Found=&A;Spark=Center;
    }
    if(!Found)return;
    Found->Alarm=Age+4.;
    Found->Flinch=Age+.31;
    Found->Trust=0;
    Flash=.28;
    Effect=Gear;
    for(auto& A:Agents)if(FVector::Dist(A.Model->GetComponentLocation(),Spark)<660)A.Alarm=Age+4;
}
void AEversinceHUD::DrawHUD()
{
    Super::DrawHUD();
    auto* Mode=GetWorld()->GetAuthGameMode<AEversinceMode>();
    if(!Mode||!Canvas)return;
    const float X=Canvas->SizeX*.5f,Y=Canvas->SizeY*.5f;
    if(auto* Ranger=Cast<ARanger>(GetOwningPawn())){
        const TCHAR* Labels[]={TEXT("Fists"),TEXT("Hatchet"),TEXT("Sword"),TEXT("Bow"),TEXT("Crown rifle")};
        FString Label=Labels[Ranger->Action.gear];
        if(Ranger->Action.loading)Label=TEXT("Reloading");
        else if(Ranger->Action.gear==Motion::Rifle)Label+=FString::Printf(TEXT("    %d / 4"),Ranger->Action.charges);
        if(Ranger->bPull)Label=TEXT("Tether");
        DrawText(Label,FLinearColor(1,.84,.53),25,Canvas->SizeY-48);
        DrawRect(Ranger->bPull?FLinearColor(.2,.9,1):FLinearColor::White,X-2,Y-2,4,4);
    }
    if(Mode->Flash>0){
        FVector P=Project(Mode->Spark);
        const double T=1-Mode->Flash/.28;
        const bool Slash=Mode->Effect==Motion::Sword;
        const bool Arc=Mode->Effect==Motion::Bow;
        FLinearColor Hue=Arc?FLinearColor(.28,1,.87):Mode->Effect==Motion::Rifle?
            FLinearColor(1,.41,.13):FLinearColor(1,.87,.6);
        Hue.A=1-T;
        const int N=Mode->Effect==Motion::Fists?6:12;
        for(int I=0;I<N;I++){
            double A=2*PI*I/N;
            double R=6+T*(I%2?25:38);
            double DX=FMath::Cos(A)*R,DY=FMath::Sin(A)*R;
            if(Slash){DX=R*(I%2?-1:1);DY=-DX*.7+I-6;}
            if(P.Z>0)DrawLine(P.X+DX*.55,P.Y+DY*.55,P.X+DX,P.Y+DY,Hue,2);
        }
    }
    DrawText(Mode->Status,FLinearColor::White,25,24,nullptr,1.22f);
    DrawText(Mode->Message,FLinearColor(1,.79f,.43f),25,55);
}
