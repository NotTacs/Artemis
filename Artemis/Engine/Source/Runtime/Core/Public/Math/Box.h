#pragma once
#include "CoreMinimal.h"

inline FBox::FBox( const FVector& InMin, const FVector& InMax )

	: Min(InMin)
		, Max(InMax)
		, IsValid(1)
{ }

inline FBox::FBox(const TArray<FVector>& Points)
	: FBox(&Points[0], Points.Num())
{};

FORCEINLINE FBox FBox::operator+( const FVector& Other ) const
{
		return FBox(*this) += Other;
	}

FORCEINLINE FVector& FBox::operator[]( int32 Index )
{
		check((Index >= 0) && (Index < 2));

		if (Index == 0)
		{
			return Min;
		}

		return Max;
	}

FORCEINLINE FVector::FReal FBox::ComputeSquaredDistanceToPoint( const FVector& Point ) const
{
		return ComputeSquaredDistanceFromBoxToPoint(Min, Max, Point);
	}

FORCEINLINE FVector::FReal FBox::ComputeSquaredDistanceToBox(const FBox& Box) const
{
		FVector AxisDistances = (GetCenter() - Box.GetCenter()).GetAbs() - (GetExtent() + Box.GetExtent());
		AxisDistances = FVector::Max(AxisDistances, FVector(0.0f, 0.0f, 0.0f));
		return FVector::DotProduct(AxisDistances, AxisDistances);
	}

FORCEINLINE FBox FBox::ExpandBy(float W) const
{
		return FBox(Min - FVector(W, W, W), Max + FVector(W, W, W));
	}

FORCEINLINE FBox FBox::ExpandBy(const FVector& V) const
{
		return FBox(Min - V, Max + V);
	}

inline FBox FBox::ExpandBy(const FVector& Neg, const FVector& Pos) const
{
		return FBox(Min - Neg, Max + Pos);
	}

FORCEINLINE FBox FBox::ShiftBy( const FVector& Offset ) const
{
		return FBox(Min + Offset, Max + Offset);
	}

FORCEINLINE FBox FBox::MoveTo( const FVector& Destination ) const
{
		const FVector Offset = Destination - GetCenter();
		return FBox(Min + Offset, Max + Offset);
	}

FORCEINLINE FVector FBox::GetCenter() const
{
		return FVector((Min + Max) * 0.5f);
	}

FORCEINLINE void FBox::GetCenterAndExtents( FVector& Center, FVector& Extents ) const
{
		Extents = GetExtent();
		Center = Min + Extents;
	}

FORCEINLINE FVector FBox::GetExtent() const
{
		return 0.5f * (Max - Min);
	}

FORCEINLINE FVector& FBox::GetExtrema( int PointIndex )
{
		return (&Min)[PointIndex];
	}

FORCEINLINE const FVector& FBox::GetExtrema( int PointIndex ) const
{
		return (&Min)[PointIndex];
	}

FORCEINLINE FVector FBox::GetSize() const
{
		return (Max - Min);
	}

FORCEINLINE FVector::FReal FBox::GetVolume() const
{
		return (Max.X - Min.X) * (Max.Y - Min.Y) * (Max.Z - Min.Z);
	}

FORCEINLINE void FBox::Init()
{
		Min = Max = FVector::ZeroVector;
		IsValid = 0;
	}

FORCEINLINE bool FBox::IsInside( const FVector& In ) const
{
		return ((In.X > Min.X) && (In.X < Max.X) && (In.Y > Min.Y) && (In.Y < Max.Y) && (In.Z > Min.Z) && (In.Z < Max.Z));
	}

FORCEINLINE bool FBox::IsInsideOrOn( const FVector& In ) const
{
		return ((In.X >= Min.X) && (In.X <= Max.X) && (In.Y >= Min.Y) && (In.Y <= Max.Y) && (In.Z >= Min.Z) && (In.Z <= Max.Z));
	}

FORCEINLINE bool FBox::IsInsideXY( const FVector& In ) const
{
		return ((In.X > Min.X) && (In.X < Max.X) && (In.Y > Min.Y) && (In.Y < Max.Y));
	}

inline FBox FBox::BuildAABB( const FVector& Origin, const FVector& Extent )
{
		FBox NewBox(Origin - Extent, Origin + Extent);

		return NewBox;
	}

FORCEINLINE FBox& FBox::operator+=( const FVector &Other )
{
	if (IsValid)
	{
		Min.X = FMath::Min(Min.X, Other.X);
		Min.Y = FMath::Min(Min.Y, Other.Y);
		Min.Z = FMath::Min(Min.Z, Other.Z);

		Max.X = FMath::Max(Max.X, Other.X);
		Max.Y = FMath::Max(Max.Y, Other.Y);
		Max.Z = FMath::Max(Max.Z, Other.Z);
	}
	else
	{
		Min = Max = Other;
		IsValid = 1;
	}

	return *this;
}

FORCEINLINE FBox& FBox::operator+=( const FBox& Other )
{
	if (IsValid && Other.IsValid)
	{
		Min.X = FMath::Min(Min.X, Other.Min.X);
		Min.Y = FMath::Min(Min.Y, Other.Min.Y);
		Min.Z = FMath::Min(Min.Z, Other.Min.Z);

		Max.X = FMath::Max(Max.X, Other.Max.X);
		Max.Y = FMath::Max(Max.Y, Other.Max.Y);
		Max.Z = FMath::Max(Max.Z, Other.Max.Z);
	}
	else if (Other.IsValid)
	{
		*this = Other;
	}

	return *this;
}

FORCEINLINE FVector FBox::GetClosestPointTo( const FVector& Point ) const
{

	FVector ClosestPoint = Point;

	if (Point.X < Min.X)
	{
		ClosestPoint.X = Min.X;
	}
	else if (Point.X > Max.X)
	{
		ClosestPoint.X = Max.X;
	}

	if (Point.Y < Min.Y)
	{
		ClosestPoint.Y = Min.Y;
	}
	else if (Point.Y > Max.Y)
	{
		ClosestPoint.Y = Max.Y;
	}

	if (Point.Z < Min.Z)
	{
		ClosestPoint.Z = Min.Z;
	}
	else if (Point.Z > Max.Z)
	{
		ClosestPoint.Z = Max.Z;
	}

	return ClosestPoint;
}

FORCEINLINE bool FBox::Intersect( const FBox& Other ) const
{
	if ((Min.X > Other.Max.X) || (Other.Min.X > Max.X))
	{
		return false;
	}

	if ((Min.Y > Other.Max.Y) || (Other.Min.Y > Max.Y))
	{
		return false;
	}

	if ((Min.Z > Other.Max.Z) || (Other.Min.Z > Max.Z))
	{
		return false;
	}

	return true;
}

FORCEINLINE bool FBox::IntersectXY( const FBox& Other ) const
{
	if ((Min.X > Other.Max.X) || (Other.Min.X > Max.X))
	{
		return false;
	}

	if ((Min.Y > Other.Max.Y) || (Other.Min.Y > Max.Y))
	{
		return false;
	}

	return true;
}
