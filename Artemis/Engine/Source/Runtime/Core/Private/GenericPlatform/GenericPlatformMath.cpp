// Copyright Epic Games, Inc. All Rights Reserved.

#include "pch.h"
#include "Engine/Source/Runtime/Core/Public/GenericPlatform/GenericPlatformMath.h"
#include "Engine/Source/Runtime/Core/Public/HAL/PlatformMath.h"
#include "Engine/Source/Runtime/Core/Public/Misc/AssertionMacros.h"
#include "Engine/Source/Runtime/Core/Public/Math/UnrealMathUtility.h"

static int32 GSRandSeed;


void FGenericPlatformMath::SRandInit( int32 Seed ) 
{
	GSRandSeed = Seed; 
}

int32 FGenericPlatformMath::GetRandSeed()
{
	return GSRandSeed;
}

float FGenericPlatformMath::SRand() 
{ 
	GSRandSeed = (GSRandSeed * 196314165) + 907633515;
	union { float f; int32 i; } Result;
	union { float f; int32 i; } Temp;
	const float SRandTemp = 1.0f;
	Temp.f = SRandTemp;
	Result.i = (Temp.i & 0xff800000) | (GSRandSeed & 0x007fffff);
	return FPlatformMath::Fractional( Result.f );
} 

float FGenericPlatformMath::Atan2(float Y, float X)
{
	//return atan2f(Y,X);
	// atan2f occasionally returns NaN with perfectly valid input (possibly due to a compiler or library bug).
	// We are replacing it with a minimax approximation with a max relative error of 7.15255737e-007 compared to the C library function.
	// On PC this has been measured to be 2x faster than the std C version.

	const float absX = FMath::Abs(X);
	const float absY = FMath::Abs(Y);
	const bool yAbsBigger = (absY > absX);
	float t0 = yAbsBigger ? absY : absX; // Max(absY, absX)
	float t1 = yAbsBigger ? absX : absY; // Min(absX, absY)
	
	if (t0 == 0.f)
		return 0.f;

	float t3 = t1 / t0;
	float t4 = t3 * t3;

	static const float c[7] = {
		+7.2128853633444123e-03f,
		-3.5059680836411644e-02f,
		+8.1675882859940430e-02f,
		-1.3374657325451267e-01f,
		+1.9856563505717162e-01f,
		-3.3324998579202170e-01f,
		+1.0f
	};

	t0 = c[0];
	t0 = t0 * t4 + c[1];
	t0 = t0 * t4 + c[2];
	t0 = t0 * t4 + c[3];
	t0 = t0 * t4 + c[4];
	t0 = t0 * t4 + c[5];
	t0 = t0 * t4 + c[6];
	t3 = t0 * t3;

	t3 = yAbsBigger ? (0.5f * PI) - t3 : t3;
	t3 = (X < 0.0f) ? PI - t3 : t3;
	t3 = (Y < 0.0f) ? -t3 : t3;

	return t3;
}

double FGenericPlatformMath::Atan2(double Y, double X)
{
	//return atan2(Y,X);
	// Potential for NaN generation from valid inputs. See Atan2(float, float) comment above.

	const double absX = FMath::Abs(X);
	const double absY = FMath::Abs(Y);
	const bool yAbsBigger = (absY > absX);
	double t0 = yAbsBigger ? absY : absX; // Max(absY, absX)
	double t1 = yAbsBigger ? absX : absY; // Min(absX, absY)

	if (t0 == 0.0)
		return 0.0;

	double t3 = t1 / t0;
	double t4 = t3 * t3;

	static const double c[7] = {
		+7.2128853633444123e-03,
		-3.5059680836411644e-02,
		+8.1675882859940430e-02,
		-1.3374657325451267e-01,
		+1.9856563505717162e-01,
		-3.3324998579202170e-01,
		+1.0
	};

	t0 = c[0];
	t0 = t0 * t4 + c[1];
	t0 = t0 * t4 + c[2];
	t0 = t0 * t4 + c[3];
	t0 = t0 * t4 + c[4];
	t0 = t0 * t4 + c[5];
	t0 = t0 * t4 + c[6];
	t3 = t0 * t3;

	t3 = yAbsBigger ? (0.5 * DOUBLE_PI) - t3 : t3;
	t3 = (X < 0.0) ? DOUBLE_PI - t3 : t3;
	t3 = (Y < 0.0) ? -t3 : t3;

	return t3;
}


float FGenericPlatformMath::Fmod(float X, float Y)
{
	const float AbsY = FMath::Abs(Y);
	if (AbsY <= 1.e-8f)
	{
		FmodReportError(X, Y);
		return 0.0;
	}

	// Convert to double for better precision, since intermediate rounding can lose enough precision to skew the result.
	const double DX = double(X);
	const double DY = double(Y);

	const double Div = (DX / DY);
	const double IntPortion = DY * TruncToDouble(Div);
	const double Result = DX - IntPortion;
	// Convert back to float. This is safe because the result will by definition not exceed the X input.
	return float(Result);
}

double FGenericPlatformMath::Fmod(double X, double Y)
{
	const double AbsY = FMath::Abs(Y);
	if (AbsY <= 1.e-8)
	{
		FmodReportError(X, Y);
		return 0.0;
	}

#if 1
	// Due to the lack of standard support across platforms for `long double`, we can't rely on this to always minimize the intermediate precision loss of division and multiplication.
	// As a result, due to small precision loss the result here could be different than the std library version of fmod(), but our validation tests in UnrealMathTest should show
	// that when different the results are within a small delta from either 0 or the value of Y. We could just use the library version here of course, but it is slower and also will not
	// match the vectorized versions of Fmod (VectorRegisterMod) that use division and truncation.
	const double Div = (X / Y);
	const double IntPortion = Y * FMath::TruncToDouble(Div);
	const double Result = X - IntPortion;
	return Result;
#elif 0
	const long double LDX = (long double)(X);
	const long double LDY = (long double)(Y);
	const long double Div = (LDX / LDY);
	const long double IntPortion = LDY * truncl(Div);
	const long double Result = LDX - IntPortion;
	return double(Result);
#else
	return fmod(X, Y);
#endif
}

void FGenericPlatformMath::FmodReportError(float X, float Y)
{
	if (Y == 0)
	{
		ensureMsgf(Y != 0, TEXT("FMath::FMod(X=%f, Y=%f) : Y is zero, this is invalid and would result in NaN!"), X, Y);
	}
}

void FGenericPlatformMath::FmodReportError(double X, double Y)
{
	if (Y == 0)
	{
		ensureMsgf(Y != 0, TEXT("FMath::FMod(X=%f, Y=%f) : Y is zero, this is invalid and would result in NaN!"), X, Y);
	}
}
