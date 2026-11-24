#pragma once
#include "CoreMinimal.h"

struct FIntRect
{
	FIntPoint Min;
	FIntPoint Max;

public:
	FIntRect();
	FIntRect( int32 X0, int32 Y0, int32 X1, int32 Y1 );
	FIntRect( FIntPoint InMin, FIntPoint InMax );

public:
	const FIntPoint& operator()( int32 PointIndex ) const;
	FIntPoint& operator()( int32 PointIndex );
	bool operator==( const FIntRect& Other ) const;
	bool operator!=( const FIntRect& Other ) const;
	FIntRect& operator*=( int32 Scale );
	FIntRect& operator+=( const FIntPoint& Point );
	FIntRect& operator-=( const FIntPoint& Point );
	FIntRect operator*( int32 Scale ) const;
	FIntRect operator/( int32 Div ) const;
	FIntRect operator+( const FIntPoint& Point ) const;
	FIntRect operator/( const FIntPoint& Point ) const;
	FIntRect operator-( const FIntPoint& Point ) const;
	FIntRect operator+( const FIntRect& Other ) const;
	FIntRect operator-( const FIntRect& Other ) const;

public:
	int32 Area() const;
	FIntRect Bottom( int32 InHeight ) const;
	void Clip( const FIntRect& Other );
	void Union( const FIntRect& Other);
	bool Intersect(const FIntRect& Other) const;
	bool Contains( FIntPoint Point ) const;
	void GetCenterAndExtents( FIntPoint& OutCenter, FIntPoint& OutExtent ) const;
	int32 Height() const;
	void InflateRect( int32 Amount );
	void Include( FIntPoint Point );
	FIntRect Inner( FIntPoint Shrink ) const;
	FIntRect Right( int32 InWidth ) const;
	FIntRect Scale( float Fraction ) const;
	FIntPoint Size() const;
	int32 Width() const;
	bool IsEmpty() const;

public:
	static FIntRect DivideAndRoundUp( FIntRect lhs, int32 Div );
	static FIntRect DivideAndRoundUp( FIntRect lhs, FIntPoint Div );
	static int32 Num();
};

FORCEINLINE FIntRect FIntRect::Scale( float Fraction ) const
{
	FVector2D Min2D = FVector2D((float)Min.X, (float)Min.Y) * Fraction;
	FVector2D Max2D = FVector2D((float)Max.X, (float)Max.Y) * Fraction;

	return FIntRect(FMath::FloorToInt(Min2D.X), FMath::FloorToInt(Min2D.Y), FMath::CeilToInt(Max2D.X), FMath::CeilToInt(Max2D.Y));
}

FORCEINLINE FIntRect::FIntRect()
	: Min(ForceInit)
	, Max(ForceInit)
{ }

FORCEINLINE FIntRect::FIntRect( int32 X0, int32 Y0, int32 X1, int32 Y1 )
	: Min(X0, Y0)
	, Max(X1, Y1)
{ }

FORCEINLINE FIntRect::FIntRect( FIntPoint InMin, FIntPoint InMax )
	: Min(InMin)
	, Max(InMax)
{ }

FORCEINLINE const FIntPoint& FIntRect::operator()( int32 PointIndex ) const
{
	return (&Min)[PointIndex];
}

FORCEINLINE FIntPoint& FIntRect::operator()( int32 PointIndex )
{
	return (&Min)[PointIndex];
}

FORCEINLINE bool FIntRect::operator==( const FIntRect& Other ) const
{
	return Min==Other.Min && Max==Other.Max;
}

FORCEINLINE bool FIntRect::operator!=( const FIntRect& Other ) const
{
	return Min!=Other.Min || Max!=Other.Max;
}

FORCEINLINE FIntRect& FIntRect::operator*=( int32 Scale )
{
	Min *= Scale;
	Max *= Scale;

	return *this;
}

FORCEINLINE FIntRect& FIntRect::operator+=( const FIntPoint& Point )
{
	Min += Point;
	Max += Point;

	return *this;
}

FORCEINLINE FIntRect& FIntRect::operator-=( const FIntPoint& Point )
{
	Min -= Point;
	Max -= Point;

	return *this;
}

FORCEINLINE FIntRect FIntRect::operator*( int32 Scale ) const
{
	return FIntRect(Min * Scale, Max * Scale);
}

FORCEINLINE FIntRect FIntRect::operator/( int32 Div ) const
{
	return FIntRect(Min / Div, Max / Div);
}

FORCEINLINE FIntRect FIntRect::operator+( const FIntPoint& Point ) const
{
	return FIntRect(Min + Point, Max + Point);
}

