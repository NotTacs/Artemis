#pragma once
#include "CoreMinimal.h"

FORCEINLINE FRandomStream::FRandomStream()
	: InitialSeed(0)
	, Seed(0)
{ }

FORCEINLINE FRandomStream::FRandomStream(int32 InSeed)
{
	Initialize(InSeed);
}

FORCEINLINE FRandomStream::FRandomStream(FName InName)
{
	Initialize(InName);
}

FORCEINLINE void FRandomStream::Initialize(int32 InSeed)
{
	InitialSeed = InSeed;
	Seed = uint32(InSeed);
}

inline void FRandomStream::Initialize(FName InName)
{
	if (!InName.IsNone())
	{
		InitialSeed = UC::GetTypeHash(InName.ToFString());
	}
	else
	{
		LARGE_INTEGER Cycles;
		QueryPerformanceCounter(&Cycles);
		InitialSeed = (uint32)Cycles.QuadPart;
	}

	Seed = uint32(InitialSeed);
}

FORCEINLINE void FRandomStream::Reset() const
{
	Seed = uint32(InitialSeed);
}

FORCEINLINE int32 FRandomStream::GetInitialSeed() const
{
	return InitialSeed;
}

FORCEINLINE void FRandomStream::GenerateNewSeed()
{
	Initialize(FMath::Rand());
}

FORCEINLINE float FRandomStream::GetFraction() const
{
	MutateSeed();

	float Result;

	*(uint32*)&Result = 0x3F800000U | (Seed >> 9);

	return Result - 1.0f;
}

FORCEINLINE uint32 FRandomStream::GetUnsignedInt() const
{
	MutateSeed();

	return Seed;
}

inline FVector FRandomStream::GetUnitVector() const
{
	FVector Result;
	float L;

	do
	{
		Result.X = GetFraction() * 2.f - 1.f;
		Result.Y = GetFraction() * 2.f - 1.f;
		Result.Z = GetFraction() * 2.f - 1.f;
		L = Result.SizeSquared();
	}
	while(L > 1.f || L < KINDA_SMALL_NUMBER);

	return Result.GetUnsafeNormal();
}

FORCEINLINE int32 FRandomStream::GetCurrentSeed() const
{
	return int32(Seed);
}

FORCEINLINE float FRandomStream::FRand() const
{
	return GetFraction();
}

FORCEINLINE int32 FRandomStream::RandHelper(int32 A) const
{
	return ((A > 0) ? FMath::TruncToInt(GetFraction() * float(A)) : 0);
}

FORCEINLINE int32 FRandomStream::RandRange(int32 Min, int32 Max) const
{
	const int32 Range = (Max - Min) + 1;

	return Min + RandHelper(Range);
}

FORCEINLINE float FRandomStream::FRandRange(float InMin, float InMax) const
{
	return InMin + (InMax - InMin) * FRand();
}

FORCEINLINE FVector FRandomStream::VRand() const
{
	return GetUnitVector();
}

inline FVector FRandomStream::VRandCone(const FVector& Dir, float ConeHalfAngleRad)
{
	if (ConeHalfAngleRad > 0.f)
	{
		float const RandU = FRand();
		float const RandV = FRand();

		float Theta = 2.f * PI * RandU;
		float Phi = FMath::Acos((2.f * RandV) - 1.f);

		Phi = FMath::Fmod(Phi, ConeHalfAngleRad);

		FMatrix const DirMat = FRotationMatrix(Dir.Rotation());
		FVector const DirZ = DirMat.GetUnitAxis(EAxis::X);
		FVector const DirY = DirMat.GetUnitAxis(EAxis::Y);

		FVector Result = Dir.RotateAngleAxis(Phi * 180.f / PI, DirY);
		Result = Result.RotateAngleAxis(Theta * 180.f / PI, DirZ);

		Result = Result.GetSafeNormal();

		return Result;
	}
	else
	{
		return Dir.GetSafeNormal();
	}
}

inline FVector FRandomStream::VRandCone(const FVector& Dir, float HorizontalConeHalfAngleRad, float VerticalConeHalfAngleRad)
{
	if ((VerticalConeHalfAngleRad > 0.f) && (HorizontalConeHalfAngleRad > 0.f))
	{
		float const RandU = FRand();
		float const RandV = FRand();

		float Theta = 2.f * PI * RandU;
		float Phi = FMath::Acos((2.f * RandV) - 1.f);

		float ConeHalfAngleRad = FMath::Square(FMath::Cos(Theta) / VerticalConeHalfAngleRad) + FMath::Square(FMath::Sin(Theta) / HorizontalConeHalfAngleRad);
		ConeHalfAngleRad = FMath::Sqrt(1.f / ConeHalfAngleRad);

		Phi = FMath::Fmod(Phi, ConeHalfAngleRad);

		FMatrix const DirMat = FRotationMatrix(Dir.Rotation());
		FVector const DirZ = DirMat.GetUnitAxis(EAxis::X);
		FVector const DirY = DirMat.GetUnitAxis(EAxis::Y);

		FVector Result = Dir.RotateAngleAxis(Phi * 180.f / PI, DirY);
		Result = Result.RotateAngleAxis(Theta * 180.f / PI, DirZ);

		Result = Result.GetSafeNormal();

		return Result;
	}
	else
	{
		return Dir.GetSafeNormal();
	}
}

inline FString FRandomStream::ToString() const
{
	return FString::Printf(TEXT("FRandomStream(InitialSeed=%i, Seed=%u)"), InitialSeed, Seed);
}

FORCEINLINE void FRandomStream::MutateSeed() const
{
	Seed = (Seed * 196314165U) + 907633515U;
}
