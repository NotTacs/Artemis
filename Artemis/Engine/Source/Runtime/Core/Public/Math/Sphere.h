#pragma once
#include "CoreMinimal.h"

class FSphere
{
public:
	using FReal = FVector::FReal;
	FVector Center;
	FReal W;

public:
	FSphere() = default;
	FSphere(int32)
		: Center(0.0f, 0.0f, 0.0f)
		, W(0)
	{ }
	FSphere(FVector InV, FReal InW)
			;
	explicit FORCEINLINE FSphere(EForceInit)
		: Center(ForceInit)
		, W(0.0f)
	{ }
	CORE_API FSphere(const FVector* Pts, int32 Count);
	CORE_API FSphere(const FSphere* Spheres, int32 Count);

public:
	bool Equals(const FSphere& Sphere, float Tolerance = KINDA_SMALL_NUMBER) const
		{
			return Center.Equals(Sphere.Center, Tolerance) && FMath::Abs(W - Sphere.W) <= Tolerance;
		}
	bool IsInside(const FSphere& Other, float Tolerance = KINDA_SMALL_NUMBER) const
	{
		if (W > Other.W + Tolerance)
		{
			return false;
		}

		return (Center - Other.Center).SizeSquared() <= FMath::Square(Other.W + Tolerance - W);
	}
	bool IsInside(const FVector& In, float Tolerance = KINDA_SMALL_NUMBER) const;
	FORCEINLINE bool Intersects(const FSphere& Other, float Tolerance = KINDA_SMALL_NUMBER) const
	{
		return (Center - Other.Center).SizeSquared() <= FMath::Square(FMath::Max(0.f, Other.W + W + Tolerance));
	}
	CORE_API FSphere TransformBy(const FMatrix& M) const;
	CORE_API FSphere TransformBy(const FTransform& M) const;
	CORE_API FReal GetVolume() const;
	CORE_API FSphere& operator+=(const FSphere& Other);
	FSphere operator+(const FSphere& Other) const
	{
		return FSphere(*this) += Other;
	}
};

inline FSphere::FSphere(FVector InV, FReal InW)

	: Center(InV)
		, W(InW)
{ }

inline bool FSphere::IsInside(const FVector& In, float Tolerance) const
{
		return (Center - In).SizeSquared() <= FMath::Square(W + Tolerance);
	}
