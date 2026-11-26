#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "TetrisBlockGeometry.h"
#include <limits>

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTetrisBevelMesh, "Tetris3D.Tests.Geometry.BevelMeshCandidate",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FTetrisBevelMesh::RunTest(const FString&)
{
    const auto Mesh = TetrisBlockGeometry::Build(.95f, .06f);
    TestEqual(TEXT("Six faces with 16 vertices each"), Mesh.Positions.Num(), 96);
    TestEqual(TEXT("Normals per vertex"), Mesh.Normals.Num(), 96);
    TestEqual(TEXT("UVs per vertex"), Mesh.UVs.Num(), 96);
    TestEqual(TEXT("Tangents per vertex"), Mesh.Tangents.Num(), 96);
    TestEqual(TEXT("108 triangles"), Mesh.Indices.Num(), 324);
    for (int32 I = 0; I < Mesh.Positions.Num(); ++I)
    {
        const auto& P = Mesh.Positions[I]; const auto& N = Mesh.Normals[I];
        TestFalse(TEXT("Finite position"), P.ContainsNaN());
        TestTrue(TEXT("Bounds preserve cell spacing"), P.GetAbsMax() <= .475001);
        TestTrue(TEXT("Unit normals"), FMath::IsNearlyEqual(N.Size(), 1.0, .00001));
        TestTrue(TEXT("Outward normals"), FVector::DotProduct(P,N) > 0.0);
        TestTrue(TEXT("Unit tangent"), FMath::IsNearlyEqual(Mesh.Tangents[I].Size(), 1.0, .00001));
        TestTrue(TEXT("Tangent orthogonal to normal"), FMath::Abs(FVector::DotProduct(N, Mesh.Tangents[I])) < .00001);
        TestTrue(TEXT("UV range"), Mesh.UVs[I].X >= 0 && Mesh.UVs[I].X <= 1 && Mesh.UVs[I].Y >= 0 && Mesh.UVs[I].Y <= 1);
    }
    for (int32 I = 0; I < Mesh.Indices.Num(); I += 3)
    {
        const FVector A = Mesh.Positions[Mesh.Indices[I]], B = Mesh.Positions[Mesh.Indices[I+1]], C = Mesh.Positions[Mesh.Indices[I+2]];
        const FVector Cross = FVector::CrossProduct(C-A, B-A);
        TestTrue(TEXT("No degenerate triangles"), Cross.SizeSquared() > 1.e-12);
        TestTrue(TEXT("Outward winding"), FVector::DotProduct(Cross, (A+B+C)/3.0) > 0.0);
    }
    TestEqual(TEXT("Invalid size rejected"), TetrisBlockGeometry::Build(0.f,.1f).Positions.Num(), 0);
    TestEqual(TEXT("NaN rejected"), TetrisBlockGeometry::Build(std::numeric_limits<float>::quiet_NaN(),.1f).Positions.Num(), 0);
    TestEqual(TEXT("Zero bevel rejected"), TetrisBlockGeometry::Build(1.f, 0.f).Positions.Num(), 0);
    TestEqual(TEXT("Negative bevel rejected"), TetrisBlockGeometry::Build(1.f, -.1f).Positions.Num(), 0);
    return true;
}
#endif
