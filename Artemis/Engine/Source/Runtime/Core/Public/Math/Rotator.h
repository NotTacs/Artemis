#pragma once
#include "CoreMinimal.h"

FORCEINLINE FRotator operator*( float Scale, const FRotator& R )
{
	return R.operator*( Scale );
}

inline const FRotator FRotator::ZeroRotator(0.f, 0.f, 0.f);

FORCEINLINE FRotator::FRotator( float InF )
	:	Pitch(InF), Yaw(InF), Roll(InF)
{
	DiagnosticCheckNaN();
}

FORCEINLINE FRotator::FRotator( float InPitch, float InYaw, float InRoll )
	:	Pitch(InPitch), Yaw(InYaw), Roll(InRoll)
{
	DiagnosticCheckNaN();
}

FORCEINLINE FRotator::FRotator(EForceInit)
	: Pitch(0), Yaw(0), Roll(0)
{}

FORCEINLINE FRotator FRotator::operator+( const FRotator& R ) const
{
	return FRotator( Pitch+R.Pitch, Yaw+R.Yaw, Roll+R.Roll );
}

FORCEINLINE FRotator FRotator::operator-( const FRotator& R ) const
{
	return FRotator( Pitch-R.Pitch, Yaw-R.Yaw, Roll-R.Roll );
}

FORCEINLINE FRotator FRotator::operator*( float Scale ) const
{
	return FRotator( Pitch*Scale, Yaw*Scale, Roll*Scale );
}

FORCEINLINE FRotator FRotator::operator*= (float Scale)
{
	Pitch = Pitch*Scale; Yaw = Yaw*Scale; Roll = Roll*Scale;
	DiagnosticCheckNaN();
	return *this;
}

FORCEINLINE bool FRotator::operator==( const FRotator& R ) const
{
	return Pitch==R.Pitch && Yaw==R.Yaw && Roll==R.Roll;
}

FORCEINLINE bool FRotator::operator!=( const FRotator& V ) const
{
	return Pitch!=V.Pitch || Yaw!=V.Yaw || Roll!=V.Roll;
}

FORCEINLINE FRotator FRotator::operator+=( const FRotator& R )
{
	Pitch += R.Pitch; Yaw += R.Yaw; Roll += R.Roll;
	DiagnosticCheckNaN();
	return *this;
}

FORCEINLINE FRotator FRotator::operator-=( const FRotator& R )
{
	Pitch -= R.Pitch; Yaw -= R.Yaw; Roll -= R.Roll;
	DiagnosticCheckNaN();
	return *this;
}

FORCEINLINE bool FRotator::IsNearlyZero(float Tolerance) const
{
	return
		FMath::Abs(NormalizeAxis(Pitch))<=Tolerance
		&&	FMath::Abs(NormalizeAxis(Yaw))<=Tolerance
		&&	FMath::Abs(NormalizeAxis(Roll))<=Tolerance;
}

FORCEINLINE bool FRotator::IsZero() const
{
	return (ClampAxis(Pitch)==0.f) && (ClampAxis(Yaw)==0.f) && (ClampAxis(Roll)==0.f);
}

FORCEINLINE bool FRotator::Equals(const FRotator& R, float Tolerance) const
{
	return (FMath::Abs(NormalizeAxis(Pitch - R.Pitch)) <= Tolerance)
		&& (FMath::Abs(NormalizeAxis(Yaw - R.Yaw)) <= Tolerance)
		&& (FMath::Abs(NormalizeAxis(Roll - R.Roll)) <= Tolerance);
}

FORCEINLINE FRotator FRotator::Add( float DeltaPitch, float DeltaYaw, float DeltaRoll )
{
	Yaw   += DeltaYaw;
	Pitch += DeltaPitch;
	Roll  += DeltaRoll;
	DiagnosticCheckNaN();
	return *this;
}

FORCEINLINE FRotator FRotator::GridSnap( const FRotator& RotGrid ) const
{
	return FRotator
		(
		FMath::GridSnap(Pitch,RotGrid.Pitch),
		FMath::GridSnap(Yaw,  RotGrid.Yaw),
		FMath::GridSnap(Roll, RotGrid.Roll)
		);
}

