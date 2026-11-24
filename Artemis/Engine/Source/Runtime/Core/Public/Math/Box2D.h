#pragma once
#include "CoreMinimal.h"

inline FBox2D::FBox2D( const FVector2D& InMin, const FVector2D& InMax )

	: Min(InMin)
		, Max(InMax)
		, bIsValid(true)
{ }

inline FBox2D FBox2D::operator+( const FVector2D& Other ) const
{
		return FBox2D(*this) += Other;
	}

inline FVector2D& FBox2D::operator[]( int32 Index )
{
		check((Index >= 0) && (Index < 2));

		if (Index == 0)
		{
			return Min;
		}

		return Max;
	}

FORCEINLINE float FBox2D::ComputeSquaredDistanceToPoint( const FVector2D& Point ) const
{

		float DistSquared = 0.f;

		if (Point.X < Min.X)
		{
			DistSquared += FMath::Square(Point.X - Min.X);
		}
		else if (Point.X > Max.X)
		{
			DistSquared += FMath::Square(Point.X - Max.X);
		}

		if (Point.Y < Min.Y)
		{
			DistSquared += FMath::Square(Point.Y - Min.Y);
		}
		else if (Point.Y > Max.Y)
		{
			DistSquared += FMath::Square(Point.Y - Max.Y);
		}

		return DistSquared;
	}

inline FBox2D FBox2D::ExpandBy( const float W ) const
{
		return FBox2D(Min - FVector2D(W, W), Max + FVector2D(W, W));
	}

inline FVector2D FBox2D::GetCenter() const
{
		return FVector2D((Min + Max) * 0.5f);
	}

inline void FBox2D::GetCenterAndExtents( FVector2D & center, FVector2D & Extents ) const
{
		Extents = GetExtent();
		center = Min + Extents;
	}

inline FVector2D FBox2D::GetExtent() const
{
		return 0.5f * (Max - Min);
	}

inline FVector2D FBox2D::GetSize() const
{
		return (Max - Min);
	}

inline void FBox2D::Init()
{
		Min = Max = FVector2D::ZeroVector;
		bIsValid = false;
	}

inline bool FBox2D::IsInside( const FVector2D & TestPoint ) const
{
		return ((TestPoint.X > Min.X) && (TestPoint.X < Max.X) && (TestPoint.Y > Min.Y) && (TestPoint.Y < Max.Y));
	}

inline FBox2D FBox2D::ShiftBy( const FVector2D& Offset ) const
{
		return FBox2D(Min + Offset, Max + Offset);
	}

FORCEINLINE FBox2D& FBox2D::operator+=( const FVector2D &Other )
{
	if (bIsValid)
	{
		Min.X = FMath::Min(Min.X, Other.X);
		Min.Y = FMath::Min(Min.Y, Other.Y);

		Max.X = FMath::Max(Max.X, Other.X);
		Max.Y = FMath::Max(Max.Y, Other.Y);

	}
	else
	{
		Min = Max = Other;
		bIsValid = true;
	}

	return *this;
}

FORCEINLINE FBox2D& FBox2D::operator+=( const FBox2D& Other )
{
	if (bIsValid && Other.bIsValid)
	{
		Min.X = FMath::Min(Min.X, Other.Min.X);
		Min.Y = FMath::Min(Min.Y, Other.Min.Y);

		Max.X = FMath::Max(Max.X, Other.Max.X);
		Max.Y = FMath::Max(Max.Y, Other.Max.Y);
	}
	else if (Other.bIsValid)
	{
		*this = Other;
	}

	return *this;
}

FORCEINLINE FVector2D FBox2D::GetClosestPointTo( const FVector2D& Point ) const
{

	FVector2D ClosestPoint = Point;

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

	return ClosestPoint;
}

FORCEINLINE bool FBox2D::Intersect( const FBox2D & Other ) const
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
