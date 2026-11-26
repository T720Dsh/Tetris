#pragma once
#include "CoreMinimal.h"

// Original rounded-box candidate. Not enabled in production until visual review.
namespace TetrisBlockGeometry
{
    struct FMesh
    {
        TArray<FVector> Positions;
        TArray<FVector> Normals;
        TArray<FVector> Tangents;
        TArray<FVector2D> UVs;
        TArray<int32> Indices;
    };

    inline FMesh Build(float Size, float Bevel)
    {
        FMesh Mesh;
        if (!FMath::IsFinite(Size) || !FMath::IsFinite(Bevel) || Size <= 0.f || Bevel <= 0.f) return Mesh;
        const double H = Size * .5;
        const double Radius = FMath::Clamp(static_cast<double>(Bevel), 0.0, H * .49);
        const double Inner = H - Radius;
        const double Steps[] = {-H, -Inner, Inner, H};
        const FVector Ns[] = {FVector::ForwardVector, -FVector::ForwardVector,
            FVector::RightVector, -FVector::RightVector, FVector::UpVector, -FVector::UpVector};
        for (const FVector& N : Ns)
        {
            const FVector U = FMath::Abs(N.Z) > .5 ? FVector::ForwardVector : FVector::UpVector;
            const FVector V = FVector::CrossProduct(N, U);
            const int32 Base = Mesh.Positions.Num();
            for (int32 Y = 0; Y < 4; ++Y)
            for (int32 X = 0; X < 4; ++X)
            {
                const FVector Cube = N * H + U * Steps[X] + V * Steps[Y];
                const FVector Core(FMath::Clamp(Cube.X, -Inner, Inner),
                    FMath::Clamp(Cube.Y, -Inner, Inner), FMath::Clamp(Cube.Z, -Inner, Inner));
                const FVector Normal = Radius > 0.0 ? (Cube - Core).GetSafeNormal() : N;
                Mesh.Positions.Add(Radius > 0.0 ? Core + Normal * Radius : Cube);
                Mesh.Normals.Add(Normal);
                Mesh.Tangents.Add((U - Normal * FVector::DotProduct(U, Normal)).GetSafeNormal());
                Mesh.UVs.Add(FVector2D((Steps[X] + H) / Size, (Steps[Y] + H) / Size));
            }
            for (int32 Y = 0; Y < 3; ++Y)
            for (int32 X = 0; X < 3; ++X)
            {
                // UE front-face winding; tests use Cross(C-A,B-A) as outward normal.
                const int32 A = Base + Y * 4 + X, B = A + 1, C = A + 4, D = C + 1;
                Mesh.Indices.Append({A, C, B, B, C, D});
            }
        }
        return Mesh;
    }
}