FORCEINLINE FRotator FRotator::Clamp() const
{
	return FRotator(ClampAxis(Pitch), ClampAxis(Yaw), ClampAxis(Roll));
}

FORCEINLINE float FRotator::ClampAxis( float Angle )
{

	Angle = FMath::Fmod(Angle, 360.f);

	if (Angle < 0.f)
	{

		Angle += 360.f;
	}

	return Angle;
}

FORCEINLINE float FRotator::NormalizeAxis( float Angle )
{

	Angle = ClampAxis(Angle);

	if (Angle > 180.f)
	{

		Angle -= 360.f;
	}

	return Angle;
}

FORCEINLINE uint8 FRotator::CompressAxisToByte( float Angle )
{

	return FMath::RoundToInt(Angle * 256.f / 360.f) & 0xFF;
}

FORCEINLINE float FRotator::DecompressAxisFromByte( uint8 Angle )
{

	return (Angle * 360.f / 256.f);
}

FORCEINLINE uint16 FRotator::CompressAxisToShort( float Angle )
{

	return FMath::RoundToInt(Angle * 65536.f / 360.f) & 0xFFFF;
}

FORCEINLINE float FRotator::DecompressAxisFromShort( uint16 Angle )
{

	return (Angle * 360.f / 65536.f);
}

FORCEINLINE FRotator FRotator::GetNormalized() const
{
	FRotator Rot = *this;
	Rot.Normalize();
	return Rot;
}

FORCEINLINE FRotator FRotator::GetDenormalized() const
{
	FRotator Rot = *this;
	Rot.Pitch	= ClampAxis(Rot.Pitch);
	Rot.Yaw		= ClampAxis(Rot.Yaw);
	Rot.Roll	= ClampAxis(Rot.Roll);
	return Rot;
}

FORCEINLINE void FRotator::Normalize()
{
	Pitch = NormalizeAxis(Pitch);
	Yaw = NormalizeAxis(Yaw);
	Roll = NormalizeAxis(Roll);
	DiagnosticCheckNaN();
}

FORCEINLINE float FRotator::GetComponentForAxis(EAxis Axis) const
{
	switch (Axis)
	{
	case EAxis::X:
		return Roll;
	case EAxis::Y:
		return Pitch;
	case EAxis::Z:
		return Yaw;
	default:
		return 0.f;
	}
}

FORCEINLINE void FRotator::SetComponentForAxis(EAxis Axis, float Component)
{
	switch (Axis)
	{
	case EAxis::X:
		Roll = Component;
		break;
	case EAxis::Y:
		Pitch = Component;
		break;
	case EAxis::Z:
		Yaw = Component;
		break;
	}
}

FORCEINLINE bool FRotator::ContainsNaN() const
{
	return (!FMath::IsFinite(Pitch) ||
			!FMath::IsFinite(Yaw) ||
			!FMath::IsFinite(Roll));
}

FORCEINLINE float FRotator::GetManhattanDistance(const FRotator & Rotator) const
{
	return FMath::Abs<float>(Yaw - Rotator.Yaw) + FMath::Abs<float>(Pitch - Rotator.Pitch) + FMath::Abs<float>(Roll - Rotator.Roll);
}

FORCEINLINE FRotator FRotator::GetEquivalentRotator() const
{
	return FRotator(180.0f - Pitch,Yaw + 180.0f, Roll + 180.0f);
}

FORCEINLINE void FRotator::SetClosestToMe(FRotator& MakeClosest) const
{
	FRotator OtherChoice = MakeClosest.GetEquivalentRotator();
	float FirstDiff = GetManhattanDistance(MakeClosest);
	float SecondDiff = GetManhattanDistance(OtherChoice);
	if (SecondDiff < FirstDiff)
		MakeClosest = OtherChoice;
}

template<> struct TCustomLerp<FRotator>
{

	enum { IsRequired = true };

	static FORCEINLINE_DEBUGGABLE FRotator Lerp(const FRotator& A, const FRotator& B, const float& Alpha)
	{
		return A + (B - A).GetNormalized() * Alpha;
	}

	static FORCEINLINE_DEBUGGABLE FRotator Lerp(const FRotator& A, const FRotator& B, const double& Alpha)
	{
		return Lerp(A, B, (float)Alpha);
	}
};
