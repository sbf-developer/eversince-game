#include "Geometry.h"
#include "Engine/World.h"
#include "Materials/Material.h"
#include "MaterialDomain.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/MemoryReader.h"

namespace Geometry {
struct FShape
{
    TArray<FVector> P,N;
    TArray<FVector2D> UV;
    TArray<int32> I;
    TArray<FColor> C;

    bool Read(const FString& Name)
    {
        TArray<uint8> Data;
        if(!FFileHelper::LoadFileToArray(Data,*(FPaths::ProjectContentDir()/TEXT("Atlas")/(Name+TEXT(".evm"))))||Data.Num()<12)return false;
        FMemoryReader R(Data);
        uint32 Magic=0,Count=0,Size=0;
        R<<Magic<<Count<<Size;
        if(Magic!=0x314d5645||Count>65535||Size%3||12ull+20ull*Count+2ull*Size!=uint64(Data.Num()))return false;
        for(uint32 J=0;J<Count;J++){
            float X,Y,Z;
            uint8 Red,Green,Blue,A;
            uint16 U,V;
            R<<X<<Y<<Z<<Red<<Green<<Blue<<A<<U<<V;
            P.Emplace(X,Y,Z);
            UV.Emplace(U/65535.,V/65535.);
            C.Emplace(Red,Green,Blue,A);
        }
        for(uint32 J=0;J<Size;J++){
            uint16 Index;R<<Index;
            if(Index>=Count)return false;
            I.Add(Index);
        }
        Normals();
        return true;
    }
    void Normals()
    {
        N.Init(FVector::ZeroVector,P.Num());
        for(int32 J=0;J<I.Num();J+=3){
            int32 A=I[J],B=I[J+1],D=I[J+2];
            FVector Face=FVector::CrossProduct(P[D]-P[A],P[B]-P[A]).GetSafeNormal();
            N[A]+=Face;N[B]+=Face;N[D]+=Face;
        }
        for(auto& Dir:N)Dir.Normalize();
    }
};

static TMap<FString,FShape> Shapes;

UMaterialInterface* Material(const FString& Name)
{
    const FString Path=TEXT("/Game/Art/")+Name+TEXT(".")+Name;
    auto* Result=LoadObject<UMaterialInterface>(nullptr,*Path,nullptr,LOAD_NoWarn);
    return Result?Result:UMaterial::GetDefaultMaterial(MD_Surface);
}

AActor* Group(UWorld* World,FVector At)
{
    AActor* A=World->SpawnActor<AActor>();
    auto* Root=NewObject<USceneComponent>(A);
    A->SetRootComponent(Root);
    Root->RegisterComponent();
    A->SetActorLocation(At);
    return A;
}

static UProceduralMeshComponent* Build(AActor* Owner,USceneComponent* Parent,const FShape& S,
    FVector Local,UMaterialInterface* Mat,bool Solid)
{
    auto* M=NewObject<UProceduralMeshComponent>(Owner);
    M->SetupAttachment(Parent);
    M->SetRelativeLocation(Local);
    M->SetCollisionEnabled(Solid?ECollisionEnabled::QueryAndPhysics:ECollisionEnabled::NoCollision);
    M->SetCollisionObjectType(ECC_WorldStatic);
    M->SetCollisionResponseToAllChannels(ECR_Block);
    M->bUseComplexAsSimpleCollision=true;
    M->SetMaterial(0,Mat);
    M->CreateMeshSection(0,S.P,S.I,S.N,S.UV,S.C,TArray<FProcMeshTangent>(),Solid);
    M->RegisterComponent();
    return M;
}

UProceduralMeshComponent* Mesh(AActor* Owner,USceneComponent* Parent,const FString& Name,FVector Local,bool Solid)
{
    if(!Shapes.Contains(Name)){
        FShape S;
        if(!S.Read(Name))UE_LOG(LogTemp,Error,TEXT("Invalid Atlas mesh %s"),*Name);
        Shapes.Add(Name,MoveTemp(S));
    }
    const bool Metal=Name==TEXT("Cuff")||Name==TEXT("Tether")||Name==TEXT("Sword");
    const bool Village=Name==TEXT("Keep")||Name==TEXT("Inn")||Name==TEXT("Market")||
        Name==TEXT("Library")||Name==TEXT("Rock");
    const TCHAR* Finish=Metal?TEXT("M_Alloy"):Village?TEXT("M_Village"):TEXT("M_Atlas");
    return Build(Owner,Parent,Shapes.FindChecked(Name),Local,Material(Finish),Solid);
}

UProceduralMeshComponent* Surface(AActor* Owner,const TArray<FVector>& Positions,
    const TArray<int32>& Indices,const TArray<FColor>& Colors,UMaterialInterface* Mat,bool Solid)
{
    FShape S;
    S.P=Positions;S.I=Indices;S.C=Colors;
    for(const FVector& V:S.P)S.UV.Emplace(V.X/500.,V.Y/500.);
    S.Normals();
    return Build(Owner,Owner->GetRootComponent(),S,FVector::ZeroVector,Mat,Solid);
}
}

// CPU posing is restricted to the small, nearby fallback cast. Always
// deform the bind pose, never the positions written by the previous frame.
void Geometry::Pose(UProceduralMeshComponent* Model, const FString& Name, double Phase, bool Running, bool Resting)
{
    const FShape& S=Shapes.FindChecked(Name);
    TArray<FVector> P=S.P;
    const bool Human=Name.StartsWith(TEXT("Resident"));
    double Cycle=FMath::Sin(Phase);
    for(auto& V:P){
        double Side=V.Y<0?-1:1;
        if(Name==TEXT("Gull")||Name==TEXT("Butterfly")){
            const double Root=Name==TEXT("Gull")?14.:.4;
            double Span=FMath::Max(0.,FMath::Abs(V.Y)-Root);
            double Flap=Cycle*(Name==TEXT("Gull")?.52:1.04);
            V.Z+=Span*FMath::Sin(Flap);
            V.Y+=Side*Span*(FMath::Cos(Flap)-1);
        }else if(Human){
            const double Leg=FMath::Clamp((76.-V.Z)/76.,0.,1.);
            const double Arm=FMath::Clamp((131.-V.Z)/54.,0.,1.)*FMath::Clamp((FMath::Abs(V.Y)-23.)/6.,0.,1.);
            if(Resting){
                V.Z+=.8*Cycle*FMath::Clamp((V.Z-85)/50.,0.,1.);
                continue;
            }
            V.X+=Side*Cycle*(25*Leg-15*Arm);
            V.Z+=FMath::Max(0.,Side*FMath::Cos(Phase))*Leg*6;
        }else{
            double H=Name==TEXT("Stag")?82:55;
            double Leg=FMath::Clamp(1.-V.Z/H,0.,1.);
            double Step=FMath::Sin(Phase+(V.X>0?1.63:0))*Side;
            if(!Resting)V.X+=Leg*Step*(Running?27:13);
            if(!Resting)V.Z+=Leg*FMath::Max(0.,Step)*(Running?13:6);
            if(Resting&&V.X< -48)V.Z-=FMath::Min(17.,(-V.X-48)*.3)*(.5+.5*Cycle);
        }
    }
    Model->UpdateMeshSection(0,P,S.N,S.UV,S.C,TArray<FProcMeshTangent>());
}
