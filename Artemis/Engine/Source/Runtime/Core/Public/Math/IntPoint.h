#pragma once
#include "CoreMinimal.h"

FORCEINLINE FIntPoint::FIntPoint(int32 InX, int32 InY)
	: X(InX)
	, Y(InY)
{ }

FORCEINLINE FIntPoint::FIntPoint(int32 InXY)
	: X(InXY)
	, Y(InXY)
{ }

FORCEINLINE FIntPoint::FIntPoint(EForceInit)
	: X(0)
	, Y(0)
{ }

FORCEINLINE const int32& FIntPoint::operator()(int32 PointIndex) const
{
	return (&X)[PointIndex];
}

FORCEINLINE int32& FIntPoint::operator()(int32 PointIndex)
{
	return (&X)[PointIndex];
}

FORCEINLINE int32 FIntPoint::Num()
{
	return 2;
}

FORCEINLINE bool FIntPoint::operator==(const FIntPoint& Other) const
{
	return X==Other.X && Y==Other.Y;
}

FORCEINLINE bool FIntPoint::operator!=(const FIntPoint& Other) const
{
	return (X != Other.X) || (Y != Other.Y);
}

FORCEINLINE FIntPoint& FIntPoint::operator*=(int32 Scale)
{
	X *= Scale;
	Y *= Scale;

	return *this;
}

FORCEINLINE FIntPoint& FIntPoint::operator/=(int32 Divisor)
{
	X /= Divisor;
	Y /= Divisor;

	return *this;
}

FORCEINLINE FIntPoint& FIntPoint::operator+=(const FIntPoint& Other)
{
	X += Other.X;
	Y += Other.Y;

	return *this;
}

FORCEINLINE FIntPoint& FIntPoint::operator-=(const FIntPoint& Other)
{
	X -= Other.X;
	Y -= Other.Y;

	return *this;
}

FORCEINLINE FIntPoint& FIntPoint::operator*=(const FIntPoint& Other)
{
	X *= Other.X;
	Y *= Other.Y;

	return *this;
}

FORCEINLINE FIntPoint& FIntPoint::operator/=(const FIntPoint& Other)
{
	X /= Other.X;
	Y /= Other.Y;

	return *this;
}

FORCEINLINE FIntPoint& FIntPoint::operator=(const FIntPoint& Other)
{
	X = Other.X;
	Y = Other.Y;

	return *this;
}

FORCEINLINE FIntPoint FIntPoint::operator*(int32 Scale) const
{
	return FIntPoint(*this) *= Scale;
}

FORCEINLINE FIntPoint FIntPoint::operator/(int32 Divisor) const
{
	return FIntPoint(*this) /= Divisor;
}

FORCEINLINE int32& FIntPoint::operator[](int32 Index)
{
	check(Index >= 0 && Index < 2);
	return ((Index == 0) ? X : Y);
}

FORCEINLINE int32 FIntPoint::operator[](int32 Index) const
{
	check(Index >= 0 && Index < 2);
	return ((Index == 0) ? X : Y);
}

FORCEINLINE FIntPoint FIntPoint::ComponentMin(const FIntPoint& Other) const
{
	return FIntPoint(FMath::Min(X, Other.X), FMath::Min(Y, Other.Y));
}

FORCEINLINE FIntPoint FIntPoint::ComponentMax(const FIntPoint& Other) const
{
	return FIntPoint(FMath::Max(X, Other.X), FMath::Max(Y, Other.Y));
}

FORCEINLINE FIntPoint FIntPoint::DivideAndRoundUp(FIntPoint lhs, int32 Divisor)
{
	return FIntPoint(FMath::DivideAndRoundUp(lhs.X, Divisor), FMath::DivideAndRoundUp(lhs.Y, Divisor));
}

FORCEINLINE FIntPoint FIntPoint::DivideAndRoundUp(FIntPoint lhs, FIntPoint Divisor)
{
	return FIntPoint(FMath::DivideAndRoundUp(lhs.X, Divisor.X), FMath::DivideAndRoundUp(lhs.Y, Divisor.Y));
}

FORCEINLINE FIntPoint FIntPoint::DivideAndRoundDown(FIntPoint lhs, int32 Divisor)
{
	return FIntPoint(FMath::DivideAndRoundDown(lhs.X, Divisor), FMath::DivideAndRoundDown(lhs.Y, Divisor));
}

FORCEINLINE FIntPoint FIntPoint::operator+(const FIntPoint& Other) const
{
	return FIntPoint(*this) += Other;
}

FORCEINLINE FIntPoint FIntPoint::operator-(const FIntPoint& Other) const
{
	return FIntPoint(*this) -= Other;
}

FORCEINLINE FIntPoint FIntPoint::operator*(const FIntPoint& Other) const
{
	return FIntPoint(*this) *= Other;
}

FORCEINLINE FIntPoint FIntPoint::operator/(const FIntPoint& Other) const
{
	return FIntPoint(*this) /= Other;
}

FORCEINLINE int32 FIntPoint::GetMax() const
{
	return FMath::Max(X, Y);
}

FORCEINLINE int32 FIntPoint::GetMin() const
{
	return FMath::Min(X,Y);
}

FORCEINLINE int32 FIntPoint::Size() const
{
	int64 X64 = (int64)X;
	int64 Y64 = (int64)Y;
	return int32(FMath::Sqrt(float(X64 * X64 + Y64 * Y64)));
}

FORCEINLINE int32 FIntPoint::SizeSquared() const
{
	return X*X + Y*Y;
}
