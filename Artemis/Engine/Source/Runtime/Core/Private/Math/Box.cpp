#include "pch.h"

FBox::FBox(const FVector* Points, int32 Count)
	: Min(0, 0, 0)
	, Max(0, 0, 0)
	, IsValid(0)
{
	for (int32 i = 0; i < Count; i++)
	{
		*this += Points[i];
	}
}

FBox FBox::TransformBy(const FTransform& M) const
{
	return TransformBy(M.ToMatrixWithScale());
}

FBox FBox::InverseTransformBy(const FTransform& M) const
{
	FVector Vertices[8] =
	{
		FVector(Min),
		FVector(Min.X, Min.Y, Max.Z),
		FVector(Min.X, Max.Y, Min.Z),
		FVector(Max.X, Min.Y, Min.Z),
		FVector(Max.X, Max.Y, Min.Z),
		FVector(Max.X, Min.Y, Max.Z),
		FVector(Min.X, Max.Y, Max.Z),
		FVector(Max)
	};

	FBox NewBox(ForceInit);

	for (int32 VertexIndex = 0; VertexIndex < UE_ARRAY_COUNT(Vertices); VertexIndex++)
	{
		FVector4 ProjectedVertex = M.InverseTransformPosition(Vertices[VertexIndex]);
		NewBox += ProjectedVertex;
	}

	return NewBox;
}

FBox FBox::TransformProjectBy(const FMatrix& ProjM) const
{
	FVector Vertices[8] =
	{
		FVector(Min),
		FVector(Min.X, Min.Y, Max.Z),
		FVector(Min.X, Max.Y, Min.Z),
		FVector(Max.X, Min.Y, Min.Z),
		FVector(Max.X, Max.Y, Min.Z),
		FVector(Max.X, Min.Y, Max.Z),
		FVector(Min.X, Max.Y, Max.Z),
		FVector(Max)
	};

	FBox NewBox(ForceInit);

	for (int32 VertexIndex = 0; VertexIndex < UE_ARRAY_COUNT(Vertices); VertexIndex++)
	{
		FVector4 ProjectedVertex = ProjM.TransformPosition(Vertices[VertexIndex]);
		NewBox += ((FVector)ProjectedVertex) / ProjectedVertex.W;
	}

	return NewBox;
}

FBox FBox::Overlap( const FBox& Other ) const
{
	if(Intersect(Other) == false)
	{
		static FBox EmptyBox(ForceInit);
		return EmptyBox;
	}

	FVector MinVector, MaxVector;

	MinVector.X = FMath::Max(Min.X, Other.Min.X);
	MaxVector.X = FMath::Min(Max.X, Other.Max.X);

	MinVector.Y = FMath::Max(Min.Y, Other.Min.Y);
	MaxVector.Y = FMath::Min(Max.Y, Other.Max.Y);

	MinVector.Z = FMath::Max(Min.Z, Other.Min.Z);
	MaxVector.Z = FMath::Min(Max.Z, Other.Max.Z);

	return FBox(MinVector, MaxVector);
}

FBox FBox::TransformBy(const FMatrix& M) const
{
	if (!IsValid)
	{
		return FBox(ForceInit);
	}

	FBox NewBox;

	const FVector Origin = (Max + Min) * 0.5f;
	const FVector Extent = (Max - Min) * 0.5f;

	FVector NewOrigin(Origin.X * M.M[0][0], Origin.X * M.M[0][1], Origin.X * M.M[0][2]);
	NewOrigin += FVector(Origin.Y * M.M[1][0], Origin.Y * M.M[1][1], Origin.Y * M.M[1][2]);
	NewOrigin += FVector(Origin.Z * M.M[2][0], Origin.Z * M.M[2][1], Origin.Z * M.M[2][2]);
	NewOrigin += FVector(M.M[3][0], M.M[3][1], M.M[3][2]);

	FVector NewExtent = FVector(Extent.X * M.M[0][0], Extent.X * M.M[0][1], Extent.X * M.M[0][2]).GetAbs();
	NewExtent += FVector(Extent.Y * M.M[1][0], Extent.Y * M.M[1][1], Extent.Y * M.M[1][2]).GetAbs();
	NewExtent += FVector(Extent.Z * M.M[2][0], Extent.Z * M.M[2][1], Extent.Z * M.M[2][2]).GetAbs();

	NewBox.Min = NewOrigin - NewExtent;
	NewBox.Max = NewOrigin + NewExtent;

	NewBox.IsValid = 1;

	return NewBox;
}
