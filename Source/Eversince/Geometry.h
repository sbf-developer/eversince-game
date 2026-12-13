#pragma once
#include "CoreMinimal.h"
#include "ProceduralMeshComponent.h"

namespace Geometry {
void Pose(UProceduralMeshComponent* Model,const FString& Name,double Phase,bool Running,bool Resting);
AActor* Group(UWorld* World,FVector At);
UProceduralMeshComponent* Mesh(AActor* Owner,USceneComponent* Parent,const FString& Name,
    FVector Local,bool Solid=false);
UProceduralMeshComponent* Surface(AActor* Owner,const TArray<FVector>& Positions,
    const TArray<int32>& Indices,const TArray<FColor>& Colors,UMaterialInterface* Material,bool Solid);
UMaterialInterface* Material(const FString& Name);
}
