#pragma once
#include "CoreMinimal.h"

FORCEINLINE FIntVector::FIntVector( int32 InX, int32 InY, int32 InZ )
	: X(InX)
	, Y(InY)
	, Z(InZ)
{ }

FORCEINLINE FIntVector::FIntVector( int32 InValue )
	: X(InValue)
	, Y(InValue)
	, Z(InValue)
{ }

FORCEINLINE FIntVector::FIntVector( EForceInit )
	: X(0)
	, Y(0)
	, Z(0)
{ }

FORCEINLINE const int32& FIntVector::operator()( int32 ComponentIndex ) const
{
	return (&X)[ComponentIndex];
}

FORCEINLINE int32& FIntVector::operator()( int32 ComponentIndex )
{
	return (&X)[ComponentIndex];
}

FORCEINLINE const int32& FIntVector::operator[]( int32 ComponentIndex ) const
{
	return (&X)[ComponentIndex];
}

FORCEINLINE int32& FIntVector::operator[]( int32 ComponentIndex )
{
	return (&X)[ComponentIndex];
}

FORCEINLINE bool FIntVector::operator==( const FIntVector& Other ) const
{
	return X==Other.X && Y==Other.Y && Z==Other.Z;
}

FORCEINLINE bool FIntVector::operator!=( const FIntVector& Other ) const
{
	return X!=Other.X || Y!=Other.Y || Z!=Other.Z;
}

FORCEINLINE FIntVector& FIntVector::operator*=( int32 Scale )
{
	X *= Scale;
	Y *= Scale;
	Z *= Scale;

	return *this;
}

FORCEINLINE FIntVector& FIntVector::operator/=( int32 Divisor )
{
	X /= Divisor;
	Y /= Divisor;
	Z /= Divisor;

	return *this;
}

FORCEINLINE FIntVector& FIntVector::operator+=( const FIntVector& Other )
{
	X += Other.X;
	Y += Other.Y;
	Z += Other.Z;

	return *this;
}

FORCEINLINE FIntVector& FIntVector::operator-=( const FIntVector& Other )
{
	X -= Other.X;
	Y -= Other.Y;
	Z -= Other.Z;

	return *this;
}

FORCEINLINE FIntVector& FIntVector::operator=( const FIntVector& Other )
{
	X = Other.X;
	Y = Other.Y;
	Z = Other.Z;

	return *this;
}

FORCEINLINE FIntVector FIntVector::operator*( int32 Scale ) const
{
	return FIntVector(*this) *= Scale;
}

FORCEINLINE FIntVector FIntVector::operator/( int32 Divisor ) const
{
	return FIntVector(*this) /= Divisor;
}

FORCEINLINE FIntVector FIntVector::operator+( const FIntVector& Other ) const
{
	return FIntVector(*this) += Other;
}

FORCEINLINE FIntVector FIntVector::operator-( const FIntVector& Other ) const
{
	return FIntVector(*this) -= Other;
}

FORCEINLINE FIntVector FIntVector::operator>>(int32 Shift) const
{
	return FIntVector(X >> Shift, Y >> Shift, Z >> Shift);
}

FORCEINLINE FIntVector FIntVector::operator<<(int32 Shift) const
{
	return FIntVector(X << Shift, Y << Shift, Z << Shift);
}

FORCEINLINE FIntVector FIntVector::operator&(int32 Value) const
{
	return FIntVector(X & Value, Y & Value, Z & Value);
}

FORCEINLINE FIntVector FIntVector::operator|(int32 Value) const
{
	return FIntVector(X | Value, Y | Value, Z | Value);
}

FORCEINLINE FIntVector FIntVector::operator^(int32 Value) const
{
	return FIntVector(X ^ Value, Y ^ Value, Z ^ Value);
}

FORCEINLINE FIntVector FIntVector::DivideAndRoundUp( FIntVector lhs, int32 Divisor )
{
	return FIntVector(FMath::DivideAndRoundUp(lhs.X, Divisor), FMath::DivideAndRoundUp(lhs.Y, Divisor), FMath::DivideAndRoundUp(lhs.Z, Divisor));
}

FORCEINLINE FIntVector FIntVector::DivideAndRoundUp(FIntVector lhs, FIntVector Divisor)
{
	return FIntVector(FMath::DivideAndRoundUp(lhs.X, Divisor.X), FMath::DivideAndRoundUp(lhs.Y, Divisor.Y), FMath::DivideAndRoundUp(lhs.Z, Divisor.Z));
}

FORCEINLINE int32 FIntVector::GetMax() const
{
	return FMath::Max(FMath::Max(X, Y), Z);
}

FORCEINLINE int32 FIntVector::GetMin() const
{
	return FMath::Min(FMath::Min(X, Y), Z);
}

FORCEINLINE int32 FIntVector::Num()
{
	return 3;
}

FORCEINLINE int32 FIntVector::Size() const
{
	int64 X64 = (int64)X;
	int64 Y64 = (int64)Y;
	int64 Z64 = (int64)Z;
	return int32(FMath::Sqrt(float(X64 * X64 + Y64 * Y64 + Z64 * Z64)));
}

FORCEINLINE bool FIntVector::IsZero() const
{
	return *this == ZeroValue;
}
