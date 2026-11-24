#pragma once
#include "CoreMinimal.h"

GCC_ALIGN(16);

FORCEINLINE FPlane::FPlane(const FVector4& V)
	: FVector(V)
	, W(V.W)
{}

FORCEINLINE FPlane::FPlane(float InX, float InY, float InZ, float InW)
	: FVector(InX, InY, InZ)
	, W(InW)
{
	DiagnosticCheckNaN();
}

FORCEINLINE FPlane::FPlane(FVector InNormal, float InW)
	: FVector(InNormal), W(InW)
{
	DiagnosticCheckNaN();
}

FORCEINLINE FPlane::FPlane(FVector InBase, const FVector& InNormal)
	: FVector(InNormal)
	, W(InBase | InNormal)
{
	DiagnosticCheckNaN();
}

FORCEINLINE FPlane::FPlane(FVector A, FVector B, FVector C)
	: FVector(((B - A) ^ (C - A)).GetSafeNormal())
{
	W = A | (FVector)(*this);
	DiagnosticCheckNaN();
}

FORCEINLINE FPlane::FPlane(EForceInit)
	: FVector(ForceInit), W(0.f)
{}

FORCEINLINE bool FPlane::IsValid() const
{
	return !this->IsNearlyZero();
}

FORCEINLINE const FVector& FPlane::GetNormal() const
{
	return *this;
}

FORCEINLINE FVector FPlane::GetOrigin() const
{
	return GetNormal() * W;
}

FORCEINLINE float FPlane::PlaneDot(const FVector& P) const
{
	return X * P.X + Y * P.Y + Z * P.Z - W;
}

FORCEINLINE bool FPlane::Normalize(float Tolerance)
{
	const float SquareSum = X * X + Y * Y + Z * Z;
	if (SquareSum > Tolerance)
	{
		const float Scale = FMath::InvSqrt(SquareSum);
		X *= Scale; Y *= Scale; Z *= Scale; W *= Scale;
		return true;
	}
	return false;
}

FORCEINLINE FPlane FPlane::Flip() const
{
	return FPlane(-X, -Y, -Z, -W);
}

FORCEINLINE bool FPlane::operator==(const FPlane& V) const
{
	return (X == V.X) && (Y == V.Y) && (Z == V.Z) && (W == V.W);
}

FORCEINLINE bool FPlane::operator!=(const FPlane& V) const
{
	return (X != V.X) || (Y != V.Y) || (Z != V.Z) || (W != V.W);
}

FORCEINLINE bool FPlane::Equals(const FPlane& V, float Tolerance) const
{
	return (FMath::Abs(X - V.X) < Tolerance) && (FMath::Abs(Y - V.Y) < Tolerance) && (FMath::Abs(Z - V.Z) < Tolerance) && (FMath::Abs(W - V.W) < Tolerance);
}

FORCEINLINE float FPlane::operator|(const FPlane& V) const
{
	return X * V.X + Y * V.Y + Z * V.Z + W * V.W;
}

FORCEINLINE FPlane FPlane::operator+(const FPlane& V) const
{
	return FPlane(X + V.X, Y + V.Y, Z + V.Z, W + V.W);
}

FORCEINLINE FPlane FPlane::operator-(const FPlane& V) const
{
	return FPlane(X - V.X, Y - V.Y, Z - V.Z, W - V.W);
}

FORCEINLINE FPlane FPlane::operator/(float Scale) const
{
	const float RScale = 1 / Scale;
	return FPlane(X * RScale, Y * RScale, Z * RScale, W * RScale);
}

FORCEINLINE FPlane FPlane::operator*(float Scale) const
{
	return FPlane(X * Scale, Y * Scale, Z * Scale, W * Scale);
}

FORCEINLINE FPlane FPlane::operator*(const FPlane& V)
{
	return FPlane(X * V.X, Y * V.Y, Z * V.Z, W * V.W);
}

FORCEINLINE FPlane FPlane::operator+=(const FPlane& V)
{
	X += V.X; Y += V.Y; Z += V.Z; W += V.W;
	return *this;
}

FORCEINLINE FPlane FPlane::operator-=(const FPlane& V)
{
	X -= V.X; Y -= V.Y; Z -= V.Z; W -= V.W;
	return *this;
}

FORCEINLINE FPlane FPlane::operator*=(float Scale)
{
	X *= Scale; Y *= Scale; Z *= Scale; W *= Scale;
	return *this;
}

FORCEINLINE FPlane FPlane::operator*=(const FPlane& V)
{
	X *= V.X; Y *= V.Y; Z *= V.Z; W *= V.W;
	return *this;
}

FORCEINLINE FPlane FPlane::operator/=(float V)
{
	const float RV = 1 / V;
	X *= RV; Y *= RV; Z *= RV; W *= RV;
	return *this;
}

inline FVector FVector::MirrorByPlane(const FPlane& Plane) const
{
	return *this - Plane * (2.f * Plane.PlaneDot(*this));
}

inline FVector FVector::PointPlaneProject(const FVector& Point, const FPlane& Plane)
{

	return Point - Plane.PlaneDot(Point) * Plane;
}

inline FVector FVector::PointPlaneProject(const FVector& Point, const FVector& A, const FVector& B, const FVector& C)
{

	FPlane Plane(A, B, C);

	return Point - Plane.PlaneDot(Point) * Plane;
}