FORCEINLINE FIntRect FIntRect::operator/( const FIntPoint& Point ) const
{
	return FIntRect(Min / Point, Max / Point);
}

FORCEINLINE FIntRect FIntRect::operator-( const FIntPoint& Point ) const
{
	return FIntRect(Min - Point, Max - Point);
}

FORCEINLINE FIntRect FIntRect::operator+( const FIntRect& Other ) const
{
	return FIntRect(Min + Other.Min, Max + Other.Max);
}

FORCEINLINE FIntRect FIntRect::operator-( const FIntRect& Other ) const
{
	return FIntRect(Min - Other.Min, Max - Other.Max);
}

FORCEINLINE int32 FIntRect::Area() const
{
	return (Max.X - Min.X) * (Max.Y - Min.Y);
}

FORCEINLINE FIntRect FIntRect::Bottom( int32 InHeight ) const
{
	return FIntRect( Min.X, FMath::Max(Min.Y,Max.Y-InHeight), Max.X, Max.Y );
}

FORCEINLINE void FIntRect::Clip( const FIntRect& R )
{
	Min.X = FMath::Max<int32>(Min.X, R.Min.X);
	Min.Y = FMath::Max<int32>(Min.Y, R.Min.Y);
	Max.X = FMath::Min<int32>(Max.X, R.Max.X);
	Max.Y = FMath::Min<int32>(Max.Y, R.Max.Y);

	Max.X = FMath::Max<int32>(Min.X, Max.X);
	Max.Y = FMath::Max<int32>(Min.Y, Max.Y);
}

FORCEINLINE void FIntRect::Union( const FIntRect& R )
{
	Min.X = FMath::Min<int32>(Min.X, R.Min.X);
	Min.Y = FMath::Min<int32>(Min.Y, R.Min.Y);
	Max.X = FMath::Max<int32>(Max.X, R.Max.X);
	Max.Y = FMath::Max<int32>(Max.Y, R.Max.Y);
}

FORCEINLINE bool FIntRect::Intersect(const FIntRect& Other) const
{
	return Other.Min.X < Max.X && Other.Max.X > Min.X && Other.Min.Y < Max.Y && Other.Max.Y > Min.Y;
}

FORCEINLINE bool FIntRect::Contains( FIntPoint P ) const
{
	return P.X >= Min.X && P.X < Max.X && P.Y >= Min.Y && P.Y < Max.Y;
}

FORCEINLINE FIntRect FIntRect::DivideAndRoundUp( FIntRect lhs, int32 Div )
{
	return DivideAndRoundUp(lhs, FIntPoint(Div, Div));
}

FORCEINLINE FIntRect FIntRect::DivideAndRoundUp( FIntRect lhs, FIntPoint Div )
{
	return FIntRect(lhs.Min / Div, FIntPoint::DivideAndRoundUp(lhs.Max, Div));
}

FORCEINLINE void FIntRect::GetCenterAndExtents( FIntPoint& OutCenter, FIntPoint& OutExtent ) const
{
	OutExtent.X = (Max.X - Min.X) / 2;
	OutExtent.Y = (Max.Y - Min.Y) / 2;

	OutCenter.X = Min.X + OutExtent.X;
	OutCenter.Y = Min.Y + OutExtent.Y;
}

FORCEINLINE int32 FIntRect::Height() const
{
	return (Max.Y - Min.Y);
}

FORCEINLINE void FIntRect::InflateRect( int32 Amount )
{
	Min.X -= Amount;
	Min.Y -= Amount;
	Max.X += Amount;
	Max.Y += Amount;
}

FORCEINLINE void FIntRect::Include( FIntPoint Point )
{
	Min.X = FMath::Min(Min.X, Point.X);
	Min.Y = FMath::Min(Min.Y, Point.Y);
	Max.X = FMath::Max(Max.X, Point.X);
	Max.Y = FMath::Max(Max.Y, Point.Y);
}

FORCEINLINE FIntRect FIntRect::Inner( FIntPoint Shrink ) const
{
	return FIntRect(Min + Shrink, Max - Shrink);
}

FORCEINLINE int32 FIntRect::Num()
{
	return 2;
}

FORCEINLINE FIntRect FIntRect::Right( int32 InWidth ) const
{
	return FIntRect( FMath::Max(Min.X, Max.X - InWidth), Min.Y, Max.X, Max.Y );
}

FORCEINLINE FIntPoint FIntRect::Size() const
{
	return FIntPoint( Max.X-Min.X, Max.Y-Min.Y );
}

FORCEINLINE int32 FIntRect::Width() const
{
	return Max.X-Min.X;
}

FORCEINLINE bool FIntRect::IsEmpty() const
{
	return Width() == 0 && Height() == 0;
}
